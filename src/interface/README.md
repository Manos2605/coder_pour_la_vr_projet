# Interface

Répartition selon `EQUIPE.md` :
- Maxence : panneau d'information spatial.
- Dimitry : audio spatial NKAudio.

## Panneau (`Panneau.h`, `Panneau.cpp`)

plaque de 2,60 × 1,20 m sur le mur du fond, à droite de la porte,
centre `(3,00 ; 1,55 ; 6,90)` m, face vers la salle. Le texte est extrudé en 3D
(`NkTextRenderer::ExtrudeText3D`, police `assets/fonts/DroidSans.ttf`) et
reconstruit seulement quand son contenu change.

`Panneau::Init(texte, meshesOeil)` prend le `NkTextRenderer` du renderer
principal (`For2D`, sous-système texte actif) et les `NkMeshSystem` des deux
œils. `Panneau::MettreAJour(nom, places, placesQuiVoient)` met le texte à jour ;
`Panneau::Submit(r3d, meshes, oeil)` soumet la plaque et le texte ;
`Panneau::Liberer(meshesOeil)` libère les maillages avant la fermeture.

Remarque : avec les kits du 2026-12-03, `ExtrudeText3D` laisse les indices
vides ; le module relit les sommets par la copie CPU du `NkMeshSystem` et
recrée le maillage avec des indices séquentiels (voir `DECISIONS.md`).
Ses contours sont en Y vers le bas : `ReconstruireLigne` miroite donc Y
autour du centre de la ligne et échange deux sommets par triangle.

## Son (`Son.h`, `Son.cpp`)

`SonPiece::Charger(positionSource, chemin)` ouvre le moteur audio, charge le
`.wav`, génère le HRTF synthétique et joue le son en boucle à une position
fixe. `SonPiece::MettreAJour(...)` donne la tête au moteur à chaque image.
`SonPiece::Arreter()` ferme tout.

Le module ne dépend ni de la pièce ni de NKXR : `main.cpp` lui passe la
position de la source (devant l'écran) et la pose de la tête.
