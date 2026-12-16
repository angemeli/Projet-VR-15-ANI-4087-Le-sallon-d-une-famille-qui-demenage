#pragma once

#include "NKMath/NKMath.h"
#include "NKContainers/Sequential/NkVector.h"

namespace vr15 {

    using nkentseu::float32;
    using nkentseu::math::NkVec3f;

    // Boite alignée sur les axes, en mètres, dans le repère monde.
    struct Boite {
        NkVec3f min;
        NkVec3f max;
    };

    // La salle : des boites pleines (murs percés), le sol, le plafond, et le volume
    // de l'ouverture de la porte d'entrée (pour le test de passage des meubles).
    struct Piece {
        nkentseu::NkVector<Boite> murs;
        Boite sol;
        Boite plafond;
        Boite porteEntree;
    };

    Piece ConstruirePiece();
    void AfficherPiece(const Piece &piece);
    bool VerifierPiece(const Piece &p);

} // namespace vr15