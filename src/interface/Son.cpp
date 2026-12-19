#include "interface/Son.h"

#include "NKAudio/NkAudioBus.h"
#include "NKLogger/NkLog.h"
#include <math.h>

using namespace nkentseu;

namespace vr15 {
    namespace {

        // ===== Réglages =====
        constexpr const char *kFichierAmbiance = "data/sons/ambiance_entree.wav";
        constexpr const char *kFichierPrise = "data/sons/prise.wav";
        constexpr const char *kFichierPose = "data/sons/pose.wav";
        constexpr const char *kFichierChoc = "data/sons/choc.wav";

        constexpr float32 kVolumeBusAmbiance = 0.7f; // volume du bus "Ambiance" (se règle ici, sans toucher aux fichiers)
        constexpr float32 kVolumePrise = 0.9f;
        constexpr float32 kVolumePose = 1.0f;
        constexpr float32 kVolumeChoc = 1.0f;

        constexpr float32 kDistMin = 1.0f;           // en dessous : aucune atténuation (événements)
        constexpr float32 kDistMinAmbiance = 2.0f;   // idem pour l'ambiance de la porte
        constexpr float32 kDistMax = 20.0f;          // au-delà : silence
        constexpr float32 kPauseChoc = 0.35f;        // un meuble qui frotte contre un mur ne doit pas déclencher une rafale
        constexpr float32 kRadVersDeg = 57.29578f;

        // Si la mesure --mesure-son montre la gauche et la droite inversées, passer à true :
        // la scène est envoyée au moteur en miroir sur l'axe X (distances inchangées, côtés échangés).
        constexpr bool kMiroirX = false;

        float32 MX(float32 x) { return kMiroirX ? -x : x; }

        // La tête : le milieu des deux yeux, avec son avant et son haut dans le repère de la salle.
        struct Tete {
            NkVec3f pos = NkVec3f(0.f, 1.6f, 0.f);
            NkVec3f avant = NkVec3f(0.f, 0.f, -1.f);
            NkVec3f haut = NkVec3f(0.f, 1.f, 0.f);
        };

        Tete LireTete(const xrn::NkXrView vues[xrn::NK_XR_EYE_COUNT]) {
            Tete t;
            t.pos = (vues[0].position + vues[1].position) * 0.5f;
            t.avant = xrn::NkXrForward(vues[0].orientation);
            t.haut = vues[0].orientation * NkVec3f(0.f, 1.f, 0.f);
            return t;
        }

        void PoserOreilles(const Tete &t) {
            aud::AudioEngine &moteur = aud::AudioEngine::Instance();
            moteur.SetListenerPosition(MX(t.pos.x), t.pos.y, t.pos.z);
            moteur.SetListenerOrientation(MX(t.avant.x), t.avant.y, t.avant.z, MX(t.haut.x), t.haut.y, t.haut.z);
        }

        // Azimut de la source vu de la tête, en degrés : 0 = droit devant, +90 = à droite, 180 = derrière.
        float32 Azimut(const NkVec3f &tete, const NkVec3f &avant, const NkVec3f &source) {
            const float32 hl = sqrtf(avant.x * avant.x + avant.z * avant.z);
            if (hl < 1e-4f) return 0.f; // regard vertical : pas de droite/gauche définie
            const float32 fx = avant.x / hl, fz = avant.z / hl;
            const float32 dx = source.x - tete.x, dz = source.z - tete.z;
            const float32 devant = dx * fx + dz * fz;
            const float32 droite = dx * (-fz) + dz * fx; // la droite de la tête = avant x haut = (-fz, 0, fx)
            return atan2f(droite, devant) * kRadVersDeg;
        }

        // Charge un fichier et le met en mono. Retourne faux (et journalise) s'il manque ou est illisible.
        bool Charger(const char *chemin, aud::AudioSample &sortie) {
            sortie = aud::AudioLoader::Load(chemin);
            if (!sortie.IsValid()) {
                logger.Errorf("[VR-15] son introuvable ou illisible : %s (ce son restera muet)\n", chemin);
                return false;
            }
            const int32 canauxOrigine = sortie.channels;
            if (sortie.channels != 1) aud::AudioLoader::ConvertChannels(sortie, 1);
            logger.Infof("[VR-15] son charge : %s (%d canal(aux) -> 1, %d Hz, %.2f s)\n", chemin, (int)canauxOrigine,
                         (int)sortie.sampleRate, double(sortie.GetDuration()));
            return sortie.IsValid();
        }

        void Liberer(aud::AudioSample &x) {
            if (x.data != nullptr) aud::AudioLoader::Free(x);
        }

        // Les paramètres d'une voix placée dans la salle.
        aud::VoiceParams Voix(const NkVec3f &pos, float32 volume, float32 distMin, const char *bus, bool boucle,
                              bool hrtf) {
            aud::VoiceParams p;
            p.volume = volume;
            p.looping = boucle;
            p.bus = bus;
            p.priority = boucle ? 255 : 128;
            p.source3d.position[0] = MX(pos.x);
            p.source3d.position[1] = pos.y;
            p.source3d.position[2] = pos.z;
            p.source3d.positional = true;
            p.source3d.attenuationModel = aud::AttenuationModel::INVERSE;
            p.source3d.minDistance = distMin;
            p.source3d.maxDistance = kDistMax;
            p.source3d.rolloffFactor = 1.0f;
            p.source3d.useDoppler = false;
            p.source3d.airAbsorption = true; // les aigus s'éteignent avec la distance
            p.source3d.useHrtf = hrtf;
            return p;
        }

        // Joue un bruit d'événement au pied du meuble et journalise sa distance et son azimut.
        void Evenement(EtatSon &s, const aud::AudioSample &son, const char *nom, const Meuble &m, float32 volume,
                       const Tete &t, uint32 &compteur) {
            const NkVec3f pos(m.centre.x, 0.1f, m.centre.z); // le bruit vient du sol, pas du centre du meuble
            const double dist = double((pos - t.pos).Len());
            const double az = double(Azimut(t.pos, t.avant, pos));
            ++compteur;
            if (!son.IsValid()) {
                logger.Infof("[VR-15] son : %s de '%s' a %.2f m, azimut %.0f deg (fichier absent : silence)\n", nom, m.nom, dist, az);
                return;
            }
            aud::AudioEngine::Instance().Play(son, Voix(pos, volume, kDistMin, "SFX", false, s.hrtf));
            logger.Infof("[VR-15] son : %s de '%s' a %.2f m, azimut %.0f deg\n", nom, m.nom, dist, az);
        }

    } // namespace

    bool InitialiserSon(EtatSon &s, const Piece &piece, bool pourMesure) {
        aud::AudioEngineConfig cfg;
        cfg.backend = pourMesure ? aud::AudioBackendType::NULL_OUTPUT : aud::AudioBackendType::AUTO;
        cfg.enableHrtf = true;
        cfg.enableDoppler = false; // les meubles et la tête bougent lentement : l'effet Doppler ne servirait à rien
        cfg.resamplingQuality = aud::ResamplingQuality::SINC_4;

        aud::AudioEngine &moteur = aud::AudioEngine::Instance();
        if (!moteur.Initialize(cfg)) {
            logger.Errorf("[VR-15] son desactive : le moteur audio n'a pas pu demarrer\n");
            return false;
        }
        s.hrtf = moteur.IsHrtfLoaded() || moteur.GenerateSyntheticHrtf();
        logger.Infof("[VR-15] son : moteur %s, %d Hz, latence %.1f ms, HRTF %s\n", moteur.GetBackendName(),
                     (int)moteur.GetSampleRate(), double(moteur.GetLatencyMs()), s.hrtf ? "oui" : "non (panoramique simple)");

        Charger(kFichierAmbiance, s.ambiance);
        Charger(kFichierPrise, s.prise);
        Charger(kFichierPose, s.pose);
        Charger(kFichierChoc, s.choc);

        // L'ambiance a son propre bus : son volume se règle indépendamment des bruits d'événement.
        if (aud::NkAudioBus *bus = moteur.GetOrCreateBus("Ambiance")) bus->SetVolume(kVolumeBusAmbiance);

        s.porte = (piece.porteEntree.min + piece.porteEntree.max) * 0.5f;
        if (s.ambiance.IsValid()) {
            s.voixAmbiance = moteur.Play(s.ambiance, Voix(s.porte, 1.0f, kDistMinAmbiance, "Ambiance", true, s.hrtf));
            logger.Infof("[VR-15] son : ambiance placee a la porte (%.2f ; %.2f ; %.2f) m, en boucle\n", double(s.porte.x),
                         double(s.porte.y), double(s.porte.z));
        }
        s.actif = true;
        return true;
    }

    void MettreAJourSon(EtatSon &s, const xrn::NkXrView vues[xrn::NK_XR_EYE_COUNT],
                        const NkVector<Meuble> &meubles, const EtatInteraction &e, float32 dt) {
        if (!s.actif) return;

        // Les oreilles suivent la tête à chaque image.
        const Tete t = LireTete(vues);
        PoserOreilles(t);

        if (s.attenteChoc > 0.f) s.attenteChoc -= dt;

        // Prise et pose : le meuble tenu a changé depuis l'image précédente.
        if (e.saisi != s.saisiPrec) {
            if (s.saisiPrec >= 0 && usize(s.saisiPrec) < meubles.Size()) {
                Evenement(s, s.pose, "pose", meubles[usize(s.saisiPrec)], kVolumePose, t, s.nbPoses);
            }
            if (e.saisi >= 0 && usize(e.saisi) < meubles.Size()) {
                Evenement(s, s.prise, "prise", meubles[usize(e.saisi)], kVolumePrise, t, s.nbPrises);
            }
            s.saisiPrec = e.saisi;
        }

        // Choc : le meuble tenu vient d'être bloqué (front montant), avec un délai entre deux chocs.
        if (e.saisi >= 0 && usize(e.saisi) < meubles.Size() && e.bloque && !s.bloquePrec && s.attenteChoc <= 0.f) {
            Evenement(s, s.choc, "choc", meubles[usize(e.saisi)], kVolumeChoc, t, s.nbChocs);
            s.attenteChoc = kPauseChoc;
        }
        s.bloquePrec = e.bloque;
    }

    void ArreterSon(EtatSon &s) {
        if (s.actif) {
            aud::AudioEngine &moteur = aud::AudioEngine::Instance();
            moteur.StopAll();
            moteur.Shutdown(); // les échantillons doivent rester valides tant que le moteur joue : on les libère après
            s.actif = false;
            logger.Infof("[VR-15] son : %u prises, %u poses, %u chocs joues\n", (unsigned)s.nbPrises, (unsigned)s.nbPoses,
                         (unsigned)s.nbChocs);
        }
        Liberer(s.ambiance);
        Liberer(s.prise);
        Liberer(s.pose);
        Liberer(s.choc);
    }

    bool MesurerSon(const Piece &piece) {
        EtatSon s;
        if (!InitialiserSon(s, piece, true)) return false;
        if (!s.voixAmbiance.IsValid()) {
            logger.Errorf("[VR-15] mesure impossible : data/sons/ambiance_entree.wav manque\n");
            ArreterSon(s);
            return false;
        }
        aud::AudioEngine &moteur = aud::AudioEngine::Instance();
        moteur.SuspendreSortie(); // plus de thread de sortie : seul RenderToBuffer fait avancer le mixeur, donc le même passage du son est mesuré à chaque fois

        // Direction de la porte vers le centre de la salle (horizontale, unitaire) : on s'éloigne de la porte dans cette direction.
        float32 dx = -s.porte.x, dz = -s.porte.z;
        const float32 ln = sqrtf(dx * dx + dz * dz);
        if (ln > 1e-4f) { dx /= ln; dz /= ln; } else { dx = 0.f; dz = -1.f; }

        constexpr int32 kChauffe = 9600;  // 0,2 s écartées : le temps que le moteur applique la nouvelle pose
        constexpr int32 kTrames = 24000;  // 0,5 s mesurées
        static float32 tampon[kTrames * 2];

        logger.Infof("[VR-15] mesure son : porte en (%.2f ; %.2f ; %.2f) m ; tete a 1.60 m de haut ; ambiance seule\n",
                     double(s.porte.x), double(s.porte.y), double(s.porte.z));

        // Une mesure : la tête à "dist" de la porte, regard (fx, fz), avec ou sans HRTF.
        auto mesurer = [&](const char *nom, float32 dist, float32 fx, float32 fz, bool hrtf) {
            Tete t;
            t.pos = NkVec3f(s.porte.x + dx * dist, 1.6f, s.porte.z + dz * dist);
            t.avant = NkVec3f(fx, 0.f, fz);
            t.haut = NkVec3f(0.f, 1.f, 0.f);
            PoserOreilles(t);
            moteur.SetSourceHRTF(s.voixAmbiance, hrtf);
            moteur.SetPlaybackPosition(s.voixAmbiance, 0.f);
            moteur.RenderToBuffer(tampon, kChauffe, 2);
            moteur.RenderToBuffer(tampon, kTrames, 2);
            double sg = 0.0, sd = 0.0;
            for (int32 i = 0; i < kTrames; ++i) {
                const double g = double(tampon[2 * i]), d = double(tampon[2 * i + 1]);
                sg += g * g;
                sd += d * d;
            }
            const double dbG = 20.0 * log10(sqrt(sg / kTrames) + 1e-9);
            const double dbD = 20.0 * log10(sqrt(sd / kTrames) + 1e-9);
            logger.Infof("[VR-15] mesure son | %-16s | HRTF %d | distance %.2f m | azimut %.0f deg | G %.1f dBFS | D %.1f dBFS | D-G %.1f dB\n",
                         nom, int(hrtf), double((s.porte - t.pos).Len()), double(Azimut(t.pos, t.avant, s.porte)), dbG, dbD, dbD - dbG);
        };

        // Face à la porte : le sens de la porte vue de la tête est (-dx, -dz).
        const float32 ax = -dx, az = -dz;
        for (int32 mode = 1; mode >= 0; --mode) {
            const bool h = (mode == 1);
            if (h) {
                mesurer("face 1 m", 1.f, ax, az, true);
                mesurer("face 6 m", 6.f, ax, az, true);
            }
            mesurer("face 3 m", 3.f, ax, az, h);
            mesurer("porte a droite", 3.f, az, -ax, h);   // avant = haut x direction de la porte -> la porte est à droite
            mesurer("porte a gauche", 3.f, -az, ax, h);
            mesurer("dos a la porte", 3.f, -ax, -az, h);
        }

        ArreterSon(s);
        return true;
    }

} // namespace vr15
