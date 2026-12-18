# Projet VR-15, ANI-4087 : Le sallon d'une famille qui déménage

Le projet VR-15 de l'UE ANI 4087 s'inscrit dans le contexte d'une famille qui va emménager dans un logement et veut savoir, avant le camion, où iront ses meubles et s'ils passent la porte. Le projet rebâtit le salon du nouveau logement et charge les meubles de la famille aux dimensions mesurées chez elle. 

Le tout tourne sur le moteur Nkentseu, construit avec Jenga, dans le simulateur (sans casque).

## Version du kit

Kit Nkentseu de rendu 3D **1.1.0** téléchargé depuis https://github.com/Rihen-Universe/Nkentseu-Kits/releases/download/r3d-v1.1.0/R3D-1.1.0-windows-x86_64-clang18-libcxx-statique.zip.
Le kit n'est pas dans ce dépôt : il est installé dans un dossier à part.

## Prérequis

- Windows, MSYS2 UCRT64
- Jenga installé et fonctionnel
- Le kits Nkentseu R3D version 1.1.0

## Organisation du dépôt

- `src/piece/` : la pièce, les meubles, le plan vu de dessus
- `src/interaction/` : saisie, pose, déplacement, collision
- `src/interface/` : panneau dans l'espace, son placé
- `docs/PIECE.md` : plan coté, photos, personne servie
- `EQUIPE.md`, `DECISIONS.md`, `MESURES.md`, `CREDITS.md`, `journal/`

## Équipe

Voir `EQUIPE.md`.

## Déplacements et actions dans le simulateur

| Entrée | Action NKXR | Rôle dans VR-15 |
|---|---|---|
| Souris | tête et main | regarder, viser un meuble |
| Z / Q / S / D | marche du simulateur | avancer, reculer, se déplacer latéralement |
| Clic gauche (maintenu) | `SELECT` | saisir un meuble, le tenir ; relâcher le pose |
| Clic droit (maintenu) | `GRAB` | idem (l'un ou l'autre suffit) |
| Maj gauche | `GRAB_GAUCHE` | tourner le meuble tenu de +90° |
| Clic molette | `SELECT_GAUCHE` | tourner le meuble tenu de -90° |
| Tab | `MENU` | non utilisé pour l'instant (en S2) |

Un meuble ne traverse ni les murs, ni le plafond, ni un autre meuble : un déplacement ou une rotation qui provoquerait une collision est refusé (vibration de la manette et message dans le journal).
