# **Temps d'image**

### Méthode de mesure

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