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

## S3: Panneau lisible dans l'espace

### Problème
Dire à la personne servie quoi faire et l'état courant (nom de la
disposition, nombre de places, places qui voient l'écran) sans écran 2D, et
lisible depuis la salle.

### Options envisagées
- Texte 2D en surimpression (overlay) : lisible seulement par l'observateur du
  simulateur, pas dans le casque ni dans la scène.
- Plaque fine dans la salle, texte extrudé par `NkTextRenderer::ExtrudeText3D`
  (police `assets/fonts/DroidSans.ttf`, 32 px) : retenu.

### Choix
- Plaque de 2,60 × 1,20 × 0,04 m sur le mur du fond (`Z = 6,92 m`), à droite
  de la porte (centre porte `X = 1,10 m`), centre `(3,00 ; 1,55 ; 6,90)` m,
  face vers `-Z` (vers le milieu de la salle).
- 5 lignes : titre, nom de la disposition, nombre de places, places qui voient
  l'écran, consigne « Visez une chaise et serrez pour la deplacer ».
- Hauteur des lettres (hauteur d'em passée à l'extrusion) : titre 0,19 m
  (capitales ~13 cm), nom de la disposition 0,12 m, chiffres 0,13 m,
  consigne 0,12 m. La ligne la plus longue mesure 2,10 m sur 2,36 m utiles.
  Profondeur d'extrusion 4 mm.
- Un maillage de ligne n'est refait que si son texte change (nom de disposition
  ou chiffre des visées).
- Correction d'un défaut des kits du 2026-12-03 : `ExtrudeText3D` produit les
  sommets des triangles mais laisse le tableau d'indices vide (le maillage ne
  dessine rien). Le module relit les sommets (copie CPU du `NkMeshSystem`) et
  recrée le maillage avec les indices séquentiels `0..N-1`.
- Les contours de la police sont en Y vers le bas : le texte sortait inversé
  haut-bas. Dans `ReconstruireLigne`, Y est miroité autour du centre de la
  ligne, puis deux sommets de chaque triangle sont échangés pour garder le sens
  des faces.

### Justification
Une plaque dans la salle se lit comme un panneau réel, net dans les deux yeux
(texte vraiment posé dans l'espace). La taille retenue est un compromis : la
ligne « Disposition : … » occupe déjà 2,10 m sur les 2,36 m utiles. Sur la
capture `docs/photos/j3_panneau_L.png` prise à 5,7 m du panneau, le titre et les
chiffres se lisent ; les lignes secondaires restent petites dans l'image 639 px
par œil, elles seront plus nettes dans un casque.

## S3: Règle « 3 points sur 5 » pour les visées

### Problème
Décider si une place voit l'écran, sans être ni trop sévère (une tête au bord de
la vue) ni trop laxiste (la moitié de l'écran cachée).

### Options envisagées
- Le seul point centre : simple, mais une tête sur le centre déclare aveugle une
  place dont les coins restent visibles.
- Les 5 points tous libres : exige une vue parfaite, trop sévère.
- Au moins 3 des 5 points libres : retenu.

### Choix
- Pour chaque chaise : un point œil à `(x, 1,20 ; z)` (hauteur provisoire,
  voir MESURES.md) et 5 points sur l'écran : le centre et 4 points à 10 % des
  coins.
- Un rayon par couple œil-point (`NkRayOBB3D` pour chaque autre meuble, avec
  `maxT = distance jusqu'à l'écran - 2 cm`).
- En plus du meuble, une boîte « tête » de 0,20 × 0,22 × 0,20 m (de 1,08 à
  1,30 m) est posée sur chaque autre chaise (`NkRayAABB3D`). On ignore sa
  propre chaise.
- Une chaise voit si au moins 3 des 5 points sont libres. Les autres sont
  teintées en rouge vif (`0,95 ; 0,05 ; 0,05`) et leurs indices sont écrits au
  journal.
- Recalcul seulement au chargement et quand un meuble bouge
  (`Piece::DeplacerMeuble` marque le résultat à refaire).

### Justification
La règle 3/5 tolère un coin bas ou une tête sur un point sans déclarer la
place aveugle, tout en refusant une place dont le centre et un côté sont
cachés. Limite connue : la chaise de couleur rouge (`chaise_rouge`, teinte
`0,72 ; 0,10 ; 0,12`) est proche du rouge d'alerte ; le journal donne la liste
exacte des places qui ne voient pas.
