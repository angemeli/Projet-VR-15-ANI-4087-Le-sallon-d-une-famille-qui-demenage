# **La pièce : le salon du nouveau logement**

## **La personne servie**

Il s'agit d'une personne réelle, hors de la classe. Nous n'avons pas trouvé de personne réellement en conditions de déménagement : nous supposons que la personne s'apprête à aménager de zéro dans sa maison actuelle. Cette personne souhaitant rester anonyme, son nom n'est pas écrit ici. La pièce virtuelle lui sert à voir, avant le camion, où peuvent aller ses meubles et s'ils passent la porte d'entrée.

## **Le plan coté**

Toutes les mesures ont été relevées par l'équipe au mètre ruban, en centimètres.

Repère : celui qui mesure se place dans le sens où il a en face la porte et le mur du fond (mur parallèle à la porte). Le mur gauche est à sa gauche, et le mur droit à sa droite. Les positions sont mesurées jusqu'au bord de l'ouverture le plus proche. 

Pour la pièce, L est la distance entre le mur de la porte et le mur du fond, et l la largeur du mur de la porte. Pour les meubles, L est la profondeur et l la largeur de face.

### **La salle, la porte et les fenêtres**

| Cote | Mesure (cm) |
|------|-------------|
| longueur du sol (L, du mur de la porte au mur du fond) | 725 |
| largeur du sol (l, largeur du mur de la porte) | 650 |
| hauteur du plafond (h) | 290 |
| porte d'entrée : épaisseur du mur (L) | 18 |
| porte d'entrée : largeur (l) | 115 |
| porte d'entrée : hauteur depuis le sol (h) | 200 |
| porte d'entrée : position depuis le mur gauche | 210 |
| fenêtre 1 (mur de la porte, à droite de la porte) : largeur (l) | 180 |
| fenêtre 1 : hauteur (h) | 100 |
| fenêtre 1 : position depuis le mur droit, vers le mur gauche | 45 |
| fenêtre 1 : hauteur du bas depuis le sol | 100 |
| fenêtre 2 (mur gauche) : largeur (l) | 180 |
| fenêtre 2 : hauteur (h) | 100 |
| fenêtre 2 : position depuis le mur du fond, vers le mur de la porte | 130 |
| fenêtre 2 : hauteur du bas depuis le sol | 100 |
| porte du couloir (mur droit) : largeur (l) | 120 |
| porte du couloir : hauteur (h) | 200 |
| porte du couloir : position depuis le mur du fond, vers le mur de la porte | 135 |

### **Les meubles**

La porte d'entrée est la seule par laquelle passent les meubles de test.

| Meuble | L, profondeur (cm) | l, largeur (cm) | h (cm) |
|--------|--------------------|-----------------|--------|
| petite table de salon | 60 | 105 | 45 |
| canapé 1 | 70 | 175 | 95 |
| canapé 2 | 70 | 130 | 95 |
| canapé 3 | 70 | 85 | 95 |
| canapé 4 | 70 | 85 | 95 |
| grande table (espace salle à manger) | 230 | 100 | 80 |
| armoire à vaisselle | 35 | 170 | 205 |

## **Les photos**

L'équipe a photographié les surfaces de la pièce qui serviront de textures dans la scène virtuelle.

| Photo | Ce qu'elle montre |
|-------|-------------------|
| <img src="textures/mur.jpg" alt="mur" width="100"> | mur |
| <img src="textures/sol.jpg" alt="sol" width="100"> | sol |
| <img src="textures/plafond.jpg" alt="plafond" width="100"> | plafond |
| <img src="textures/armoire.jpg" alt="armoire" width="100"> | armoire à vaisselle |
| <img src="textures/canape.jpg" alt="canape" width="100"> | canapés |
| <img src="textures/grande_table.jpg" alt="grande table" width="100"> | grande table |
| <img src="textures/petite_table.jpg" alt="petite table" width="100"> | petite table |

Les photos en taille réelle ne figurent pas dans l'historique.

## **Vérification de la scène**

La scène reproduit les cotes de la salle à 2 cm près. Un mètre virtuel est ajouté à la scène pour le montrer. L'extrait de la sortie d'exécution suivante le prouve (commande d'exécution : `VR-15.exe --verifier 1`) :
```
[2026-12-17 22:55:10.108] [INF] [default] [Piece.cpp:180 in VerifierPiece] -> [verif] resultat : TOUT EST A 2 CM PRES (0 echec(s))
```
Le mètre jaune de 1 m est posé à 1.5 m devant l'origine.
