# Décisions du projet

## S1: Repère spatial (confirmé)

### Problème
Définir un repère unique pour reconstruire la salle.

### Options envisagées
- Origine au centre de la salle.
- Origine au sol dans un coin de la salle.

### Choix
Origine au sol dans le coin à gauche du mur où se trouve l'écran.

### Axes
- `+X` : vers la droite, le long du mur de l'écran.
- `+Y` : vers le haut.
- `+Z` : vers le fond de la salle ; l'écran est sur le plan `Z = 0`, donc une
  personne qui regarde l'écran regarde vers `-Z`.
- Unité : le mètre.

### Justification
Ce repère facilite le positionnement cohérent des murs, ouvertures et meubles.
Il est utilisé tel quel dans `donnees/piece.json`, `src/piece/` et `src/main.cpp`
(départ du visiteur à `x = 4,38 m`, `z = 3,00 m`).

### Statut
Confirmé en S2.

## S2: Maillages `.glb` et couleur des meubles

### Problème
Les cinq meubles doivent venir de fichiers. Les maillages
`.glb` sont importés (chaise, table, porte, fenêtre), mais leurs matériaux glTF
n'étaient pas reliés au rendu : les objets sortaient noirs.

### Options envisagées
- Relier les matériaux glTF par sous-maillage (`materialSlots`) : testé, rendu
  noir sur les meubles.
- Donner une couleur par type avec le champ `tint` du `NkDrawCall3D` : retenu.

### Choix
Un `tint` par type, lu dans `donnees/meubles/catalogue.json` (`r`, `g`, `b`).
Le maillage reste celui du fichier ; seule l'albédo est imposée.

### Justification
Les quatre chaises et la table sont visibles et distinctes (rouge, bleu, jaune,
vert citron, bois). Les détails du maillage (coque, pieds, poignée) restent
visibles. Quand le moteur reliera les matériaux glTF, il suffira de retirer le
`tint` de `Piece::Submit`.

## S2: Position de la porte et de la fenêtre

### Problème
Les positions des ouvertures n'ont pas été relevées au mètre. La fenêtre mesure
7,11 m et ne peut pas tenir sur un mur court de 6,92 m.

### Options envisagées
- Fenêtre sur un mur court, réduite pour tenir : cote fausse.
- Porte et fenêtre sur les deux murs longs, face à face : retenu.

### Choix
La porte est sur le mur du fond (`Z = 6,92 m`, centre `X = 1,10 m`) et la fenêtre
sur le mur avant (`Z = 0`, centre `X = 4,38 m`). Elles se font face.
L'écran est sur le mur court gauche (`X = 0`, centre `Z = 3,46 m`), le plus
proche de la porte ; il regarde vers `+X`.

### Justification
Les deux cotes mesurées sont respectées et la demande « la fenêtre en face de la
porte » est satisfaite. L'écran quitte le mur avant pour laisser la fenêtre s'y
poser. Les positions restent à confirmer au mètre
(voir `docs/PIECE.md`, section 4).

## S2: Lumière d'appoint

### Problème
Le moteur n'a pas de lumière ambiante. Avec une seule directionnelle, le mur
droit et le bas des murs restaient noirs.

### Options envisagées
- Augmenter l'intensité du soleil : brûle le sol et ne règle pas les faces
  opposées.
- Ajouter une seconde directionnelle faible, sans ombre : retenu.

### Choix
Une lumière d'appoint directionnelle (`0,4 ; -0,5 ; 0,3`, intensité 0,9, sans
ombre) dans `src/main.cpp`.

### Justification
Les quatre murs sont lisibles, la scène reste peu coûteuse (pas de seconde
passe d'ombre). La mesure de cadence S1 a été faite avec cette lumière.

Sa direction a été retournée le 2026-12-12 : la porte est passée sur le mur du
fond et ce mur restait noir. Le nombre de lumières et d'ombres ne change pas,
donc la mesure reste valable.

## S2: Saisie des meubles et téléportation

### Problème
Déplacer les meubles et le visiteur sans que les objets passent à travers
les murs ou les uns dans les autres, tout en restant lisible au casque.

### Choix
- Saisie par rayon (`NkRayOBB3D`) et pose par intersection rayon/sol, avec
  refus si le meuble sort de la salle ou chevauche un autre (`NkOBB2DvsOBB2D`).
- Rotation par pas de 15° au stick droit, refusée si elle provoque un
  chevauchement.
- Déplacement du visiteur par téléportation : le stick gauche poussé vers
  l'avant affiche un disque au sol (vert si la cible est libre, rouge sinon) ;
  au relâchement, `viewerOffset` est décalé pour que la tête arrive au-dessus
  du disque. La marche continue au stick est abandonnée.

### Justification
La marche continue au stick donne le mal des transports ; la téléportation
est plus confortable, ce qui compte autant que la vitesse dans cette salle.
Le décalage de monde (`viewerOffset`) conserve la pose de tracking comme
vérité, et la collision côté meubles empêche les meubles de se traverser.

## S3: Son placé devant l'écran

### Problème
Le son doit venir de l'écran, pas du casque entier. Il faut choisir le son,
sa place et le mode de spatialisation.

### Options envisagées
- Son d'ambiance plat (sans 3D) : simple, mais rien ne dit d'où il vient.
- Voix enregistrée par nous, jouée en boucle devant l'écran, avec HRTF
  synthétique (`GenerateSyntheticHrtf`) : retenu.

### Choix
- `donnees/sons/ecran.wav`, boucle de 27 s, 44,1 kHz, stéréo.
- Source fixe à 10 cm du mur de l'écran, à hauteur de l'écran :
  `(0,10 ; 1,35 ; 3,46)` m, calculée depuis `Piece::Ecran()`.
- `AudioLoader::Load`, puis `AudioEngine::Play` avec `looping`, `positional`
  et `useHrtf`. Les oreilles suivent la tête à chaque image
  (`SetListenerPosition`, `SetListenerOrientation`) avec `viewerOffset`.
- Si le HRTF synthétique ou le moteur audio échoue, la scène continue sans
  son : le son n'est pas une condition de marche.

### Justification
Une source ponctuelle devant l'écran donne l'illusion que la personne parle
de l'écran, comme dans la vraie salle. Le HRTF synthétique ne demande aucun
fichier et donne l'écart entre les oreilles quand on tourne la tête.

## S3: Hauteur des yeux d'une personne assise

### Problème
En s'asseyant, la tête doit descendre à la hauteur des yeux d'une personne
assise sur les chaises de la salle. Cette hauteur doit être la même que
celle des visées, sinon la vue assise contredit la couleur
des chaises.

### Choix
- `viewerOffset.y = kHauteurYeuxAssis - vue.position.y`, avec
  `kHauteurYeuxAssis = 1,20 m` dans `src/interaction/Interaction.cpp`.
- 1,20 m = 1,70 m debout moins 0,50 m, en attendant la mesure réelle.
- La même touche que la visée sert à s'asseoir (clic gauche) ; la touche
  Menu (Tab dans le simulateur) relève le visiteur au-dessus de la chaise.

### Justification
On ne déplace pas la pose de tracking : on décale le monde sous elle. Le
résultat se vérifie sur la capture `docs/photos/j3_vue_ecran_L.png`, prise
assis sur une chaise jaune.

### À faire
Remplacer 1,20 m par la moyenne mesurée et l'écrire dans
`MESURES.md`.
