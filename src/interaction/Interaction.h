#pragma once

#include "NKXR/NKXR.h"
#include "piece/Meuble.h"

namespace vr15 {

    namespace xrn = nkentseu::xr;

    // Un rayon de visée : l'origine et une direction unitaire.
    struct Rayon {
        NkVec3f o;
        NkVec3f d;
    };

    // Le décalage de l'utilisateur dans la salle : c'est LUI que la locomotion modifie, pas le simulateur.
    struct Rig {
        NkVec3f pos = NkVec3f(0.f, 0.f, 0.f);
        float32 yaw = 0.f;
    };

    // Tout l'état de l'interaction. Le rendu (Stereo) lit survole, saisi, bloque, rayon, pointVise et aPointVise.
    struct EtatInteraction {
        xrn::NkXrActionSet jeu;
        xrn::NkXrActionHandle select = 0, grab = 0, marcher = 0, tourner = 0, vise = 0, vibre = 0;
        xrn::NkXrActionHandle menu = 0, selectG = 0, grabG = 0; // actions créées seulement avec --sonde : elles révèlent ce que le simulateur lie aux autres usages
        
        Rig rig;
        int32 survole = -1, saisi = -1;     // indices dans la liste des meubles, -1 = aucun
        float32 decX = 0.f, decZ = 0.f;     // décalage entre le point visé et le centre du meuble, mesuré à la prise
        bool prisePrec = false;             // état de la prise à l'image précédente (détection du front)
        bool bloque = false;                // le meuble tenu est coincé contre un obstacle
        bool rearme = true;                 // le stick droit est revenu au centre : un nouveau cran est permis
        bool sonde = false, sondePoseFaite = false;
        bool mainValide = false;            // vrai : le rayon vient de la main ; faux : du regard
        Rayon rayon = {NkVec3f(0.f, 0.f, 0.f), NkVec3f(0.f, 0.f, -1.f)};
        NkVec3f pointVise = NkVec3f(0.f, 0.f, 0.f);
        bool aPointVise = false;
        bool marcheRig = false; // vrai : la marche au stick est assurée par le rig ; faux : le simulateur marche déjà seul (ZQSD)
    };

    // Crée le jeu d'actions (sélection, prise, marche, rotation, visée, vibration) et l'attache à la session.
    // Avec sonde = true, chaque changement d'entrée est journalisé : c'est ainsi qu'on apprend le mapping du simulateur.
    bool InitialiserInteraction(xrn::NkXrSession *session, EtatInteraction &e, bool sonde);

    // À appeler une fois par image, après LocateViews. Entrée : les vues brutes ; sortie : les vues dans la salle
    // (le décalage de l'utilisateur leur est appliqué). Gère aussi la visée, la prise, la pose et le déplacement des meubles.
    void MettreAJourInteraction(EtatInteraction &e, xrn::NkXrSession *session, const xrn::NkXrSpace &scene,
                                xrn::NkXrTime tempsAffichage, float32 dt, xrn::NkXrView vues[xrn::NK_XR_EYE_COUNT],
                                const Piece &piece, nkentseu::NkVector<Meuble> &meubles);

} // namespace vr15
