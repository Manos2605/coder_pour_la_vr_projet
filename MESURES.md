# Mesures et performances

Toutes les mesures doivent être réellement effectuées. Ne pas remplacer les champs vides
par des estimations. Pour chaque essai, indiquer la date, la machine et la méthode.

## Jalon S1: Pièce vide en stéréo
### S1: Maxence 23P004
- Date : 2026-12-12
- Processeur : AMD Ryzen 7 5700U with Radeon Graphics
- Carte graphique : AMD Radeon(TM) Graphics (intégrée)
- Mémoire RAM : 16 Go
- Version des kits : Nkentseu du 2026-12-03 (`KIT.txt`), Jenga v2.10.3
- Configuration : Release
- Durée : 60 secondes (14 fenêtres de 300 images, 4 200 images, ~68,6 s)
- Temps d'image moyen (ms) : 16,33
- Temps d'image maximal / pire temps (ms) : 67,25 (première fenêtre, lancement) ; 30,05 au plus après démarrage
- Méthode / observations : `jenga run --config Release`, backend `OpenGL`, pièce vide (`NK_VR08_MEUBLES=0`), stéréo `639×712` par œil, IPD 0,063 m, V-Sync 60 Hz. La tête est figée par `NK_XR_SIM_POSE="0,0,0,1.7,2.6"` (position dans la salle : x=4,38 m, y=1,70 m, z=5,60 m, face au mur avant) : le simulateur n'a pas de rotation automatique de la tête. Relevé par `CompteurCadence300` (`NkChrono`) ; `GetPerfMetrics()` n'est pas disponible en mode simulateur. La cadence moyenne vaut 61,2 i/s, donc la moyenne est bornée par la V-Sync. Journal : `logs/app_2026-12-12_175300_6212.log`.

### S1: Maxence 23P004

La scène lit les cotes dans `donnees/piece.json` et les écrit au journal au
démarrage : `[VR08][Piece] Salle 8.76 x 6.92 x 3.50 m`. Les trois cotes
vérifiées : longueur 8,76 m, largeur 6,92 m, hauteur 3,50 m. Écart avec le
relevé : 0 (même fichier). La comparaison au mètre virtuel n'a pas pu être prise
en photo : le mètre a été retiré de la scène à la demande de Maxence le
2026-12-12.

### S1: Dimitry 23P002
- Date : 2026-12-05
- Processeur : Intel(R) Core(TM) i5-6600 CPU @ 3.30GHz
- Carte graphique : NVIDIA GeForce GTX 1060 6 Go
- Mémoire RAM : 16Go RAM
- Version des kits : v1.0.0
- Configuration : Release
- Durée : 60 secondes
- Temps d'image moyen (ms) : 16.46
- Temps d'image maximal / pire temps (ms) : 33.13
- Méthode / observations : Exécution en configuration Release (`jenga run --config Release`) avec le backend `OpenGL` (`NK_GFX_BACKEND=opengl`) dans la pièce vide en stéréo (`NK_XR_SPACE_STAGE`, résolution `639×712` par œil en fenêtre `1280×720`, IPD = 0.063 m), rotation continue de la tête à la souris pendant 60 secondes (3 600 images, 12 fenêtres de 300 images), relevé via `CompteurCadence300` (`NkChrono`) et `GetPerfMetrics()` (`N/A` en mode simulateur, cadence moyenne relevée : 60.8 i/s avec V-Sync 60 Hz).

## Jalon S2: Cinq meubles chargés et posés
### S2: Maxence 23P004
- Date : 2026-12-12
- Méthode : `donnees/dispositions/essai.json` (U de 5 tables + 12 chaises) chargé avec `NKSerialization`, maillages `.glb` importés une fois par type ; captures `docs/photos/j2_u_test_*.png`.
- Observation : 17 meubles visibles. Les couleurs viennent d'un `tint` par type ; les matériaux glTF importés ne sont pas encore reliés au rendu (voir DECISIONS.md).

### S2: Dimitry 23P002
- Aucune mesure.

## Jalon S3: Son placé et assise
### S3: Dimitry 23P002
- Aucune mesure valable. Le lancement du 2026-12-19 a donné 84,5 ms de temps
  d'image moyen avec le son et 81,2 ms sans le son (fenêtre de 300 images,
  Release, OpenGL), sur une machine dont le disque système est plein : le
  chiffre n'est pas comparable aux 16,33 ms de S2 et n'est pas retenu.
- Hauteur des yeux assis utilisée : 1,20 m, valeur provisoire (1,70 m moins
  0,50 m). La mesure réelle par Maxence remplacera cette valeur.

### S3: Maxence 23P004
- Date : 2026-12-19
- Poste : AMD Ryzen 7 5700U / Radeon intégrée (le même que S2), Release,
  backend `OpenGL` (`NK_GFX_BACKEND=opengl`), simulateur NKXR.
- Dispositions et visées, chaque calcul lancé une fois au
  chargement :

| Disposition | Chaises | Places qui voient | Calcul des visées (ms) |
|---|---|---|---|
| `essai.json` (U, 5 tables + 12 chaises) | 12 | 12 / 12 | 0,64 à 0,87 |
| `rangees.json` (5 rangées de 6) | 30 | 24 / 30 | 2,23 |
| `en_U.json` (U ouvert vers l'écran) | 30 | 28 / 30 | 2,52 |
| `ilots.json` (5 îlots de 6) | 30 | 23 / 30 | 2,97 |

- Méthode : valeurs lues dans le journal `[VR08][Piece] Visibilite` avec
  `NkChrono` autour du calcul, yeux à 1,20 m, boîte tête de 1,08 à 1,30 m,
  règle 3 points sur 5, rayons contre les meubles et les têtes. Mesure
  unique par disposition, non répétée.
- Hauteur des yeux d'une personne assise : **pas encore mesurée**. 1,20 m
  (yeux) et 1,30 m (haut de la tête) restent des valeurs provisoires dans
  `src/piece/Piece.h` et `src/interaction/Interaction.cpp`. À mesurer sur
  quelques personnes assises sur les chaises de la salle, puis remplacer.
- Lisibilité du panneau : capture `docs/photos/j3_panneau_L.png`
  prise à 5,7 m du panneau (`NK_XR_SIM_POSE="180,0,-1.38,1.7,-1.8"`,
  `NK_XR_SHOT=120`). Titre et chiffres lisibles ; lignes secondaires petites
  dans l'image 639 px par œil. Aucune mesure chiffrée de taille perçue.