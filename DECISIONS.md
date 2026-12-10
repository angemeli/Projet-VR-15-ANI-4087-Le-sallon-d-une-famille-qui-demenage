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
