#include "interaction/Interaction.h"

#include "interaction/Collision.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;

namespace vr15 {
    using nkentseu::math::NkQuatf;
    
    namespace {

        constexpr float32 kVitesse = 1.4f;     // m/s : le pas d'un humain, pour juger les distances à l'échelle 1
        constexpr float32 kCran = 0.5235988f;   // 30 degrés par cran de rotation
        constexpr float32 kZoneMorte = 0.15f;   // en dessous, le stick est considéré au centre
        constexpr float32 kSeuilCran = 0.7f;    // au-delà, le stick déclenche un cran
        constexpr float32 kRotMeuble = 1.5707963f;  // rad/s : 90 degrés par seconde pour un meuble tenu
        constexpr float32 kPortee = 8.f;   // m : au-delà, la visée ne touche plus rien
        constexpr float32 kQuart = 1.5707963f;  // un quart de tour, en radians

        NkQuatf QuatY(float32 yaw) { return NkQuatf(math::NkAngle::FromRad(yaw), NkVec3f(0.f, 1.f, 0.f)); }

        // Le point où le rayon touche le sol (y = 0). Faux si le rayon monte ou si le sol est trop loin.
        bool SolTouche(const Rayon &r, NkVec3f &h) {
            if (r.d.y > -1e-3f) return false;
            const float32 t = -r.o.y / r.d.y;
            if (t < 0.f || t > kPortee) return false;
            h = r.o + r.d * t;
            return true;
        }

        // Distance le long du rayon jusqu'au meuble, ou -1 si le rayon le rate.
        // On exprime le rayon dans le repère du meuble, puis on teste la boite alignée sur les axes (méthode des dalles).
        float32 Viser(const Meuble &m, const Rayon &r) {
            const NkVec3f o = DuMondeAuLocal(m.yaw, r.o - m.centre);
            const NkVec3f d = DuMondeAuLocal(m.yaw, r.d);
            const float32 oo[3] = {o.x, o.y, o.z}, dd[3] = {d.x, d.y, d.z};
            const float32 h[3] = {m.largeur * 0.5f, m.hauteur * 0.5f, m.profondeur * 0.5f};
            float32 tmin = 0.f, tmax = 1e9f;
            for (int32 a = 0; a < 3; ++a) {
                if (math::NkFabs(dd[a]) < 1e-8f) {
                    if (math::NkFabs(oo[a]) > h[a]) return -1.f;   // rayon parallèle à la dalle et hors de celle-ci
                    continue;
                }
                float32 t1 = (-h[a] - oo[a]) / dd[a], t2 = (h[a] - oo[a]) / dd[a];
                if (t1 > t2) { const float32 t = t1; t1 = t2; t2 = t; }
                if (t1 > tmin) tmin = t1;
                if (t2 < tmax) tmax = t2;
                if (tmin > tmax) return -1.f;
            }
            return tmin;
        }

    } // namespace

    bool InitialiserInteraction(xrn::NkXrSession *session, EtatInteraction &e, bool sonde) {
        using T = xrn::NkXrActionType;
        using U = xrn::NkXrActionUsage;
        e.sonde = sonde;
        e.select = e.jeu.CreateAction({"selectionner", T::NK_XR_ACTION_BOOL, U::NK_XR_USAGE_SELECT});
        e.grab = e.jeu.CreateAction({"saisir", T::NK_XR_ACTION_BOOL, U::NK_XR_USAGE_GRAB});
        e.marcher = e.jeu.CreateAction({"marcher", T::NK_XR_ACTION_VEC2, U::NK_XR_USAGE_MOVE});
        e.tourner = e.jeu.CreateAction({"tourner", T::NK_XR_ACTION_VEC2, U::NK_XR_USAGE_MOVE_RIGHT});
        e.vise = e.jeu.CreateAction({"viser", T::NK_XR_ACTION_POSE, U::NK_XR_USAGE_AIM_POSE});
        e.vibre = e.jeu.CreateAction({"vibrer", T::NK_XR_ACTION_HAPTIC, U::NK_XR_USAGE_HAPTIC});
        
        // Les deux boutons de la main gauche servent à tourner le meuble tenu : ils sont toujours créés.
        e.selectG = e.jeu.CreateAction({"selectionner gauche", T::NK_XR_ACTION_BOOL, U::NK_XR_USAGE_SELECT_LEFT});
        e.grabG = e.jeu.CreateAction({"saisir gauche", T::NK_XR_ACTION_BOOL, U::NK_XR_USAGE_GRAB_LEFT});
        if (sonde) {   // MENU reste réservé à la sonde
            e.menu = e.jeu.CreateAction({"menu", T::NK_XR_ACTION_BOOL, U::NK_XR_USAGE_MENU});
        }
        
        return session->AttachActionSet(e.jeu);   // attacher fige le jeu d'actions
    }

    void MettreAJourInteraction(EtatInteraction &e, xrn::NkXrSession *session, const xrn::NkXrSpace &scene,
                                xrn::NkXrTime tempsAffichage, float32 dt, xrn::NkXrView vues[xrn::NK_XR_EYE_COUNT],
                                const Piece &piece, NkVector<Meuble> &meubles) {
        session->SyncActions();
        xrn::NkXrActionStateBool bSel, bGrab;
        xrn::NkXrActionStateVec2 stM, stT;
        session->GetActionStateBool(e.select, bSel);
        session->GetActionStateBool(e.grab, bGrab);
        session->GetActionStateVec2(e.marcher, stM);
        session->GetActionStateVec2(e.tourner, stT);

        xrn::NkXrActionStateBool bSelG, bGrabG;   // boutons de la main gauche : rotation du meuble tenu
        session->GetActionStateBool(e.selectG, bSelG);
        session->GetActionStateBool(e.grabG, bGrabG);

        // ===== Sonde : quelles entrées du simulateur pilotent quelle action ? =====
        if (e.sonde) {
            xrn::NkXrActionStateBool bMenu;
            session->GetActionStateBool(e.menu, bMenu);
            if (!e.sondePoseFaite) {
                e.sondePoseFaite = true;
                // "actif" = le simulateur a lié une source à l'action : ce bilan donne le mapping d'un coup.
                logger.Infof("[SONDE] actif : SELECT %d | GRAB %d | MOVE %d | MOVE_RIGHT %d | MENU %d | SELECT_GAUCHE %d | GRAB_GAUCHE %d\n",
                             (int)bSel.active, (int)bGrab.active, (int)stM.active, (int)stT.active,
                             (int)bMenu.active, (int)bSelG.active, (int)bGrabG.active);
                xrn::NkXrPose pp;
                const bool ok = session->LocateActionPose(e.vise, scene, tempsAffichage, pp);
                logger.Infof("[SONDE] AIM_POSE : renvoie %d ; position (%.2f, %.2f, %.2f)\n", (int)ok,
                             (double)pp.position.x, (double)pp.position.y, (double)pp.position.z);
            }
            if (bSel.changed) logger.Infof("[SONDE] SELECT = %d\n", (int)bSel.current);
            if (bGrab.changed) logger.Infof("[SONDE] GRAB = %d\n", (int)bGrab.current);
            if (bMenu.changed) logger.Infof("[SONDE] MENU = %d\n", (int)bMenu.current);
            if (bSelG.changed) logger.Infof("[SONDE] SELECT_GAUCHE = %d\n", (int)bSelG.current);
            if (bGrabG.changed) logger.Infof("[SONDE] GRAB_GAUCHE = %d\n", (int)bGrabG.current);
            if (stM.changed) logger.Infof("[SONDE] MOVE = (%.2f, %.2f)\n", (double)stM.current.x, (double)stM.current.y);
            if (stT.changed) logger.Infof("[SONDE] MOVE_RIGHT = (%.2f, %.2f)\n", (double)stT.current.x, (double)stT.current.y);
        }

        const NkVec3f tete = (vues[0].position + vues[1].position) * 0.5f;   // la tête, dans le repère brut du simulateur
        const bool prise = bSel.current || bGrab.current;                    // gâchette ou grip : l'un ou l'autre tient le meuble
        const float32 sx = stT.current.x;

        // ===== Locomotion : rotation par crans de 30 degrés (tant qu'aucun meuble n'est tenu) =====
        if (e.saisi < 0) {
            if (math::NkFabs(sx) > kSeuilCran && e.rearme) {
                const NkQuatf avant = QuatY(e.rig.yaw);
                const NkVec3f teteMonde = avant * tete + e.rig.pos;
                e.rig.yaw += (sx > 0.f) ? -kCran : kCran;            // stick à droite = tourner à droite
                e.rig.pos = teteMonde - QuatY(e.rig.yaw) * tete;     // on pivote autour de la tête : elle ne glisse pas
                e.rearme = false;
            } else if (math::NkFabs(sx) < 0.3f) {
                e.rearme = true;
            }
        }

        // ===== Locomotion : marche continue, dans la direction du regard mais à plat =====
        if (e.marcheRig) {
            if (math::NkFabs(stM.current.x) > kZoneMorte || math::NkFabs(stM.current.y) > kZoneMorte) {
                NkVec3f av = QuatY(e.rig.yaw) * xrn::NkXrForward(vues[0].orientation);
                av.y = 0.f;
                if (av.LenSq() > 1e-6f) av = av.Normalized();
                const NkVec3f droite(-av.z, 0.f, av.x);
                e.rig.pos = e.rig.pos + (av * stM.current.y + droite * stM.current.x) * (kVitesse * dt);
            }
        }

        // ===== Le décalage de l'utilisateur est appliqué aux deux yeux =====
        const NkQuatf q = QuatY(e.rig.yaw);
        for (uint32 i = 0; i < xrn::NK_XR_EYE_COUNT; ++i) {
            vues[i].position = q * vues[i].position + e.rig.pos;
            vues[i].orientation = (q * vues[i].orientation).Normalized();
        }

        // ===== Le rayon : la main si AIM_POSE répond, sinon le regard =====
        xrn::NkXrPose main;
        e.mainValide = session->LocateActionPose(e.vise, scene, tempsAffichage, main) && main.position.LenSq() > 1e-6f;
        if (e.mainValide) {
            e.rayon.o = q * main.position + e.rig.pos;
            e.rayon.d = q * xrn::NkXrForward(main.orientation);
        } else {
            e.rayon.o = (vues[0].position + vues[1].position) * 0.5f;
            e.rayon.d = xrn::NkXrForward(vues[0].orientation);
        }
        e.rayon.d = e.rayon.d.Normalized();

        NkVec3f sol;
        const bool solOk = SolTouche(e.rayon, sol);

        // ===== Survol : le meuble le plus proche touché par le rayon =====
        if (e.saisi < 0) {
            e.survole = -1;
            float32 best = 1e9f;
            for (usize i = 0; i < meubles.Size(); ++i) {
                const float32 t = Viser(meubles[i], e.rayon);
                if (t >= 0.f && t < best && t < kPortee) { best = t; e.survole = (int32)i; }
            }
            e.aPointVise = (e.survole >= 0) || solOk;
            e.pointVise = (e.survole >= 0) ? e.rayon.o + e.rayon.d * best : sol;
        } else {
            e.aPointVise = solOk;
            if (solOk) e.pointVise = sol;
        }

        // ===== Prise et pose : on détecte le front de la prise =====
        if (prise && !e.prisePrec && e.survole >= 0) {
            e.saisi = e.survole;
            const Meuble &m = meubles[(usize)e.saisi];
            e.decX = solOk ? m.centre.x - sol.x : 0.f;   // le meuble garde son décalage par rapport au point visé
            e.decZ = solOk ? m.centre.z - sol.z : 0.f;
            e.bloque = false;
            session->ApplyHaptic(e.vibre, 0.3f, 0.05f);
            logger.Infof("[VR-15] saisi : %s\n", m.nom);
        }
        if (!prise && e.saisi >= 0) {
            const Meuble &m = meubles[(usize)e.saisi];
            logger.Infof("[VR-15] pose : %s en x=%.1f cm, z=%.1f cm, rotation %.0f deg\n", m.nom,
                         (double)(m.centre.x * 100.f), (double)(m.centre.z * 100.f), (double)(m.yaw * 57.29578f));
            e.saisi = -1;
            e.bloque = false;
        }
        e.prisePrec = prise;

        // ===== Meuble tenu : il suit le rayon, tourne avec le stick droit, et ne traverse rien (Collision) =====
        if (e.saisi >= 0) {
            const usize i = (usize)e.saisi;
            if (solOk) {
                const bool atteint = Deplacer(piece, meubles, i, sol.x + e.decX, sol.z + e.decZ);
                if (!atteint && !e.bloque) {   // on ne vibre et on n'écrit qu'au moment où le meuble se coince
                    session->ApplyHaptic(e.vibre, 0.6f, 0.08f);
                    logger.Infof("[VR-15] %s : passage refuse (mur ou meuble)\n", meubles[i].nom);
                }
                e.bloque = !atteint;
            }
            
            // ===== Rotation du meuble tenu : un quart de tour par appui sur un bouton de la main gauche =====
            if (e.saisi >= 0) {
                if (bGrabG.changed && bGrabG.current) Tourner(piece, meubles, e.saisi, kQuart);
                if (bSelG.changed && bSelG.current) Tourner(piece, meubles, e.saisi, -kQuart);
            }
        }
    }

} // namespace vr15
