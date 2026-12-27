#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"
#include "NKContainers/Sequential/NkVector.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

#include "NKXR/NKXR.h"

#include "piece/Piece.h"
#include "interaction/Stereo.h"

#include "piece/Meuble.h"
#include "interaction/Collision.h"
#include "interaction/Interaction.h"

#include "interface/PanneauInfo.h"
#include "interface/Son.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "VR-15"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

    // Lit un entier après "--nom" dans les arguments ; sinon la valeur par défaut.
    uint64 LireEntier(const NkEntryState &state, const char *nom, uint64 defaut) {
        for (usize i = 0; i + 1 < state.args.Size(); ++i) {
            uint64 n = 0;
            if (state.args[i] == nom && state.args[i + 1].ToUInt64(n)) return n;
        }
        return defaut;
    }

    constexpr uint64 kEchauffementDefaut = 60; // images ignorées au début de la mesure
    constexpr usize kMaxEchantillons = 1u << 20;

    // Une serie de durées en ms : moyenne, min, max et percentiles.
    struct Serie {
        NkVector<float32> v;
        double somme = 0.0, mini = 1e9, maxi = 0.0;

        void Ajouter(double ms) {
            if (v.Size() < kMaxEchantillons) v.PushBack(float32(ms));
            somme += ms;
            if (ms < mini) mini = ms;
            if (ms > maxi) maxi = ms;
        }
        uint64 N() const { return uint64(v.Size()); }

        // Tri de Shell sur place
        void Trier() {
            const usize n = v.Size();
            for (usize ecart = n / 2; ecart > 0; ecart /= 2) {
                for (usize i = ecart; i < n; ++i) {
                    const float32 tmp = v[i];
                    usize j = i;
                    while (j >= ecart && v[j - ecart] > tmp) {
                        v[j] = v[j - ecart];
                        j -= ecart;
                    }
                    v[j] = tmp;
                }
            }
        }
        double Percentile(double q) {
            if (v.Size() == 0) return 0.0;
            Trier();
            return double(v[usize(q * double(v.Size() - 1) + 0.5)]);
        }
    };

    void Rapporter(const char *nom, Serie &s) {
        if (s.N() == 0) return;
        logger.Infof("[VR-15] %s sur %llu images : moyen %.3f ms | min %.3f | max %.3f | p95 %.3f | p99 %.3f\n", nom,
                     (unsigned long long)s.N(), s.somme / double(s.N()), s.mini, s.maxi, s.Percentile(0.95),
                     s.Percentile(0.99));
    }

    double EnMs(nkxr::NkXrTime debut, nkxr::NkXrTime fin) { return double(fin - debut) * 1e-6; }

    // Rapport de la tangente horizontale sur la verticale d'un FOV (doit egaler l/h du panneau).
    float32 AspectDuFov(const nkxr::NkXrFov &f) {
        const float32 larg = math::NkTan(f.angleRight) - math::NkTan(f.angleLeft);
        const float32 haut = math::NkTan(f.angleUp) - math::NkTan(f.angleDown);
        return larg / haut;
    }

} // namespace

int nkmain(const NkEntryState &state) {
    const uint64 imagesMax = LireEntier(state, "--images", 0);
    const uint64 ipdMm = LireEntier(state, "--ipd-mm", 63);
    const uint64 echauffement = LireEntier(state, "--echauffement", kEchauffementDefaut);
    const bool vsync = LireEntier(state, "--vsync", 1) != 0;
    const bool demiCadence = LireEntier(state, "--demi-cadence", 1) != 0;
    const bool mono = LireEntier(state, "--mono", 0) != 0; // 1 = seul l'oeil gauche est dessiné (coût de la stéréo)

    // ===== La salle, construite depuis les cotes de docs/PIECE.md =====
    const vr15::Piece piece = vr15::ConstruirePiece();
    vr15::AfficherPiece(piece);
    const bool piecePrecise = vr15::VerifierPiece(piece);
    
    // ===== Les meubles, chargés depuis data/meubles.txt aux cotes de PIECE.md =====
    NkVector<vr15::Meuble> meubles;
    if (!vr15::ChargerMeubles("data/meubles.txt", meubles)) return 7;
    const bool meublesOk = vr15::VerifierMeubles(piece, meubles);
    
    if (LireEntier(state, "--verifier", 0) != 0) return (piecePrecise && meublesOk) ? 0 : 6; // vérification seule, sans fenêtre
    const bool sonde = LireEntier(state, "--sonde", 0) != 0; // journalise les entrées du simulateur

    if (LireEntier(state, "--mesure-son", 0) != 0) return vr15::MesurerSon(piece) ? 0 : 9;

    NkWindowConfig cfg;
    cfg.title = "VR-15 : le salon (NKXR + NKRenderer)";
    cfg.width = 960;
    cfg.height = 480;
    cfg.centered = true;
    cfg.vsync = vsync;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        logger.Errorf("[VR-15] la fenetre n'a pas pu s'ouvrir\n");
        return 1;
    }

    // ===== La session XR : le simulateur, avec l'écart interpupillaire demandé =====
    nkxr::NkXrSessionDesc xd;
    xd.window = &fenetre;
    xd.ipdMeters = float32(ipdMm) * 0.001f;
    xd.halfRate = demiCadence;
    xd.simulator.moveSpeed = 1.4f; // la marche du simulateur (ZQSD) est réglée à la vitesse d'un pas humain
    
    nkxr::NkXrApplyEnvOverrides(xd);
    nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
    
    if (session == nullptr) {
        logger.Errorf("[VR-15] la session XR a ete refusee\n");
        return 2;
    }
    
    // ===== Les actions : sélectionner, saisir, marcher, tourner, viser, vibrer =====
    vr15::EtatInteraction interaction;
    interaction.marcheRig = LireEntier(state, "--marche", 0) != 0; // 1 = casque réel : la marche au stick est assurée par le rig
    
    if (!vr15::InitialiserInteraction(session, interaction, sonde)) {
        logger.Errorf("[VR-15] le jeu d'actions n'a pas pu etre attache\n");
        nkxr::NkXrSession::Destroy(session);
        return 8;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;

    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        logger.Errorf("[VR-15] aucune API graphique disponible\n");
        nkxr::NkXrSession::Destroy(session);
        return 3;
    }

    NkRenderer *rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        logger.Errorf("[VR-15] le renderer n'a pas pu s'initialiser\n");
        if (rEcran != nullptr) NkRenderer::Destroy(rEcran);
        nkxr::NkXrSession::Destroy(session);
        NkDeviceFactory::Destroy(device);
        return 4;
    }

    vr15::EtatPanneau panneau;
    {
        renderer::NkTextRenderer *texte = rEcran->GetTextRenderer();   // déjà initialisé par le renderer, avec le même Render2D
        if (!vr15::InitialiserPanneau(panneau, texte)) {
            logger.Errorf("[VR-15] panneau desactive : moteur de texte non branche\n");
        }
    }
    
    logger.Infof("[VR-15] API graphique : %s ; systeme XR : %s ; IPD demande : %.1f mm ; demi-cadence : %d ; echelle de rendu : %.2f\n",
                 NkGraphicsApiName(devInit.api), session->GetSystemInfo().systemName,
                 double(xd.ipdMeters) * 1000.0, int(xd.halfRate), double(xd.renderScale));
    logger.Infof("[VR-15] vsync : %d ; fenetre : %u x %u ; echauffement : %llu images ; images demandees : %llu\n",
                 int(vsync), (unsigned)devInit.width, (unsigned)devInit.height, (unsigned long long)echauffement,
                 (unsigned long long)imagesMax);

    // Le son démarre une fois le rendu prêt
    vr15::EtatSon son;
    if (LireEntier(state, "--sans-son", 0) == 0) {
        if (!vr15::InitialiserSon(son, piece, false)) logger.Errorf("[VR-15] la scene continue sans son\n");
    }

    const float32 demi = (float32)devInit.width * 0.5f;
    const vr15::Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = {{0.f, 0.f, demi, (float32)devInit.height},
                                                           {demi, 0.f, demi, (float32)devInit.height}};
    nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
    uint64 image = 0, vuesLocalisees = 0, erreursBeginFrame = 0;
    bool diagnosticFait = false;

    // ===== Mesures (toutes en ms, hors images d'échauffement) =====
    // periode : de la fin d'une image à la fin de la suivante (inclut le verrou de cadence et le vsync)
    // travail : de la sortie de WaitFrame jusqu'à juste avant Present (CPU : poses + dessin)
    // attente : Present + EndFrame du renderer (inclut l'attente du vsync)
    Serie periode, travail, attente;

    // dessinScene, dessinPanneau : temps CPU de dessin, cumulé sur les yeux dessinés
    Serie dessinScene, dessinPanneau;

    nkxr::NkXrTime precedent = 0;
    nkxr::NkXrTime tPrecInter = 0; // instant de la mise à jour précédente de l'interaction (pour dt)

    bool tourne = true;
    while (tourne && fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
        }
        nkxr::NkXrEvent xe;
        while (session->PollEvent(xe)) {
            if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
                xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
                session->Begin();
        }
        if (!tourne) break;

        bool vuesOk = false;
        nkxr::NkXrFrameState fs;
        bool xrImage = session->WaitFrame(fs);
        const nkxr::NkXrTime tTravail0 = nkxr::NkXrSession::Now();
        if (xrImage) {
            if (!session->BeginFrame()) {
                ++erreursBeginFrame;
                xrImage = false; // pas de BeginFrame : on ne soumet pas d'EndFrame non plus
            }
        }
        if (xrImage) {
            const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
            vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
            if (vuesOk) ++vuesLocalisees;
            
            if (vuesOk) {
                const nkxr::NkXrTime tNow = nkxr::NkXrSession::Now();
                float32 dt = (tPrecInter == 0) ? 0.f : float32(double(tNow - tPrecInter) * 1e-9);
                if (dt > 0.1f) dt = 0.1f; // une image très longue ne doit pas téléporter l'utilisateur
                tPrecInter = tNow;
                vr15::MettreAJourInteraction(interaction, session, scene, fs.predictedDisplayTime, dt, vues, piece, meubles);
                vr15::MettreAJourPanneau(panneau, session, interaction, vues, piece, meubles);
                vr15::MettreAJourSon(son, vues, meubles, interaction, dt);
            }
        }

        // Diagnostic unique : preuves de l'IPD et du format de chaque oeil.
        if (vuesOk && !diagnosticFait) {
            diagnosticFait = true;
            const double ecartYeuxMm = double((vues[1].position - vues[0].position).Len()) * 1000.0;
            logger.Infof("[VR-15] ecart mesure entre les deux yeux : %.2f mm (demande : %.1f mm)\n", ecartYeuxMm,
                         double(xd.ipdMeters) * 1000.0);
            
            // Preuve que toutes les mesures partent du même point de vue
            const NkVec3f tete = (vues[0].position + vues[1].position) * 0.5f;
            logger.Infof("[VR-15] tete : x %.2f y %.2f z %.2f ; mono : %d\n", double(tete.x), double(tete.y),
                         double(tete.z), int(mono));

            for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
                logger.Infof("[VR-15] oeil %u : FOV g %.1f d %.1f h %.1f b %.1f deg ; aspect du FOV %.3f ; aspect du panneau %.3f\n",
                             (unsigned)oeil, double(vues[oeil].fov.angleLeft) * 57.29578, double(vues[oeil].fov.angleRight) * 57.29578,
                             double(vues[oeil].fov.angleUp) * 57.29578, double(vues[oeil].fov.angleDown) * 57.29578,
                             double(AspectDuFov(vues[oeil].fov)), double(panneaux[oeil].l / panneaux[oeil].h));
            }
        }

        bool rendu = false;
        nkxr::NkXrTime tTravail1 = 0;
        nkxr::NkXrTime tScene = 0, tPanneau = 0; // durées de dessin de cette image (ns)
        if (rEcran->BeginFrame()) {
            if (auto *r2d = rEcran->GetRender2D()) {
                const uint32 nbYeux = mono ? 1u : nkxr::NK_XR_EYE_COUNT;
                for (uint32 oeil = 0; oeil < nbYeux; ++oeil) {
                    if (vuesOk) {
                        const nkxr::NkXrTime t0 = nkxr::NkXrSession::Now();
                        vr15::DessinerOeil(r2d, vues[oeil], panneaux[oeil], piece, meubles, interaction);
                        const nkxr::NkXrTime t1 = nkxr::NkXrSession::Now();
                        vr15::DessinerPanneauInfo(r2d, vues[oeil], panneaux[oeil], panneau);
                        const nkxr::NkXrTime t2 = nkxr::NkXrSession::Now();
                        tScene += t1 - t0;
                        tPanneau += t2 - t1;
                    } else {
                        r2d->FillRect({panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h},
                                      {0.2f, 0.05f, 0.05f, 1.f});
                    }
                }
            }
            tTravail1 = nkxr::NkXrSession::Now();
            rendu = true;
            rEcran->Present(); // Present avant EndFrame : Present soumet l'image
            rEcran->EndFrame();
        }

        const nkxr::NkXrTime tAttente1 = nkxr::NkXrSession::Now();

        if (xrImage) {
            nkxr::NkXrFrameEndInfo fe;
            fe.displayTime = fs.predictedDisplayTime;
            session->EndFrame(fe);
        }

        // Mesures de cette image
        const nkxr::NkXrTime maintenant = nkxr::NkXrSession::Now();
        if (image >= echauffement) {
            if (precedent != 0) periode.Ajouter(EnMs(precedent, maintenant));
            if (rendu) {
                travail.Ajouter(EnMs(tTravail0, tTravail1));
                attente.Ajouter(EnMs(tTravail1, tAttente1));
                
                if (vuesOk) {
                    dessinScene.Ajouter(double(tScene) * 1e-6);
                    dessinPanneau.Ajouter(double(tPanneau) * 1e-6);
                }
            }
        }
        precedent = maintenant;

        ++image;
        if (imagesMax != 0 && image >= imagesMax) tourne = false;
    }

    Rapporter("periode d'image", periode);
    Rapporter("temps de travail (CPU)", travail);
    Rapporter("attente Present+EndFrame", attente);
    Rapporter("dessin de la scene", dessinScene);
    Rapporter("dessin du panneau", dessinPanneau);
    
    logger.Infof("[VR-15] %llu images, vues localisees : %llu, BeginFrame refuses : %llu\n", (unsigned long long)image,
                 (unsigned long long)vuesLocalisees, (unsigned long long)erreursBeginFrame);
    
    vr15::ArreterSon(son);
    nkxr::NkXrSession::Destroy(session);
    vr15::ArreterPanneau(panneau);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return vuesLocalisees > 0 ? 0 : 5;
}
