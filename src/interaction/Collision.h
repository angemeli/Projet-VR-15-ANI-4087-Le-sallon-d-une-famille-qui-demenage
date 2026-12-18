#pragma once

#include "piece/Piece.h"
#include "piece/Meuble.h"

namespace vr15 {

    // Vrai si le candidat ne touche ni un mur ni un autre meuble (meubles[ignore] est ignoré : c'est le meuble lui-même).
    // Se toucher sans se chevaucher est permis.
    bool PeutPlacer(const Piece &piece, const nkentseu::NkVector<Meuble> &meubles, usize ignore, const Meuble &candidat);

    // Vérifie l'état de départ : au moins 5 meubles et aucune collision. Le journal dit lequel est mal placé.
    bool VerifierMeubles(const Piece &piece, const nkentseu::NkVector<Meuble> &meubles);

    // Déplace le meuble i vers (cx, cz) par pas de 5 cm, avec glissement le long d'un obstacle.
    // Vrai si la cible est atteinte à 1 mm près ; sinon le meuble reste à la dernière position libre.
    bool Deplacer(const Piece &piece, nkentseu::NkVector<Meuble> &meubles, usize i, float32 cx, float32 cz);

    // Tourne le meuble i de dyaw radians, seulement si la nouvelle orientation ne heurte rien.
    bool Tourner(const Piece &piece, nkentseu::NkVector<Meuble> &meubles, usize i, float32 dyaw);

} // namespace vr15
