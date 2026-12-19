#pragma once

#include "NKAudio/NkAudio.h"
#include "NKXR/NKXR.h"
#include "piece/Piece.h"
#include "piece/Meuble.h"
#include "interaction/Interaction.h"

// Le son placé dans la pièce (moteur NKAudio du kit R3D).
// Les oreilles sont la tête de l'utilisateur ; chaque son est une source ponctuelle dans la salle.
// Ce module ne fait que lire l'état de l'interaction : il détecte les événements en comparant deux images.

namespace vr15 {

    namespace aud = nkentseu::audio;

    using nkentseu::int32;
    using nkentseu::uint32;
    using nkentseu::usize;

    // Tout l'état du son : les échantillons chargés une fois, la voix d'ambiance, la mémoire de l'image précédente.
    struct EtatSon {
        bool actif = false;   // le moteur audio tourne
        bool hrtf = false;    // spatialisation binaurale disponible
        NkVec3f porte = NkVec3f(0.f, 1.f, 0.f);   // position de l'ambiance : centre de l'embrasure d'entrée

        aud::AudioSample ambiance, prise, pose, choc;
        aud::AudioHandle voixAmbiance;

        int32 saisiPrec = -1;    // meuble tenu à l'image précédente
        bool bloquePrec = false;   // blocage à l'image précédente
        float32 attenteChoc = 0.f;    // délai avant de pouvoir rejouer un choc (s)
        uint32 nbPrises = 0, nbPoses = 0, nbChocs = 0;   // compteurs pour le journal
    };

    // Démarre le moteur, charge les fichiers de data/sons/ et lance l'ambiance en boucle à la porte.
    // pourMesure = true : sortie nulle (aucune carte son), utilisée par --mesure-son.
    // Un fichier absent n'empêche rien : ce son-là reste muet. Faux seulement si le moteur ne démarre pas.
    bool InitialiserSon(EtatSon &s, const Piece &piece, bool pourMesure);

    // À appeler une fois par image, après MettreAJourInteraction (les vues sont alors dans la salle).
    void MettreAJourSon(EtatSon &s, const xrn::NkXrView vues[xrn::NK_XR_EYE_COUNT],
                        const nkentseu::NkVector<Meuble> &meubles, const EtatInteraction &e, float32 dt);

    void ArreterSon(EtatSon &s);

    // Mesure hors ligne (sans fenêtre) : niveau de chaque oreille pour plusieurs distances et orientations.
    bool MesurerSon(const Piece &piece);

} // namespace vr15
