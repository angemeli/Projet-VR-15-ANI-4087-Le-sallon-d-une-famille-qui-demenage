#pragma once

#include "NKXR/NKXR.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "piece/Piece.h"
#include "piece/Meuble.h"
#include "interaction/Interaction.h"

using namespace nkentseu;

namespace vr15 {

    // La moitié de fenêtre réservée a un oeil, en pixels.
    struct Panneau {
        float32 x, y, l, h;
    };

    // Fonction qui dessine, dans le panneau, ce que voit un seul oeil : la salle en fil de fer,
    // le quadrillage du sol (un trait par mètre), le mètre virtuel, les meubles (survolé, tenu, bloqué)
    // et le réticule du point visé.
    void DessinerOeil(renderer::NkRender2D *r2d, const xr::NkXrView &vue, const Panneau &p, const Piece &piece,
                      const NkVector<Meuble> &meubles, const EtatInteraction &etat);

} // namespace vr15
