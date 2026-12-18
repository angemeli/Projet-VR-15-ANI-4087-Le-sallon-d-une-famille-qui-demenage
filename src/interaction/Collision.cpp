#include "interaction/Collision.h"

#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;

namespace vr15 {
    namespace {

        constexpr float32 kPas = 0.05f;   // pas de déplacement : 5 cm, pour qu'un meuble ne saute pas à travers un mur fin
        constexpr float32 kTol = 1e-4f;   // 0,1 mm : se toucher n'est pas se chevaucher

        // Un rectangle orienté dans le plan XZ : l'axe u = (c, -s) suit la largeur, l'axe v = (s, c) suit la profondeur.
        struct Rect {
            float32 cx, cz, hx, hz, c, s;
        };

        Rect DuMeuble(const Meuble &m) {
            return {m.centre.x, m.centre.z, m.largeur * 0.5f, m.profondeur * 0.5f, math::NkCos(m.yaw), math::NkSin(m.yaw)};
        }

        // Un mur est une boite alignée sur les axes : un rectangle sans rotation.
        Rect DuMur(const Boite &b) {
            return {(b.min.x + b.max.x) * 0.5f, (b.min.z + b.max.z) * 0.5f, (b.max.x - b.min.x) * 0.5f,
                    (b.max.z - b.min.z) * 0.5f, 1.f, 0.f};
        }

        // Théorème de l'axe séparateur : les deux rectangles sont disjoints si l'un des 4 axes (2 par rectangle) les sépare.
        bool Separes(const Rect &a, const Rect &b) {
            const float32 ua[2][2] = {{a.c, -a.s}, {a.s, a.c}};
            const float32 ub[2][2] = {{b.c, -b.s}, {b.s, b.c}};
            const float32 dx = b.cx - a.cx, dz = b.cz - a.cz;
            for (int32 k = 0; k < 4; ++k) {
                const float32 *ax = (k < 2) ? ua[k] : ub[k - 2];
                const float32 dist = math::NkFabs(dx * ax[0] + dz * ax[1]);
                const float32 ra = a.hx * math::NkFabs(ua[0][0] * ax[0] + ua[0][1] * ax[1]) +
                                   a.hz * math::NkFabs(ua[1][0] * ax[0] + ua[1][1] * ax[1]);
                const float32 rb = b.hx * math::NkFabs(ub[0][0] * ax[0] + ub[0][1] * ax[1]) +
                                   b.hz * math::NkFabs(ub[1][0] * ax[0] + ub[1][1] * ax[1]);
                if (dist >= ra + rb - kTol) return true;
            }
            return false;
        }

    } // namespace

    bool PeutPlacer(const Piece &piece, const NkVector<Meuble> &meubles, usize ignore, const Meuble &cand) {
        if (cand.hauteur > piece.plafond.min.y) return false;   // un meuble plus haut que le plafond n'a pas sa place
        const Rect r = DuMeuble(cand);
        for (usize i = 0; i < piece.murs.Size(); ++i) {
            const Boite &mur = piece.murs[i];
            // Un mur ne gêne que s'il occupe une partie de la hauteur du meuble (les murets sous les fenêtres comptent).
            if (mur.max.y <= 0.001f || mur.min.y >= cand.hauteur - 0.001f) continue;
            if (!Separes(r, DuMur(mur))) return false;
        }
        for (usize i = 0; i < meubles.Size(); ++i) {
            if (i == ignore) continue;
            if (!Separes(r, DuMeuble(meubles[i]))) return false;
        }
        return true;
    }

    bool VerifierMeubles(const Piece &piece, const NkVector<Meuble> &meubles) {
        bool ok = true;
        if (meubles.Size() < 5) {
            logger.Errorf("[VR-15] il faut au moins 5 meubles (%d charges)\n", (int)meubles.Size());
            ok = false;
        }
        for (usize i = 0; i < meubles.Size(); ++i) {
            if (!PeutPlacer(piece, meubles, i, meubles[i])) {
                logger.Errorf("[VR-15] '%s' est mal place au depart (mur ou autre meuble)\n", meubles[i].nom);
                ok = false;
            }
        }
        if (ok) logger.Infof("[VR-15] meubles : %d pieces, aucune collision au depart\n", (int)meubles.Size());
        return ok;
    }

    bool Deplacer(const Piece &piece, NkVector<Meuble> &meubles, usize i, float32 cx, float32 cz) {
        Meuble m = meubles[i];
        const float32 dx0 = cx - m.centre.x, dz0 = cz - m.centre.z;
        const float32 dist = math::NkSqrt(dx0 * dx0 + dz0 * dz0);
        if (dist < 1e-5f) return true;
        const int32 n = (int32)(dist / kPas) + 1;
        const float32 sx = dx0 / (float32)n, sz = dz0 / (float32)n;
        for (int32 k = 0; k < n; ++k) {
            Meuble c = m;
            c.centre.x += sx;
            c.centre.z += sz;
            if (PeutPlacer(piece, meubles, i, c)) { m = c; continue; }   // le pas complet passe
            c = m; c.centre.x += sx;
            if (PeutPlacer(piece, meubles, i, c)) { m = c; continue; }   // sinon on glisse en X
            c = m; c.centre.z += sz;
            if (PeutPlacer(piece, meubles, i, c)) { m = c; continue; }   // ou en Z
            break;                                                        // coincé : on s'arrête là
        }
        meubles[i] = m;
        const float32 ex = cx - m.centre.x, ez = cz - m.centre.z;
        return ex * ex + ez * ez < 1e-6f;
    }

    bool Tourner(const Piece &piece, NkVector<Meuble> &meubles, usize i, float32 dyaw) {
        Meuble c = meubles[i];
        c.yaw += dyaw;
        if (!PeutPlacer(piece, meubles, i, c)) return false;
        meubles[i] = c;
        return true;
    }

} // namespace vr15
