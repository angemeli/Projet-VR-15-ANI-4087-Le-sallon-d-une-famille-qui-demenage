#include "interface/PanneauInfo.h"

#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace vr15 {
    namespace {

        // ===== Dimensions du panneau et de ses lettres (la lisibilité se règle ici, en mètres) =====
        constexpr float32 kLargeur = 1.30f;   // m
        constexpr float32 kHauteur = 0.72f;  // m
        constexpr float32 kMarge = 0.06f;   // m, entre le bord et le texte
        constexpr float32 kDistance = 1.8f;  // m : le panneau est posé à cette distance devant la personne
        constexpr float32 kBaisse = 0.15f;  // m : son centre est un peu sous le niveau des yeux
        constexpr float32 kBord = 0.45f;   // m : distance minimale du panneau aux murs
        constexpr float32 kTitre = 0.065f;  // m : hauteur de lettre du titre (environ 2,1 deg à 1,8 m)
        constexpr float32 kCorps = 0.055f;  // m : hauteur de lettre du corps (environ 1,75 deg à 1,8 m)
        constexpr float32 kPied = 0.042f;   // m : hauteur de lettre du pied (environ 1,3 deg à 1,8 m)
        constexpr float32 kPoliceTaillePx = 48.f;  // taille de l'atlas de la police (réduite à l'affichage)
        constexpr float32 kProche = 0.05f;   // plan proche, comme dans Stereo.cpp

        // Mettre à false si la police n'affiche pas les accents (é, è, à...). Dans ce cas le texte passe sans accents.
        constexpr bool kAccents = true;

        constexpr uint32 Rgba(uint32 r, uint32 g, uint32 b, uint32 a) { return (r << 24) | (g << 16) | (b << 8) | a; }
        constexpr uint32 kJaune = Rgba(255, 230, 128, 255);
        constexpr uint32 kVert = Rgba(120, 240, 140, 255);
        constexpr uint32 kRouge = Rgba(255, 110, 100, 255);
        constexpr uint32 kBlanc = Rgba(240, 240, 245, 255);
        constexpr uint32 kGris = Rgba(160, 165, 175, 255);

        // ===== Petits outils de texte (pas de snprintf : on ajoute morceau par morceau à un tampon borné) =====
        void Ajouter(char *dst, int32 cap, const char *s) {
            int32 n = 0;
            while (dst[n] != '\0') ++n;
            while (*s != '\0' && n < cap - 1) dst[n++] = *s++;
            dst[n] = '\0';
        }

        void AjouterEntier(char *dst, int32 cap, int32 v) {
            char chiffres[12];
            int32 k = 0;
            const bool negatif = v < 0;
            if (negatif) v = -v;
            if (v == 0) chiffres[k++] = '0';
            while (v > 0 && k < 11) { chiffres[k++] = (char)('0' + v % 10); v /= 10; }
            char sortie[14];
            int32 j = 0;
            if (negatif) sortie[j++] = '-';
            while (k > 0) sortie[j++] = chiffres[--k];
            sortie[j] = '\0';
            Ajouter(dst, cap, sortie);
        }

        // Retire les accents du texte UTF-8 (é -> e...). Les autres caractères passent tels quels.
        void SansAccents(const char *s, char *sortie, int32 cap) {
            int32 n = 0;
            while (*s != '\0' && n < cap - 1) {
                const unsigned char c = (unsigned char)*s;
                if (c == 0xC3 && s[1] != '\0') {
                    char r = '?';
                    switch ((unsigned char)s[1]) {
                        case 0xA9: case 0xA8: case 0xAA: case 0xAB: r = 'e'; break;
                        case 0xA0: case 0xA2: r = 'a'; break;
                        case 0xAE: case 0xAF: r = 'i'; break;
                        case 0xB4: r = 'o'; break;
                        case 0xB9: case 0xBB: r = 'u'; break;
                        case 0xA7: r = 'c'; break;
                        case 0x89: case 0x88: r = 'E'; break;
                        case 0x80: r = 'A'; break;
                        default: break;
                    }
                    sortie[n++] = r;
                    s += 2;
                } else {
                    sortie[n++] = *s++;
                }
            }
            sortie[n] = '\0';
        }

        // Réserve la ligne suivante du panneau (la dernière est réécrite si le panneau est plein).
        LignePanneau &Nouvelle(EtatPanneau &e, float32 tailleM, uint32 couleur, float32 apres = 0.f, bool bas = false) {
            if (e.nb >= kLignesMax) e.nb = kLignesMax - 1;
            LignePanneau &l = e.lignes[e.nb++];
            l.texte[0] = '\0';
            l.tailleM = tailleM;
            l.couleur = couleur;
            l.apres = apres;
            l.bas = bas;
            return l;
        }

        // ===== Le texte du panneau : il dépend de ce que fait la personne =====
        void ConstruireContenu(EtatPanneau &e, const EtatInteraction &i, const nkentseu::NkVector<Meuble> &meubles) {
            e.nb = 0;
            const int32 n = (int32)meubles.Size();
            const bool tient = i.saisi >= 0 && i.saisi < n;
            const bool vise = !tient && i.survole >= 0 && i.survole < n;

            if (tient && i.bloque) {
                const Meuble &m = meubles[(usize)i.saisi];
                Ajouter(Nouvelle(e, kTitre, kRouge, 0.03f).texte, 96, "Passage refusé");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, m.nom);
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Un mur ou un meuble le bloque.");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Visez ailleurs, ou tournez-le :");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Maj gauche / clic molette.");
            } else if (tient) {
                const Meuble &m = meubles[(usize)i.saisi];
                int32 deg = (int32)(m.yaw * 57.29578f + (m.yaw >= 0.f ? 0.5f : -0.5f)) % 360;
                if (deg < 0) deg += 360;
                LignePanneau &t = Nouvelle(e, kTitre, kVert, 0.03f);
                Ajouter(t.texte, 96, "Vous tenez : ");
                Ajouter(t.texte, 96, m.nom);
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Visez le sol pour le déplacer.");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Maj gauche : tourner de +90 deg.");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Clic molette : tourner de -90 deg.");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Relâchez le clic : le poser.");
                LignePanneau &o = Nouvelle(e, kCorps, kGris);
                Ajouter(o.texte, 96, "Orientation : ");
                AjouterEntier(o.texte, 96, deg);
                Ajouter(o.texte, 96, " deg");
            } else if (vise) {
                const Meuble &m = meubles[(usize)i.survole];
                Ajouter(Nouvelle(e, kTitre, kJaune, 0.03f).texte, 96, m.nom);
                LignePanneau &d = Nouvelle(e, kCorps, kBlanc);
                Ajouter(d.texte, 96, "Dimensions : ");
                AjouterEntier(d.texte, 96, (int32)(m.profondeur * 100.f + 0.5f));
                Ajouter(d.texte, 96, " x ");
                AjouterEntier(d.texte, 96, (int32)(m.largeur * 100.f + 0.5f));
                Ajouter(d.texte, 96, " x ");
                AjouterEntier(d.texte, 96, (int32)(m.hauteur * 100.f + 0.5f));
                Ajouter(d.texte, 96, " cm");
                Ajouter(Nouvelle(e, kCorps, kGris, 0.02f).texte, 96, "(profondeur x largeur x hauteur)");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Clic gauche ou droit : le saisir.");
            } else {
                Ajouter(Nouvelle(e, kTitre, kJaune, 0.03f).texte, 96, "Visez un meuble");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Pointez la main (ou le regard) vers lui.");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "Clic gauche ou droit : le saisir.");
                Ajouter(Nouvelle(e, kCorps, kBlanc).texte, 96, "ZQSD : marcher dans le salon.");
            }
            Ajouter(Nouvelle(e, kPied, kGris, 0.f, true).texte, 96, "Tab : replacer ce panneau devant vous");
        }

        float32 Borner(float32 v, float32 lo, float32 hi) { return v < lo ? lo : (v > hi ? hi : v); }

        // Pose le panneau devant la personne, à kDistance, dans la direction de son regard (mise à plat).
        // Il reste dans la salle : un mur derrière lui le rapprocherait de la personne, et le journal le dit.
        void Placer(EtatPanneau &e, const NkVec3f &tete, const xrn::NkXrView &vue, const Piece &piece) {
            NkVec3f f = xrn::NkXrForward(vue.orientation);
            f.y = 0.f;
            f = (f.LenSq() > 1e-4f) ? f.Normalized() : NkVec3f(0.f, 0.f, -1.f);
            NkVec3f c = tete + f * kDistance;
            c.y = tete.y - kBaisse;
            if (c.y < kHauteur * 0.5f + 0.15f) c.y = kHauteur * 0.5f + 0.15f;   // le bas du panneau reste au-dessus du sol
            c.x = Borner(c.x, piece.sol.min.x + kBord, piece.sol.max.x - kBord);
            c.z = Borner(c.z, piece.sol.min.z + kBord, piece.sol.max.z - kBord);
            e.centre = c;
            e.place = true;

            // La mesure de lisibilité : la taille angulaire des lettres (petit angle : hauteur / distance).
            const float32 dist = (c - tete).Len();
            logger.Infof("[VR-15] panneau place : distance %.2f m ; lettres du corps %.2f deg, du titre %.2f deg, du pied %.2f deg\n",
                         (double)dist, (double)(kCorps / dist * 57.29578f), (double)(kTitre / dist * 57.29578f),
                         (double)(kPied / dist * 57.29578f));
        }

        // ===== Projection : les mêmes fonctions que Stereo.cpp (adaptées de l'exemple MonProjetVR du kit) =====
        NkVec3f VersOeil(const xrn::NkXrView &vue, const NkVec3f &monde) {
            return vue.orientation.Conjugate() * (monde - vue.position);
        }

        NkVec2f Projeter(const xrn::NkXrView &vue, const Panneau &p, const NkVec3f &local) {
            const float32 tx = local.x / -local.z;
            const float32 ty = local.y / -local.z;
            const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
            const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
            const float32 u = (tx - gauche) / (droite - gauche);
            const float32 v = (haut - ty) / (haut - bas);
            return {p.x + u * p.l, p.y + v * p.h};
        }

        // Liang-Barsky : garde la partie d'un segment qui tombe dans le panneau de l'oeil.
        bool CouperAuPanneau(const Panneau &p, NkVec2f &a, NkVec2f &b) {
            const float32 dx = b.x - a.x, dy = b.y - a.y;
            const float32 pk[4] = {-dx, dx, -dy, dy};
            const float32 qk[4] = {a.x - p.x, p.x + p.l - a.x, a.y - p.y, p.y + p.h - a.y};
            float32 t0 = 0.f, t1 = 1.f;
            for (int32 i = 0; i < 4; ++i) {
                if (pk[i] == 0.f) {
                    if (qk[i] < 0.f) return false;
                    continue;
                }
                const float32 t = qk[i] / pk[i];
                if (pk[i] < 0.f) {
                    if (t > t1) return false;
                    if (t > t0) t0 = t;
                } else {
                    if (t < t0) return false;
                    if (t < t1) t1 = t;
                }
            }
            const NkVec2f debut = {a.x + dx * t0, a.y + dy * t0};
            b = {a.x + dx * t1, a.y + dy * t1};
            a = debut;
            return true;
        }

        // Distance signée d'un point au côté "cote" du panneau de l'oeil (positive = dedans).
        float32 DedansDe(const Panneau &p, int32 cote, const NkVec2f &v) {
            switch (cote) {
                case 0: return v.x - p.x;
                case 1: return p.x + p.l - v.x;
                case 2: return v.y - p.y;
                default: return p.y + p.h - v.y;
            }
        }

        // Sutherland-Hodgman : découpe un polygone convexe par le rectangle du panneau, un côté après l'autre.
        // Sert au fond du panneau, pour qu'il ne déborde pas chez l'autre oeil. Renvoie le nombre de sommets.
        int32 CouperPolygone(const Panneau &p, const NkVec2f *entree, int32 n, NkVec2f *sortie) {
            NkVec2f a[16], b[16];
            for (int32 i = 0; i < n; ++i) a[i] = entree[i];
            NkVec2f *src = a, *dst = b;
            for (int32 cote = 0; cote < 4 && n > 0; ++cote) {
                int32 m = 0;
                for (int32 i = 0; i < n; ++i) {
                    const NkVec2f P = src[i], Q = src[(i + 1) % n];
                    const float32 dp = DedansDe(p, cote, P), dq = DedansDe(p, cote, Q);
                    const bool coupe = (dp >= 0.f) != (dq >= 0.f);
                    NkVec2f inter = P;
                    if (coupe) {
                        const float32 t = dp / (dp - dq);
                        inter = {P.x + (Q.x - P.x) * t, P.y + (Q.y - P.y) * t};
                    }
                    if (dp >= 0.f && m < 15) dst[m++] = P;
                    if (coupe && m < 15) dst[m++] = inter;
                }
                NkVec2f *tmp = src; src = dst; dst = tmp;
                n = m;
            }
            for (int32 i = 0; i < n; ++i) sortie[i] = src[i];
            return n;
        }

    } // namespace

    bool InitialiserPanneau(EtatPanneau &e, NkTextRenderer *texte) {
        e.texte = texte;
        if (texte == nullptr) return false;
        // La police Inter est embarquée dans le kit : aucun fichier à livrer. Sinon, la police par défaut du moteur.
        if (NkFontEmbedded::IsAvailable(NkEmbeddedFontId::Inter)) {
            const NkEmbeddedFontData *d = NkFontEmbedded::GetData(NkEmbeddedFontId::Inter);
            nkft_uint32 taille = 0;
            e.ttf = (d != nullptr) ? (void *)NkFontEmbedded::DecompressData(*d, &taille) : nullptr;
            if (e.ttf != nullptr) {
                e.police = texte->LoadFontFromMemory((const uint8 *)e.ttf, (uint32)taille, kPoliceTaillePx, false);
            }
        }
        if (e.ttf == nullptr) {
            logger.Infof("[VR-15] panneau : police Inter indisponible, police par defaut du moteur\n");
            e.police = texte->GetDefaultFont();
        }
        return true;
    }

    void ArreterPanneau(EtatPanneau &e) {
        if (e.texte != nullptr && e.ttf != nullptr) e.texte->UnloadFont(e.police);
        if (e.ttf != nullptr) NkFontEmbedded::FreeDecompressedData((nkft_uint8 *)e.ttf);
        e.ttf = nullptr;
        e.texte = nullptr;
    }

    void MettreAJourPanneau(EtatPanneau &e, xrn::NkXrSession *session, const EtatInteraction &inter,
                            const xrn::NkXrView vues[xrn::NK_XR_EYE_COUNT], const Piece &piece,
                            const nkentseu::NkVector<Meuble> &meubles) {
        if (e.texte == nullptr) return;
        const NkVec3f tete = (vues[0].position + vues[1].position) * 0.5f;

        // Tab (MENU) : replace le panneau devant la personne ; la toute première image le pose aussi.
        bool replacer = !e.place;
        if (inter.menu != 0) {
            xrn::NkXrActionStateBool bMenu;
            session->GetActionStateBool(inter.menu, bMenu);
            if (bMenu.changed && bMenu.current) replacer = true;
        }
        if (replacer) Placer(e, tete, vues[0], piece);

        // Le panneau garde sa place mais se tourne vers la personne (autour de Y seulement : il reste vertical).
        NkVec3f vers = tete - e.centre;
        vers.y = 0.f;
        if (vers.LenSq() > 1e-4f) {
            vers = vers.Normalized();
            e.droite = NkVec3f(vers.z, 0.f, -vers.x);   // la droite de la personne qui regarde le panneau
        }

        ConstruireContenu(e, inter, meubles);
    }

    void DessinerPanneauInfo(NkRender2D *r2d, const xrn::NkXrView &vue, const Panneau &p, const EtatPanneau &e) {
        if (!e.place || e.nb == 0 || e.texte == nullptr) return;

        // Les quatre coins dans la salle : haut gauche, haut droit, bas droit, bas gauche.
        const NkVec3f haut(0.f, 1.f, 0.f);
        const NkVec3f dl = e.droite * (kLargeur * 0.5f), dh = haut * (kHauteur * 0.5f);
        const NkVec3f monde[4] = {e.centre - dl + dh, e.centre + dl + dh, e.centre + dl - dh, e.centre - dl - dh};

        // Un coin derrière le plan proche : on ne dessine pas ce panneau (il est sur la personne ou derrière elle).
        NkVec2f ecran[4];
        for (int32 i = 0; i < 4; ++i) {
            const NkVec3f loc = VersOeil(vue, monde[i]);
            if (loc.z > -kProche) return;
            ecran[i] = Projeter(vue, p, loc);
        }

        // Le fond : un quadrilatère sombre, découpé au rectangle de l'oeil puis rempli en éventail.
        NkVec2f poly[16];
        const int32 n = CouperPolygone(p, ecran, 4, poly);
        for (int32 i = 1; i + 1 < n; ++i) r2d->FillTriangle(poly[0], poly[i], poly[i + 1], {0.04f, 0.05f, 0.08f, 0.90f});

        // Le cadre, segment par segment, découpé comme les segments de Stereo.cpp.
        for (int32 i = 0; i < 4; ++i) {
            NkVec2f a = ecran[i], b = ecran[(i + 1) % 4];
            if (CouperAuPanneau(p, a, b)) r2d->DrawLine(a, b, {0.95f, 0.75f, 0.30f, 1.f}, 3.f);
        }

        // Le texte : le panneau est vu presque de face, donc on place les lignes avec une transformation affine
        // (x, y en mètres depuis le coin haut gauche -> pixels) et on prend l'échelle moyenne en pixels par mètre.
        const NkVec2f ex = {(ecran[1].x - ecran[0].x) / kLargeur, (ecran[1].y - ecran[0].y) / kLargeur};
        const NkVec2f ey = {(ecran[3].x - ecran[0].x) / kHauteur, (ecran[3].y - ecran[0].y) / kHauteur};
        const float32 echelle = 0.5f * (NkVec3f(ex.x, ex.y, 0.f).Len() + NkVec3f(ey.x, ey.y, 0.f).Len());

        float32 y = kMarge;
        for (int32 i = 0; i < e.nb; ++i) {
            const LignePanneau &l = e.lignes[i];
            char tampon[128];
            if (kAccents) { tampon[0] = '\0'; Ajouter(tampon, 128, l.texte); }
            else SansAccents(l.texte, tampon, 128);

            float32 taillePx = l.tailleM * echelle;
            float32 largPx = e.texte->CalcTextWidth(tampon, e.police, taillePx);
            const float32 maxPx = (kLargeur - 2.f * kMarge) * echelle;
            if (largPx > maxPx && largPx > 0.f) {   // une ligne trop longue rétrécit plutôt que de sortir du panneau
                taillePx *= maxPx / largPx;
                largPx = maxPx;
            }
            const float32 ym = l.bas ? (kHauteur - kMarge - l.tailleM * 1.35f) : y;
            const NkVec2f pos = {ecran[0].x + ex.x * kMarge + ey.x * ym, ecran[0].y + ex.y * kMarge + ey.y * ym};

            // La ligne n'est dessinée que si elle tient ENTIÈREMENT dans l'oeil : le texte ne se découpe pas,
            // et une ligne coupée à moitié déborderait chez l'autre oeil.
            if (pos.x >= p.x && pos.y >= p.y && pos.x + largPx <= p.x + p.l && pos.y + taillePx * 1.2f <= p.y + p.h) {
                e.texte->DrawText(pos, tampon, e.police, taillePx, l.couleur);
            }
            if (!l.bas) y += l.tailleM * 1.35f + l.apres;
        }
    }

} // namespace vr15