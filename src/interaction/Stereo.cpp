#include "interaction/Stereo.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

namespace vr15 {
    namespace {

        // Le plan proche : un point plus près de l'oeil que 5 cm n'est pas projeté.
        constexpr float32 kProche = 0.05f;

        // (adapté de l'exemple MonProjetVR du kit R3D 1.1.0)
        // Un point du monde dans le repère de l'oeil (l'oeil regarde vers -Z, Y vers le haut).
        NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
            return vue.orientation.Conjugate() * (monde - vue.position);
        }

        // (adapté de l'exemple) Projette un point du repère de l'oeil dans le panneau.
        NkVec2f Projeter(const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &local) {
            const float32 tx = local.x / -local.z;
            const float32 ty = local.y / -local.z;
            const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
            const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
            const float32 u = (tx - gauche) / (droite - gauche);
            const float32 v = (haut - ty) / (haut - bas);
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

        // (adapté de l'exemple) Un segment du monde : la partie derrière le plan proche
        // est coupée, puis le segment est tracé dans le panneau.
        void Segment(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &a, const NkVec3f &b,
                     const NkVec4f &couleur, float32 epaisseur) {
            NkVec3f la = VersOeil(vue, a), lb = VersOeil(vue, b);
            const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
            if (!aDevant && !bDevant) return;
            if (!aDevant || !bDevant) {
                const float32 t = (-kProche - la.z) / (lb.z - la.z);
                const NkVec3f coupe = {la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche};
                if (!aDevant) la = coupe; else lb = coupe;
            }
            NkVec2f ea = Projeter(vue, p, la), eb = Projeter(vue, p, lb);
            if (CouperAuPanneau(p, ea, eb)) r2d->DrawLine(ea, eb, couleur, epaisseur);
        }

        // Les 12 arêtes d'une boite.
        void DessinerBoite(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const Boite &b,
                           const NkVec4f &couleur) {
            const NkVec3f c[8] = {{b.min.x, b.min.y, b.min.z}, {b.max.x, b.min.y, b.min.z},
                                  {b.max.x, b.max.y, b.min.z}, {b.min.x, b.max.y, b.min.z},
                                  {b.min.x, b.min.y, b.max.z}, {b.max.x, b.min.y, b.max.z},
                                  {b.max.x, b.max.y, b.max.z}, {b.min.x, b.max.y, b.max.z}};
            const int32 aretes[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                                         {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
            for (int32 i = 0; i < 12; ++i) {
                Segment(r2d, vue, p, c[aretes[i][0]], c[aretes[i][1]], couleur, 2.f);
            }
        }
        
        // Les 12 arêtes d'un meuble : la boite est tournée de "yaw" autour de Y puis posée à son centre.
        void DessinerMeuble(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const Meuble &m,
                            const NkVec4f &couleur, float32 epaisseur) {
            NkVec3f c[8];
            for (int32 i = 0; i < 8; ++i) {
                // Les bits de i choisissent le signe sur chaque axe : x = largeur, y = hauteur, z = profondeur.
                const NkVec3f local((i & 1 ? 1.f : -1.f) * m.largeur * 0.5f, (i & 2 ? 1.f : -1.f) * m.hauteur * 0.5f,
                                    (i & 4 ? 1.f : -1.f) * m.profondeur * 0.5f);
                c[i] = m.centre + DuLocalAuMonde(m.yaw, local);
            }
            // Une arête relie deux coins qui ne diffèrent que par un bit.
            for (int32 i = 0; i < 8; ++i) {
                for (int32 b = 0; b < 3; ++b) {
                    const int32 j = i ^ (1 << b);
                    if (j > i) Segment(r2d, vue, p, c[i], c[j], couleur, epaisseur);
                }
            }
        }

        // Le mètre virtuel : 1 m exactement, pose au sol à 1,5 m devant l'origine,
        // gradué tous les 10 cm (graduations plus hautes à 0,5 cm et 1 m).
        void DessinerMetre(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p) {
            const NkVec4f jaune = {1.00f, 0.90f, 0.20f, 1.f};
            const float32 y = 0.02f, z = -1.5f;
            Segment(r2d, vue, p, {-0.5f, y, z}, {0.5f, y, z}, jaune, 3.f);
            for (int32 i = 0; i <= 10; ++i) {
                const float32 x = -0.5f + 0.1f * (float32)i;
                const float32 h = (i % 5 == 0) ? 0.10f : 0.05f;
                Segment(r2d, vue, p, {x, y, z}, {x, y + h, z}, jaune, 2.f);
            }
        }

    } // namespace

    void DessinerOeil(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const Piece &piece,
                    const NkVector<Meuble> &meubles, const EtatInteraction &etat) {
        r2d->FillRect({p.x, p.y, p.l, p.h}, {0.06f, 0.07f, 0.10f, 1.f});

        // Quadrillage du sol : un trait par mètre
        const NkVec4f grille = {0.25f, 0.27f, 0.33f, 1.f};
        for (int32 i = -5; i <= 5; ++i) {
            const float32 k = (float32)i;
            if (k > piece.sol.min.x && k < piece.sol.max.x) {
                Segment(r2d, vue, p, {k, 0.f, piece.sol.min.z}, {k, 0.f, piece.sol.max.z}, grille, 1.f);
            }
            if (k > piece.sol.min.z && k < piece.sol.max.z) {
                Segment(r2d, vue, p, {piece.sol.min.x, 0.f, k}, {piece.sol.max.x, 0.f, k}, grille, 1.f);
            }
        }

        DessinerBoite(r2d, vue, p, piece.sol, {0.45f, 0.48f, 0.55f, 1.f});
        DessinerBoite(r2d, vue, p, piece.plafond, {0.35f, 0.37f, 0.43f, 1.f});
        for (usize i = 0; i < piece.murs.Size(); ++i) {
            DessinerBoite(r2d, vue, p, piece.murs[i], {0.55f, 0.70f, 0.85f, 1.f});
        }
        // L'embrasure de la porte d'entrée, en orange : c'est elle que les meubles traverseront.
        DessinerBoite(r2d, vue, p, piece.porteEntree, {0.95f, 0.60f, 0.20f, 1.f});
        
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
            DessinerMeuble(r2d, vue, p, meubles[i], couleur, epaisseur);
        }

        // Le réticule : une croix au point visé, et un trait qui part de la main (ou de sous le regard).
        if (etat.aPointVise) {
            const NkVec3f h = etat.pointVise;
            const NkVec4f blanc = {1.f, 1.f, 1.f, 1.f};
            Segment(r2d, vue, p, {h.x - 0.1f, h.y + 0.01f, h.z}, {h.x + 0.1f, h.y + 0.01f, h.z}, blanc, 2.f);
            Segment(r2d, vue, p, {h.x, h.y + 0.01f, h.z - 0.1f}, {h.x, h.y + 0.01f, h.z + 0.1f}, blanc, 2.f);
            const NkVec3f depart = etat.rayon.o + etat.rayon.d * 0.4f + NkVec3f(0.f, -0.25f, 0.f);
            Segment(r2d, vue, p, depart, h, {1.f, 1.f, 1.f, 0.6f}, 1.f);
        }

        DessinerMetre(r2d, vue, p);
        r2d->DrawRect({p.x, p.y, p.l, p.h}, {0.5f, 0.5f, 0.55f, 1.f}, 1.f);
    }

} // namespace vr15
