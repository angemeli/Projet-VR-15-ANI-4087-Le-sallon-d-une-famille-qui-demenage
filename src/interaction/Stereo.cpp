#include "interaction/Stereo.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

namespace vr15 {
    namespace {

        // Le plan proche : un point plus près de l'oeil que 5 cm n'est pas projeté.
        constexpr float32 kProche = 0.05f;

        // Tout ce qui ne change pas pendant le dessin d'un oeil, calculé une seule fois.
        struct Oeil {
            NkVec3f position;
            math::NkQuatf inverse;                      // inverse de l'orientation de l'oeil
            float32 gauche, droite, haut, bas;          // tangentes du champ de vision
            float32 parLargeur, parHauteur;             // 1 / (droite - gauche), 1 / (haut - bas)
        };

        Oeil PreparerOeil(const nkxr::NkXrView &vue) {
            Oeil o;
            o.position = vue.position;
            o.inverse = vue.orientation.Conjugate();
            o.gauche = math::NkTan(vue.fov.angleLeft);
            o.droite = math::NkTan(vue.fov.angleRight);
            o.haut = math::NkTan(vue.fov.angleUp);
            o.bas = math::NkTan(vue.fov.angleDown);
            o.parLargeur = 1.f / (o.droite - o.gauche);
            o.parHauteur = 1.f / (o.haut - o.bas);
            return o;
        }

        // (adapté de l'exemple MonProjetVR du kit R3D 1.1.0)
        // Un point du monde dans le repère de l'oeil (l'oeil regarde vers -Z, Y vers le haut).
        NkVec3f VersOeil(const Oeil &o, const NkVec3f &monde) {
            return o.inverse * (monde - o.position);
        }

        // (adapté de l'exemple) Projette un point du repère de l'oeil dans le panneau.
        NkVec2f Projeter(const Oeil &o, const Panneau &p, const NkVec3f &local) {
            const float32 tx = local.x / -local.z;
            const float32 ty = local.y / -local.z;
            const float32 u = (tx - o.gauche) * o.parLargeur;
            const float32 v = (o.haut - ty) * o.parHauteur;
            return {p.x + u * p.l, p.y + v * p.h};
        }

        // (adapté de l'exemple, algorithme de Liang-Barsky) Garde la partie d'un segment
        // qui tombe dans le panneau, pour qu'une ligne ne déborde pas chez l'autre oeil.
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

        // Un segment déjà exprimé dans le repère de l'oeil : la partie derrière le plan proche
        // est coupée, puis le segment est tracé dans le panneau.
        void SegmentOeil(NkRender2D *r2d, const Oeil &o, const Panneau &p, NkVec3f la, NkVec3f lb,
                         const NkVec4f &couleur, float32 epaisseur) {
            const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
            if (!aDevant && !bDevant) return;
            if (!aDevant || !bDevant) {
                const float32 t = (-kProche - la.z) / (lb.z - la.z);
                const NkVec3f coupe = {la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche};
                if (!aDevant) la = coupe; else lb = coupe;
            }
            NkVec2f ea = Projeter(o, p, la), eb = Projeter(o, p, lb);
            if (CouperAuPanneau(p, ea, eb)) r2d->DrawLine(ea, eb, couleur, epaisseur);
        }

        // Un segment du monde.
        void Segment(NkRender2D *r2d, const Oeil &o, const Panneau &p, const NkVec3f &a, const NkVec3f &b,
                     const NkVec4f &couleur, float32 epaisseur) {
            SegmentOeil(r2d, o, p, VersOeil(o, a), VersOeil(o, b), couleur, epaisseur);
        }

        // Vrai si les 8 coins sont du même côté extérieur du champ de vision : la boite est invisible.
        bool HorsChamp(const Oeil &o, const NkVec3f c[8]) {
            int32 derriere = 0, aGauche = 0, aDroite = 0, auDessus = 0, enDessous = 0;
            for (int32 i = 0; i < 8; ++i) {
                const float32 d = -c[i].z; // distance devant l'oeil
                if (d < kProche) ++derriere;
                if (c[i].x < o.gauche * d) ++aGauche;
                if (c[i].x > o.droite * d) ++aDroite;
                if (c[i].y > o.haut * d) ++auDessus;
                if (c[i].y < o.bas * d) ++enDessous;
            }
            return derriere == 8 || aGauche == 8 || aDroite == 8 || auDessus == 8 || enDessous == 8;
        }

        // Les 12 arêtes d'une boite, à partir de ses coins dans le repère de l'oeil.
        // Les bits de l'indice d'un coin choisissent son côté sur x, y et z.
        void DessinerAretes(NkRender2D *r2d, const Oeil &o, const Panneau &p, const NkVec3f c[8],
                            const NkVec4f &couleur, float32 epaisseur) {
            if (HorsChamp(o, c)) return;
            // Une arête relie deux coins qui ne diffèrent que par un bit.
            for (int32 i = 0; i < 8; ++i) {
                for (int32 b = 0; b < 3; ++b) {
                    const int32 j = i ^ (1 << b);
                    if (j > i) SegmentOeil(r2d, o, p, c[i], c[j], couleur, epaisseur);
                }
            }
        }

        // Une boite alignée sur les axes (sol, plafond, murs, porte).
        void DessinerBoite(NkRender2D *r2d, const Oeil &o, const Panneau &p, const Boite &b,
                           const NkVec4f &couleur) {
            NkVec3f c[8];
            for (int32 i = 0; i < 8; ++i) {
                const NkVec3f monde(i & 1 ? b.max.x : b.min.x, i & 2 ? b.max.y : b.min.y, i & 4 ? b.max.z : b.min.z);
                c[i] = VersOeil(o, monde);
            }
            DessinerAretes(r2d, o, p, c, couleur, 2.f);
        }

        // Un meuble : la boite est tournée de "yaw" autour de Y puis posée à son centre.
        void DessinerMeuble(NkRender2D *r2d, const Oeil &o, const Panneau &p, const Meuble &m,
                            const NkVec4f &couleur, float32 epaisseur) {
            NkVec3f c[8];
            for (int32 i = 0; i < 8; ++i) {
                const NkVec3f local((i & 1 ? 1.f : -1.f) * m.largeur * 0.5f, (i & 2 ? 1.f : -1.f) * m.hauteur * 0.5f,
                                    (i & 4 ? 1.f : -1.f) * m.profondeur * 0.5f);
                c[i] = VersOeil(o, m.centre + DuLocalAuMonde(m.yaw, local));
            }
            DessinerAretes(r2d, o, p, c, couleur, epaisseur);
        }

        // Le mètre virtuel : 1 m exactement, pose au sol à 1,5 m devant l'origine,
        // gradué tous les 10 cm (graduations plus hautes à 0,5 cm et 1 m).
        void DessinerMetre(NkRender2D *r2d, const Oeil &o, const Panneau &p) {
            const NkVec4f jaune = {1.00f, 0.90f, 0.20f, 1.f};
            const float32 y = 0.02f, z = -1.5f;
            Segment(r2d, o, p, {-0.5f, y, z}, {0.5f, y, z}, jaune, 3.f);
            for (int32 i = 0; i <= 10; ++i) {
                const float32 x = -0.5f + 0.1f * (float32)i;
                const float32 h = (i % 5 == 0) ? 0.10f : 0.05f;
                Segment(r2d, o, p, {x, y, z}, {x, y + h, z}, jaune, 2.f);
            }
        }

    } // namespace

    void DessinerOeil(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const Piece &piece,
                      const NkVector<Meuble> &meubles, const EtatInteraction &etat) {
        r2d->FillRect({p.x, p.y, p.l, p.h}, {0.06f, 0.07f, 0.10f, 1.f});

        const Oeil o = PreparerOeil(vue);

        // Quadrillage du sol : un trait par mètre
        const NkVec4f grille = {0.25f, 0.27f, 0.33f, 1.f};
        for (int32 i = -5; i <= 5; ++i) {
            const float32 k = (float32)i;
            if (k > piece.sol.min.x && k < piece.sol.max.x) {
                Segment(r2d, o, p, {k, 0.f, piece.sol.min.z}, {k, 0.f, piece.sol.max.z}, grille, 1.f);
            }
            if (k > piece.sol.min.z && k < piece.sol.max.z) {
                Segment(r2d, o, p, {piece.sol.min.x, 0.f, k}, {piece.sol.max.x, 0.f, k}, grille, 1.f);
            }
        }

        DessinerBoite(r2d, o, p, piece.sol, {0.45f, 0.48f, 0.55f, 1.f});
        DessinerBoite(r2d, o, p, piece.plafond, {0.35f, 0.37f, 0.43f, 1.f});
        for (usize i = 0; i < piece.murs.Size(); ++i) {
            DessinerBoite(r2d, o, p, piece.murs[i], {0.55f, 0.70f, 0.85f, 1.f});
        }
        // L'embrasure de la porte d'entrée, en orange : c'est elle que les meubles traverseront.
        DessinerBoite(r2d, o, p, piece.porteEntree, {0.95f, 0.60f, 0.20f, 1.f});

        // Les meubles : jaune au repos, clair s'ils sont survolés, verts s'ils sont tenus, rouges si le passage est refusé.
        for (usize i = 0; i < meubles.Size(); ++i) {
            NkVec4f couleur = {0.85f, 0.75f, 0.45f, 1.f};
            float32 epaisseur = 2.f;
            if ((int32)i == etat.saisi) {
                couleur = etat.bloque ? NkVec4f{0.95f, 0.30f, 0.30f, 1.f} : NkVec4f{0.40f, 0.95f, 0.50f, 1.f};
                epaisseur = 3.f;
            } else if ((int32)i == etat.survole) {
                couleur = {1.00f, 1.00f, 0.65f, 1.f};
                epaisseur = 3.f;
            }
            DessinerMeuble(r2d, o, p, meubles[i], couleur, epaisseur);
        }

        // Le réticule : une croix au point visé, et un trait qui part de la main (ou de sous le regard).
        if (etat.aPointVise) {
            const NkVec3f h = etat.pointVise;
            const NkVec4f blanc = {1.f, 1.f, 1.f, 1.f};
            Segment(r2d, o, p, {h.x - 0.1f, h.y + 0.01f, h.z}, {h.x + 0.1f, h.y + 0.01f, h.z}, blanc, 2.f);
            Segment(r2d, o, p, {h.x, h.y + 0.01f, h.z - 0.1f}, {h.x, h.y + 0.01f, h.z + 0.1f}, blanc, 2.f);
            const NkVec3f depart = etat.rayon.o + etat.rayon.d * 0.4f + NkVec3f(0.f, -0.25f, 0.f);
            Segment(r2d, o, p, depart, h, {1.f, 1.f, 1.f, 0.6f}, 1.f);
        }

        DessinerMetre(r2d, o, p);
        r2d->DrawRect({p.x, p.y, p.l, p.h}, {0.5f, 0.5f, 0.55f, 1.f}, 1.f);
    }

} // namespace vr15
