# Description de la salle de réunion

## 1. Présentation

La salle étudiée est la salle E103 du BP2, une salle de classe utilisée
occasionnellement pour les réunions de clubs (club AHN, SATC, COPA...).
Mesures faites le 2 décembre 2026 à deux, au mètre ruban, chaque longueur deux fois.
Aucune personne sur les photos.

Repère commun, identique dans toute l'application :

- origine au sol au coin `(0, 0, 0)`, entre le mur avant et le mur court gauche ;
- `+X` vers la droite, d'un mur court à l'autre ;
- `+Y` vers le haut ;
- `+Z` vers le fond de la salle ;
- l'écran est sur le mur court `X = 0` : une personne qui regarde l'écran regarde vers `-X` ;
- unité : le mètre.

## 2. Plan coté

![Plan coté de la salle](photos/plan_piece.svg)

Les cotes du plan sont celles de `donnees/piece.json` ; la scène les lit dans ce fichier.
Le schéma remplace la photo du plan manuscrit, qui n'a pas été prise.

## 3. Cotes de la salle

Cotes réelles et cotes utilisées dans la scène (source : `donnees/piece.json`) :

| Élément | Cote réelle | Cote dans la scène | Écart | Note |
|---|---|---|---|---|
| Longueur (X) | 8,76 m | 8,76 m | 0 | mesurée |
| Largeur (Z) | 6,92 m | 6,92 m | 0 | mesurée |
| Hauteur sous plafond | 3,50 m | 3,50 m | 0 | mesurée |
| Diagonale 1 | non relevée | : | : | à relever |
| Diagonale 2 | non relevée | : | : | à relever |
| Porte : largeur | 0,939 m | 0,939 m | 0 | mesurée |
| Porte : hauteur | 2,15 m | 2,15 m | 0 | mesurée |
| Fenêtre : longueur | 7,11 m | 7,11 m | 0 | mesurée |
| Fenêtre : hauteur | 2,90 m | 2,90 m | 0 | mesurée |
| Écran (tableau) : largeur | 2,15 m | 2,15 m | 0 | mesurée |
| Écran : hauteur | 0,90 m | 0,90 m | 0 | mesurée |
| Chaise | 0,57 × 0,56 × 0,78 m | idem | 0 | mesurée |
| Table | 1,42 × 0,58 × 0,78 m | idem | 0 | mesurée |

L'écart est nul par construction : la scène lit les mêmes valeurs que le tableau.
Le mètre virtuel a été retiré de la scène à la demande de Maxence ; les captures
montrent donc la salle sans règle graduée. Les diagonales n'ont pas été mesurées :
l'équerrage de la salle reste à vérifier.

## 4. Position des ouvertures et de l'écran

Ces positions n'ont pas été relevées au mètre. Elles sont déduites des photos
(quatre murs de face) et notées ici comme choix de reconstruction, à confirmer :

| Élément | Mur | Position | Source |
|---|---|---|---|
| Porte (centre) | `Z = 6,92 m` (mur du fond, 8,76 m) | `X = 1,10 m` | photo (`PXL_20261202_173147196.jpg`) |
| Fenêtre (centre) | `Z = 0` (mur avant, 8,76 m) | `X = 4,38 m` | photo (`PXL_20261202_173132071.jpg`) |
| Écran (centre) | `X = 0` (mur court gauche, 6,92 m) | `Z = 3,46 m` | photo (`PXL_20261202_173147196.jpg`) |
| Écran : bas | `X = 0` | `Y = 0,90 m` | photo |

La porte et la fenêtre sont sur les deux murs longs, donc face à face. La fenêtre
mesure 7,11 m : elle ne peut pas tenir sur un mur court de 6,92 m, d'où ce choix.
L'écran est sur le mur court gauche, le plus proche de la porte, et il regarde
vers `+X`.

L'épaisseur des murs vaut 0,10 m ; elle est posée vers l'extérieur, pour que les
cotes intérieures ne perdent rien. Ce n'est pas une cote mesurée.

## 5. Disposition

La disposition de référence est en U, avec les chaises tournées vers l'espace
central et le tableau.

Pour le jalon 2, `donnees/dispositions/essai.json` contient la disposition d'essai
utilisée: un U de cinq tables et douze chaises, ouvert vers
l'écran. Deux tables par côté, collées bout à bout, et une table de fond. Les deux
rangées latérales entrent de 15 cm sur les extrémités de la table de fond et
leurs bords avant sont à la même cote qu'elle : le U est continu, sans jeu ni jour
aux jonctions. Les chaises sont à l'extérieur, aucune à l'intérieur.
Les tables occupent `X = 1,10 à 3,94 m` et `Z = 2,16 à 4,44 m` ; avec les chaises,
le U occupe `X = 1,10 à 4,52 m` et `Z = 1,58 à 5,02 m`.

Pour le jalon 3, trois dispositions de 30 chaises sont ajoutées :
`rangees.json` (5 rangées de 6 chaises face à l'écran), `en_U.json` (U ouvert
vers l'écran : 11 + 11 chaises sur les côtés, 8 au fond) et `ilots.json`
(5 îlots de 6 chaises). Chaque chaise non-voyante est teintée en rouge vif ;
le panneau du mur du fond donne le nombre de places qui voient l'écran.

## 5 bis. Panneau dans la salle

Plaque de 2,60 × 1,20 m sur le mur du fond (`Z = 6,92 m`), à droite de la porte,
centre `(3,00 ; 1,55 ; 6,90)` m, tournée vers la salle. Elle porte le titre, le
nom de la disposition, le nombre de places, les places qui voient l'écran et la
consigne « Visez une chaise et serrez pour la deplacer ».

## 6. Personne servie

Personne servie : **à désigner** : un membre du bureau d'une association, qui
acceptera l'essai. Son nom et la phrase d'usage seront ajoutés ici
avant l'essai.

Usage prévu en une phrase : essayer à l'échelle 1 des dispositions de chaises et
vérifier combien de places voient l'écran.

## 7. Documentation photographique

Photos réduites (moins de 300 Ko chacune), les originaux iront dans la release :

- `photos/PXL_20261202_173132071.jpg` : mur et fenêtres ;
- `photos/PXL_20261202_173147196.jpg` : porte et tableau ;
- `photos/PXL_20261202_173217413.jpg` : fenêtres et disposition en U ;
- `photos/PXL_20261202_173227137.jpg` : porte, fenêtres et chaises.

Captures de la scène (œil gauche et œil droit), prises au centre de la salle :

- `photos/j2_vue_ecran_L.png` / `_R.png` : vue vers l'écran, sur le mur court gauche ;
- `photos/j2_fenetre_L.png` / `_R.png` : mur avant et fenêtre, face à la porte ;
- `photos/j2_porte_L.png` / `_R.png` : porte sur le mur du fond ;
- `photos/j2_u_test_L.png` / `_R.png` : le U de cinq tables et douze chaises ;
- `photos/j2_u_coin_L.png` / `_R.png` : une jonction du U, vue de près.

Captures du jalon 3 :

- `photos/j3_panneau_L.png` / `_R.png` : le panneau vu à 5,7 m ;
- `photos/j3_rangees_L.png` / `_R.png` : disposition `rangees`, chaises aveugles en rouge ;
- `photos/j3_en_U_L.png` / `_R.png` : disposition `en_U` ;
- `photos/j3_ilots_L.png` / `_R.png` : disposition `ilots`.

## 8. État du relevé

Les cotes de la salle, de la porte, de la fenêtre, de l'écran, d'une chaise et
d'une table sont relevées et chargées par la scène. Restent à faire : les deux
diagonales, la position exacte des ouvertures au mètre, et la photo du plan
manuscrit.
