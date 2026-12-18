#pragma once

#include "piece/Piece.h"

namespace vr15 {

    using nkentseu::int32;
    using nkentseu::usize;

    // Un meuble est une boite posée au sol. Les cotes suivent PIECE.md : profondeur (L), largeur de face (l)
    // et hauteur (h), en mètres. L'axe local x suit la largeur, l'axe local z suit la profondeur.
    struct Meuble {
        char nom[32];
        float32 profondeur, largeur, hauteur;
        NkVec3f centre;  // centre.y = hauteur / 2 : le meuble repose sur le sol
        float32 yaw;  // rotation autour de +Y, en radians
    };

    // La convention de rotation est unique dans le projet : le rendu, la collision et la visée passent par ces deux fonctions.
    NkVec3f DuLocalAuMonde(float32 yaw, const NkVec3f &local);
    NkVec3f DuMondeAuLocal(float32 yaw, const NkVec3f &monde);

    // Lit le fichier des meubles (une ligne par meuble, cotes en cm) avec NkFile. Le chemin est relatif :
    // NkPath::LocateResource le cherche près du dossier courant et de l'exécutable. false si introuvable.
    bool ChargerMeubles(const char *relatif, nkentseu::NkVector<Meuble> &sortie);

} // namespace vr15
