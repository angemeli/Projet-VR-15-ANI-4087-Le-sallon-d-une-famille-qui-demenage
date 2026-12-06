# Projet VR-15, ANI-4087 : Le sallon d'une famille qui déménage

Le projet VR-15 de l'UE ANI 4087 s'inscrit dans le contexte d'une famille qui va emménager dans un logement et veut savoir, avant le camion, où iront ses meubles et s'ils passent la porte. Le projet rebâtit le salon du nouveau logement et charge les meubles de la famille aux dimensions mesurées chez elle.


Le tout tourne sur le moteur Nkentseu, construit avec Jenga, dans le simulateur (sans casque).

## Version des kits

Kits Nkentseu **1.0.0** (MSYS2 UCRT64, WIndows), téléchargés depuis https://rihen-universe.com/logiciels/nkentseu-kits.

Les kits ne sont pas dans ce dépôt : chacun est installé dans un dosier à part.

## Prérequis

- Windows, MSYS2 UCRT64
- Jenga installé et fonctionnel
- Les kits Nkentseu 1.0.0 (voir ci-dessus)

## Organisation du dépôt

- `src/piece/` : la pièce les meubles, le plan de vu de dessus
- `src/interaction/` : saisie, pose, déplacement, collison
- `src/interface/` : panneau dans l'espace, son placé
- `docs/PIECE.md` : plan côté, photos, personne servie
- `EQUIPE.md`, `DECISONS.md`, `MESURES.md`, `CREDITS.md`

## Equipe

Voir `EQUIPE.md`.
