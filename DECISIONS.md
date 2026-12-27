# **Décisions**

## **Décision 1 (S1) : répartition des modules**

- **Problème** : trois dossiers de code (`piece`, `interaction`, `interface`) pour deux membres, et chacun doit avoir une part visible dans ses commits.
- **Option A** : un membre sur `piece`, l'autre sur `interaction`, et `interface` partagé (un sous-bloc chacun).
- **Option B** : un membre sur `piece` et la sauvegarde, l'autre sur `interaction`, avec `interface` confié à un seul après S2.
- **Option C** : chaque module coupé en deux sous-parties, une par membre, avec un auteur principal par fichier.

- **Choix** : option C.
- **Raison** : chacun touche à chaque module, ce qui facilite les revues croisées. Les parts restent identifiables dans les commits grâce au découpage par fichiers.

## **Décision 2 (S1) : téléchargement des kits Nkentseu**

- **Problème** : certains kits manquaient chez nous (NKAudio, NKCamera, entre autres), et un kit accessoire manquant peut bloquer un build par une erreur de lien.
- **Option A** : ne télécharger que les kits utiles au projet.
- **Option B** : télécharger les 34 kits en version 1.0.0 d'un coup.
- **Choix** : option B, installée hors du dépôt, même version pour les deux membres.
- **Raison** : l'ensemble pèse environ 378 Mo, ce qui est peu. Cela évite de perdre du temps sur un kit manquant, et ils resservent pour d'autres projets Nkentseu.

## **Décision 3 (S1) : choix de la pièce**

- **Problème** : le sujet impose une pièce réelle, mesurée par l'équipe, qui serve une personne réelle.
- **Option A** : le salon du nouveau logement vide d'une personne en situation réelle d'eménagement.
- **Option B** : le salon d'une personne déjà domiciliée.
- **Choix** : option B.
- **Raison** : nous n'avons pas pu trouver de personne en situation réelle d'aménagement, nous nous contentons donc d'une supposition : on considère qu'une personne déjà installée ne l'est pas encore et qu'elle est sur le point de le faire.

De plus, la pièce est mesurable par l'équipe (18 cotes relevées), la porte d'entrée a des dimensions précises (115 × 200 cm, mur de 18 cm) pour le test de passage, et sept meubles sont mesurables. L'armoire (205 cm) est plus haute que la porte (200 cm), ce qui donne un vrai cas à tester à l'embrasure.

## **Décision 4 (S2) : adopter le kit R3D 1.1.0**

- **Problème** : Rihen a publié le kit R3D 1.1.0 qui corrige plusieurs défauts signalés dans les kits (fenêtre noire, tables d'éclairage) et regroupe NKXR, NKRenderer, NKRHI et NKAudio. Nous utilisions jusque-là le kit NKXR seul.
- **Option A** : garder le kit NKXR seul et les autres kits séparément.
- **Option B** : passer au kit R3D 1.1.0, un seul kit pour tout le projet.
- **Choix** : option B.
- **Raison** : un seul kit à installer et à garder à la même version chez nous deux, les défauts connus sont corrigés, et le kit fournit un exemple de projet VR officiel (`MonProjetVR`) pour nous guider.

## **Décision 5 (S2) : repère, unité et origine de la scène**

- **Problème** : les cotes sont relevées en centimètres, avec un repère de mesure (gauche, droite, fond), alors que NKXR travaille en mètres, avec +Y en haut et l'avant vers −Z.
- **Option A** : garder les centimètres et placer l'origine dans un coin de la pièce.
- **Option B** : convertir en mètres à un seul endroit du code, avec l'origine au centre du sol et l'avant (−Z) vers le mur de la porte.
- **Choix** : option B.
- **Raison** : c'est la convention du moteur, la tête du simulateur démarre en `(0, 1.70, 0)` donc au milieu de la pièce, et une seule conversion évite les erreurs d'unité.

## **Décision 6 (S2) : marche continue et rotations par crans**

- **Choix :** L'utilisateur marche de façon continue, à vitesse constante de 1,4 m/s, dans la direction du regard. Dans le simulateur, c'est la marche native (ZQSD) réglée à 1,4 m/s via `moveSpeed`. Avec un casque, le stick gauche la pilote par le rig de l'application (option `--marche 1`), et le stick droit tourne par crans de 30°.

- **Pourquoi pas la téléportation ?** La famille veut savoir si ses meubles passent et où ils iront. Cela demande de sentir les distances et de jauger un passage en marchant jusqu'à lui. Un saut instantané masque exactement cette information.

- **Pourquoi une vitesse de 1,4 m/s ?** C'est la vitesse d'un pas humain : le mouvement paraît naturel, et la pièce se traverse en un temps réaliste. La vitesse est constante, sans accélération, pour limiter l'inconfort visuel.

- **Pourquoi des crans de 30° pour tourner (casque) ?** Une rotation continue du point de vue est une source connue de malaise en réalité virtuelle. Des crans discrets l'évitent.

- **Mesure :** Traversée de la longueur du salon (7,25 m) en maintenant Z : environ 5,2 s, mesurée sur 3 essais, soit environ 1,4 m/s. Cela confirme que le simulateur applique bien `moveSpeed`.

## **Décision 7 (S3) : Affichage du panneau d'instructions**

- **Problème :** La personne servie doit lire, en VR, ce qu'elle peut faire (viser, saisir, tourner, poser). Un texte VR est lisible selon l'angle qu'il occupe dans le champ de vision, pas selon sa taille en pixels.

- **Option A :**Panneau collé à la tête : toujours visible, mais il bouge avec chaque mouvement de tête, fatigue avec un casque et gêne la visée.
- **Option B :** Panneau ancré dans la salle : posé devant la personne, il garde sa place, mais se tourne toujours vers elle ; la touche Tab (MENU) le replace devant elle.

- **Choix :** Option B

- **Raison :** Un panneau stable reste lisible quand la personne tourne la tête ou marche ; elle peut s'en approcher. Tab est la seule entrée du simulateur encore libre. Le texte est dimensionné en mètres : hauteur de lettre de 5,5 cm à 1,8 m, soit environ 1,75 deg (le minimum usuel est 1 deg). Le journal écrit la distance et l'angle réels à chaque pose du panneau.

## **Décision 8** : Où optimiser le dessin stéréo (S4)

**Problème** : en stéréo la scène est projetée deux fois par image (0,588 ms contre 0,301 ms en mono). L'ancien code recalculait les tangentes du champ de vision à chaque
point et transformait chaque coin de boîte trois fois.

**Option A** : dessiner moins (supprimer le quadrillage ou des arêtes, ou calculer les deux yeux en une seule passe approchée). Gain possible, mais l'image change.

**Option B** : garder la même image et supprimer les calculs répétés (données de l'oeil préparées une fois, chaque coin transformé une fois, boîtes hors champ écartées).

**Choix** : Option B. La comparaison avant/après reste honnête puisque le rendu demandé est le même. Le résultat : scène -49 % en stéréo (voir MESURES.md).