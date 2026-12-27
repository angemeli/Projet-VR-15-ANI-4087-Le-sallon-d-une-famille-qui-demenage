# **Mesure : Temps d'image (Jalon 1)**

## Méthode de mesure

- Programme : `VR-15.exe`, lancé avec `--images 1800` (le programme s'arrête seul après 1800 images).
- Les 60 premières images sont ignorées (échauffement). Les statistiques portent donc sur 1740 images.
- Deux grandeurs sont mesurées avec `NkXrSession::Now()` (nanosecondes, converties en ms) :
  - **Période d'image** : durée entre la fin d'une image et la fin de la suivante. Elle inclut l'attente du vsync et le verrou de cadence.
  - **Temps de travail (CPU)** : durée entre la sortie de `WaitFrame` et juste avant `Present` (localisation des yeux et dessin des deux yeux). Elle exclut l'attente du vsync.
- Chaque grandeur est donnée en moyenne, minimum et maximum.
- Le journal de `main.cpp` affiche la configuration de chaque mesure :
```
[VR-15] API graphique : %s ; systeme XR : %s ; IPD demande : %.1f mm ; demi-cadence : %d ; echelle de rendu : %.2f
[VR-15] vsync : %d ; fenetre : %u x %u ; echauffement : %llu images ; images demandees : %llu
```

## **Machine 23P030 (Mesure en Debug)**

### Caractéristiques

- Processeur : Intel(R) Core(TM) i7-8850H CPU @ 2.60GHz (2.59 GHz)
- Carte graphique : NVIDIA Quadro P600 (4 Go)
- Mémoire RAM : 16 Go
- Système : Windows 11

### Mesure A : réglages par défaut

Commande : `VR-15.exe --images 1800`

| API graphique | Système XR | IPD demandé | Demi-cadence | Échelle de rendu | Vsync |
| --- | --- | --- | --- | --- | --- |
| Vulkan | NKXR Simulator | 63.0 mm | 1 | 0.85 | 1 |

Résultats (sur 1740 images)
| Grandeur | Moyenne (ms) | Min (ms) | Max (ms) |
| --- | --- | --- | --- |
| Période d'image | 16.661 | 15.152 | 17.989 |
| Temps de travail (CPU) | 0.565 | 0.144 | 1.576 |

### Mesure B : sans vsync ni demi-cadence

Commande : `VR-15.exe --images 1800 --vsync 0 --demi-cadence 0`

| API graphique | Système XR | IPD demandé | Demi-cadence | Échelle de rendu | Vsync |
| --- | --- | --- | --- | --- | --- |
| Vulkan | NKXR Simulator | 63.0 mm | 0 | 0.85 | 0 |

Résultats (sur 1740 images)
| Grandeur | Moyenne (ms) | Min (ms) | Max (ms) |
| --- | --- | --- | --- |
| Période d'image | 16.662 | 14.125 | 19.087 |
| Temps de travail (CPU) | 0.512 | 0.213 | 1.308 |

Ces mesures ont été effectuées le 16 Décembre 2026


# **Mesure : Lisibilité du panneau d'information (Jalon 3)**

## **Méthode de mesure**
A chaque placement du panneau (au démarrage et à chaque appui sur Tab), le programme écrit
dans le journal la distance au panneau et l'angle sous-tendu par les lettres. L'angle est calculé par
atan(hauteur de lettre / distance), approché par hauteur/distance en radians. Plusieurs appuis sur Tab ont
donné la même ligne.

La mesure a été effectuée sur la machine de 23P030, le 19 Décembre 2026, via le simulateur NKXR.

## **Résultats de la mesure**

- **Commande de lancement** : Commande standard Jenga (`jenga run`). On peut aussi lancer directement l'exécutable avec `VR-15.exe`
- **Journal** : `[VR-15] panneau place : distance 1.81 m ; lettres du corps 1.74 deg, du titre 2.06 deg, du pied 1.33 deg`

| Élément | Hauteur de lettre | Distance | Angle sous-tendu |
|---|---|---|---|
| Titre | 6,5 cm | 1,81 m | 2,06° |
| Corps | 5,5 cm | 1,81 m | 1,74° |
| Pied de page | 4,2 cm | 1,81 m | 1,33° |

# **Mesure : Coût de la stéréo et optimisation de la projection (Jalon 4)**

Machine de mesure : machine de 23P030, mesure effectuée le Dimanche 27 Décembre 2026.

## **Méthode de mesure**
Release, Vulkan, simulateur NKXR, vsync 0, demi-cadence 0, son coupé, fenêtre 958 x 472, échelle de rendu 0.85, IPD 63 mm, tête figée (NK_XR_SIM_POSE="0,0,0,1.7,3.0"). 

La mesure porte sur 1800 images par lancement, avec 60 images d'échauffement, 1740 mesurées, 3 lancements par mode. On calcule ensuite la moyenne des 3 moyennes. Temps CPU

Le temps GPU n'est pas mesuré. La commande de lancement du programme pour cette mesure est la suivante :

```
VR-15.exe --images 1800 --vsync 0 --demi-cadence 0 --sans-son 1 [--mono 1]
```

L'argument --mono 1 varie selon la mesure : s'il est ajouté, on mesure en mono. Sinon on mesure en stéréo. Aucun BeginFrame refusé.

## **Résultats de mesure Lancements (valeurs en ms : essais 1 / 2 / 3)**

| Mesure | Avant | Après |
|---|---|---|
| Scène, stéréo | 0,580 / 0,595 / 0,588 | 0,296 / 0,304 / 0,304 |
| Scène, mono | 0,303 / 0,298 / 0,303 | 0,174 / 0,159 / 0,152 |
| Panneau, stéréo | 0,066 / 0,069 / 0,066 | 0,073 / 0,076 / 0,073 |
| Panneau, mono | 0,038 / 0,039 / 0,038 | 0,045 / 0,043 / 0,042 |
| Travail, stéréo | 0,776 / 0,792 / 0,785 | 0,557 / 0,549 / 0,534 |
| Travail, mono | 0,465 / 0,468 / 0,471 | 0,434 / 0,361 / 0,358 |

- Moyennes :

| Mesure (ms) | Avant | Après | Écart |
|---|---|---|---|
| Scène, stéréo | 0,588 | 0,301 | -0,286 (-49 %) |
| Scène, stéréo, p95 | 0,926 | 0,495 | -0,431 (-47 %) |
| Scène, mono | 0,301 | 0,162 | -0,140 (-46 %) |
| Travail, stéréo | 0,784 | 0,547 | -0,238 (-30 %) |
| Travail, mono | 0,468 | 0,384 | -0,084 (-18 %) |
| Coût de la stéréo, scène (stéréo - mono) | +0,286 | +0,140 | -0,146 |
| Coût de la stéréo, travail | +0,316 | +0,162 | -0,154 |

## **Lecture et limites**
- Le second oeil double presque le dessin de la scène (x1,95 avant, x1,86 après).
- La période d'image ne change pas (16,662 ms, même avec vsync 0) : le gain est du temps CPU libéré, pas des images par seconde.
- Le panneau n'a pas été modifié ; son écart (+0,007 ms en stéréo) reste inexpliqué.
- Le 1er lancement mono « après » (travail 0,434 ms) s'écarte des deux autres.