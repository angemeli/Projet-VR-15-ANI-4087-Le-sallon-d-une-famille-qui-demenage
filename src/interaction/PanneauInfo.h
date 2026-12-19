#pragma once

#include "NKXR/NKXR.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"
#include "piece/Piece.h"
#include "piece/Meuble.h"
#include "interaction/Interaction.h"
#include "interaction/Stereo.h"   // pour le rectangle Panneau (la moitié de fenêtre d'un oeil)

using namespace nkentseu::renderer;

namespace vr15 {

    using nkentseu::uint32;

    // Une ligne du panneau : le texte, sa hauteur de lettre en MÈTRES (dans la salle, pas en pixels),
    // sa couleur (RGBA, 8 bits par canal) et sa place (suite des lignes, ou collée en bas).
    struct LignePanneau {
        char texte[96];
        float32 tailleM;
        uint32 couleur;
        float32 apres;   // espace laissé sous la ligne, en mètres
        bool bas;        // vrai : la ligne est collée au bas du panneau (le pied)
    };

    constexpr int32 kLignesMax = 8;

    // Tout l'état du panneau. Il est ancré dans la salle : sa position ne bouge que si la personne appuie sur Tab,
    // mais il se tourne toujours vers elle (rotation autour de Y seulement) pour rester lisible.
    struct EtatPanneau {
        NkTextRenderer *texte = nullptr;
        NkFontHandle police;
        void *ttf = nullptr;                      // données de la police décompressées (libérées à l'arrêt)
        NkVec3f centre = NkVec3f(0.f, 1.5f, -2.f);
        NkVec3f droite = NkVec3f(1.f, 0.f, 0.f);  // la droite du panneau, vue par la personne
        bool place = false;
        LignePanneau lignes[kLignesMax];
        int32 nb = 0;
    };

    // Charge la police (Inter, embarquée dans le kit) auprès du moteur de texte. false si texte == nullptr.
    bool InitialiserPanneau(EtatPanneau &e, NkTextRenderer *texte);
    void ArreterPanneau(EtatPanneau &e);

    // À appeler une fois par image, APRÈS MettreAJourInteraction (les vues sont alors dans la salle).
    // Lit Tab (MENU) pour replacer le panneau, tourne le panneau vers la personne, choisit le texte selon l'état.
    void MettreAJourPanneau(EtatPanneau &e, xrn::NkXrSession *session, const EtatInteraction &inter,
                            const xrn::NkXrView vues[xrn::NK_XR_EYE_COUNT], const Piece &piece,
                            const nkentseu::NkVector<Meuble> &meubles);

    // Dessine le panneau pour un oeil, par-dessus la scène déjà dessinée.
    void DessinerPanneauInfo(NkRender2D *r2d, const xrn::NkXrView &vue, const Panneau &p, const EtatPanneau &e);

} // namespace vr15