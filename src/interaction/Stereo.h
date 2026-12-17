#pragma once

#include "NKXR/NKXR.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "piece/Piece.h"

using namespace nkentseu;

namespace vr15 {

    // La moitié de fenêtre réservée a un oeil, en pixels.
    struct Panneau {
        float32 x, y, l, h;
    };

    // Fonction qui dessine, dans le panneau, ce que voit un seul oeil : la salle en fil de fer,
    // le quadrillage du sol (un trait par mètre) et le mètre virtuel.
    void DessinerOeil(renderer::NkRender2D *r2d, const xr::NkXrView &vue, const Panneau &p,
                      const Piece &piece);

} // namespace vr15
