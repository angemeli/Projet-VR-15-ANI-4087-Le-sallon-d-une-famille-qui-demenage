#include "piece/Piece.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;

namespace vr15 {
    namespace {

        // ---- Cotes relevées (centimètres), voir docs/PIECE.md -----
        // Repère du relevé : u = de gauche a droite le long du mur de la porte,
        // v = du mur du fond vers le mur de la porte, y = hauteur.
        constexpr float32 kLargeur = 650.f;  // l : largeur du mur de la porte
        constexpr float32 kProfondeur = 725.f;  // L : mur de la porte -> mur du fond
        constexpr float32 kHauteur = 290.f;
        constexpr float32 kEpaisseur = 18.f;  // mesurée au mur de la porte, identique ailleurs

        constexpr float32 kPorteGauche = 210.f; // depuis le mur gauche
        constexpr float32 kPorteLarg = 115.f;
        constexpr float32 kPorteHaut = 200.f;

        constexpr float32 kF1DepuisDroite = 45.f; // fenetre 1 : mur de la porte
        constexpr float32 kF1Larg = 180.f;
        constexpr float32 kF1Bas = 100.f;
        constexpr float32 kF1Haut = 100.f;

        constexpr float32 kF2DepuisFond = 130.f; // fenetre 2 : mur gauche
        constexpr float32 kF2Larg = 180.f;
        constexpr float32 kF2Bas = 100.f;
        constexpr float32 kF2Haut = 100.f;

        constexpr float32 kCouloirDepuisFond = 135.f; // porte du couloir : mur droit
        constexpr float32 kCouloirLarg = 120.f;
        constexpr float32 kCouloirHaut = 200.f;

        constexpr float32 kCm = 0.01f; // seule conversion centimètres -> mètres

        // true car le relevé a été fait dos au mur de la porte
        constexpr bool kMiroir = true;

        // Repère du relevé (cm) -> repère monde (m) : origine au centre du sol,
        // +Y en haut, l'avant (-Z) regarde le mur de la porte.
        NkVec3f VersMonde(float32 u, float32 v, float32 y) {
            const float32 dx = u - kLargeur * 0.5f;
            return NkVec3f((kMiroir ? -dx : dx) * kCm, y * kCm, (kProfondeur * 0.5f - v) * kCm);
        }

        Boite BoiteDepuis(float32 u0, float32 u1, float32 v0, float32 v1, float32 y0, float32 y1) {
            const NkVec3f a = VersMonde(u0, v0, y0);
            const NkVec3f b = VersMonde(u1, v1, y1);
            Boite r;
            r.min = NkVec3f(a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z);
            r.max = NkVec3f(a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z);
            return r;
        }

        // Une ouverture dans un mur : position le long du mur (a0..a1) et hauteur (h0..h1), en cm.
        struct Ouverture {
            float32 a0, a1, h0, h1;
        };
        struct Rect {
            float32 a0, a1, y0, y1;
        };

        // Découpe un mur [s0,s1] de hauteur donnée en rectangles pleins autour des
        // ouvertures. Les ouvertures sont triées de gauche a droite, sans chevauchement.
        int Decouper(float32 s0, float32 s1, const Ouverture *ouv, int n, Rect *out, int capacite) {
            int k = 0;
            float32 cur = s0;
            for (int i = 0; i < n; ++i) {
                if (ouv[i].a0 > cur && k < capacite) {
                    out[k++] = Rect{cur, ouv[i].a0, 0.f, kHauteur}; // plein jusqu'à l'ouverture
                }
                if (ouv[i].h0 > 0.f && k < capacite) {
                    out[k++] = Rect{ouv[i].a0, ouv[i].a1, 0.f, ouv[i].h0}; // allégé
                }
                if (ouv[i].h1 < kHauteur && k < capacite) {
                    out[k++] = Rect{ouv[i].a0, ouv[i].a1, ouv[i].h1, kHauteur}; // linteau
                }
                cur = ouv[i].a1;
            }
            if (cur < s1 && k < capacite) {
                out[k++] = Rect{cur, s1, 0.f, kHauteur};
            }
            return k;
        }

        // Mur dont le long est l'axe u (mur de la porte, mur du fond)
        void MurSelonU(Piece &p, float32 u0, float32 u1, float32 v0, float32 v1, const Ouverture *ouv, int n) {
            Rect r[16];
            const int k = Decouper(u0, u1, ouv, n, r, 16);
            for (int i = 0; i < k; ++i) {
                p.murs.PushBack(BoiteDepuis(r[i].a0, r[i].a1, v0, v1, r[i].y0, r[i].y1));
            }
        }

        // Mur dont le long est l'axe v (mur gauche, mur droit)
        void MurSelonV(Piece &p, float32 v0, float32 v1, float32 u0, float32 u1, const Ouverture *ouv, int n) {
            Rect r[16];
            const int k = Decouper(v0, v1, ouv, n, r, 16);
            for (int i = 0; i < k; ++i) {
                p.murs.PushBack(BoiteDepuis(u0, u1, r[i].a0, r[i].a1, r[i].y0, r[i].y1));
            }
        }

    } // namespace

    Piece ConstruirePiece() {
        Piece p;
        const float32 t = kEpaisseur;

        p.sol = BoiteDepuis(0.f, kLargeur, 0.f, kProfondeur, -5.f, 0.f);
        p.plafond = BoiteDepuis(0.f, kLargeur, 0.f, kProfondeur, kHauteur, kHauteur + 5.f);

        // Mur de la porte : porte d'entrée, puis fenêtre 1 (à droite de la porte)
        const Ouverture murPorte[2] = {
            {kPorteGauche, kPorteGauche + kPorteLarg, 0.f, kPorteHaut},
            {kLargeur - kF1DepuisDroite - kF1Larg, kLargeur - kF1DepuisDroite, kF1Bas, kF1Bas + kF1Haut}};
        MurSelonU(p, -t, kLargeur + t, kProfondeur, kProfondeur + t, murPorte, 2);

        // Mur du fond, plein
        MurSelonU(p, -t, kLargeur + t, -t, 0.f, nullptr, 0);

        // Mur gauche : fenêtre 2, mesurée depuis le mur du fond
        const Ouverture murGauche[1] = {{kF2DepuisFond, kF2DepuisFond + kF2Larg, kF2Bas, kF2Bas + kF2Haut}};
        MurSelonV(p, 0.f, kProfondeur, -t, 0.f, murGauche, 1);

        // Mur droit : porte du couloir, mesurée depuis le mur du fond
        const Ouverture murDroit[1] = {{kCouloirDepuisFond, kCouloirDepuisFond + kCouloirLarg, 0.f, kCouloirHaut}};
        MurSelonV(p, 0.f, kProfondeur, kLargeur, kLargeur + t, murDroit, 1);

        // Volume de l'ouverture de la porte d'entrée (largeur x hauteur x épaisseur du mur)
        p.porteEntree = BoiteDepuis(kPorteGauche, kPorteGauche + kPorteLarg, kProfondeur, kProfondeur + t, 0.f, kPorteHaut);
        return p;
    }

    // Compare la salle construite aux cotes de docs/PIECE.md (litteraux saisis a part,
        // pour rattraper une faute de frappe dans les constantes). Tolérance : 2 cm.
        // Cette fonction vérifie aussi qu'aucun morceau de mur ne bouche l'embrasure de la porte d'entrée.
        bool VerifierPiece(const Piece &p) {
            constexpr float32 kTolCm = 2.f;
            int echecs = 0;

            auto verifier = [&](const char *nom, float32 attenduCm, float32 obtenuMetres) {
                const float32 obtenuCm = obtenuMetres * 100.f;
                float32 ecart = obtenuCm - attenduCm;
                if (ecart < 0.f) ecart = -ecart;
                const bool ok = ecart <= kTolCm;
                if (!ok) ++echecs;
                logger.Infof("[verif] %s : attendu %.1f cm | obtenu %.1f cm | ecart %.2f cm | %s\n", nom,
                             double(attenduCm), double(obtenuCm), double(ecart), ok ? "OK" : "ECHEC");
            };

            verifier("largeur du sol (mur de la porte)", 650.f, p.sol.max.x - p.sol.min.x);
            verifier("profondeur du sol (porte -> fond)", 725.f, p.sol.max.z - p.sol.min.z);
            verifier("hauteur sous plafond", 290.f, p.plafond.min.y - p.sol.max.y);
            verifier("porte d'entree : largeur", 115.f, p.porteEntree.max.x - p.porteEntree.min.x);
            verifier("porte d'entree : hauteur", 200.f, p.porteEntree.max.y - p.porteEntree.min.y);
            verifier("porte d'entree : epaisseur du mur", 18.f, p.porteEntree.max.z - p.porteEntree.min.z);
            verifier("fenetre 1 : largeur", 180.f, kF1Larg * kCm);
            verifier("fenetre 1 : hauteur", 100.f, kF1Haut * kCm);
            verifier("fenetre 2 : largeur", 180.f, kF2Larg * kCm);
            verifier("fenetre 2 : hauteur", 100.f, kF2Haut * kCm);
            verifier("porte du couloir : largeur", 120.f, kCouloirLarg * kCm);
            verifier("porte du couloir : hauteur", 200.f, kCouloirHaut * kCm);

            // Aucun mur ne doit traverser le volume de la porte d'entrée.
            auto chevauche = [](const Boite &a, const Boite &b) {
                const float32 e = 0.001f; // 1 mm : les faces qui se touchent ne comptent pas
                return a.min.x < b.max.x - e && a.max.x > b.min.x + e && a.min.y < b.max.y - e &&
                       a.max.y > b.min.y + e && a.min.z < b.max.z - e && a.max.z > b.min.z + e;
            };
            int bouchons = 0;
            for (usize i = 0; i < p.murs.Size(); ++i) {
                if (chevauche(p.murs[i], p.porteEntree)) ++bouchons;
            }
            if (bouchons > 0) ++echecs;
            logger.Infof("[verif] morceaux de mur qui bouchent la porte d'entree : %d | %s\n", bouchons,
                         bouchons == 0 ? "OK" : "ECHEC");

            logger.Infof("[verif] resultat : %s (%d echec(s))\n", echecs == 0 ? "TOUT EST A 2 CM PRES" : "ECHEC", echecs);
            return echecs == 0;
        }

    void AfficherPiece(const Piece &p) {
        auto taille = [](const Boite &b, const char *nom) {
            logger.Infof("[piece] %s : %.2f x %.2f x %.2f m (x %.2f..%.2f, y %.2f..%.2f, z %.2f..%.2f)\n", nom,
                         double(b.max.x - b.min.x), double(b.max.y - b.min.y), double(b.max.z - b.min.z),
                         double(b.min.x), double(b.max.x), double(b.min.y), double(b.max.y), double(b.min.z),
                         double(b.max.z));
        };
        taille(p.sol, "sol");
        taille(p.plafond, "plafond");
        taille(p.porteEntree, "porte entree");
        logger.Infof("[piece] %d morceaux de mur\n", int(p.murs.Size()));
        for (int i = 0; i < int(p.murs.Size()); ++i) {
            taille(p.murs[i], "mur");
        }
    }

} // namespace vr15