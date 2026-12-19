# Interface

Répartition selon `EQUIPE.md` :
- Maxence : panneau d'information spatial (fiche 3.1).
- Dimitry : audio spatial NKAudio (fiche 3.3).

## Son (`Son.h`, `Son.cpp`)

`SonPiece::Charger(positionSource, chemin)` ouvre le moteur audio, charge le
`.wav`, génère le HRTF synthétique et joue le son en boucle à une position
fixe. `SonPiece::MettreAJour(...)` donne la tête au moteur à chaque image.
`SonPiece::Arreter()` ferme tout.

Le module ne dépend ni de la pièce ni de NKXR : `main.cpp` lui passe la
position de la source (devant l'écran) et la pose de la tête.
