# Crédits et attributions VR-08

## Code et architecture moteur
- **Boucle XR et structure de base** : Boucle XR reprise de `NKXRDemo` (Nkentseu, Rihen)[cite: 7].
- **Moteur et kits** : Kits Nkentseu (`NKWindow`, `NKEvent`, `NKLogger`, `NKTime`, `NKMath`, `NKRHI`, `NKRenderer`, `NKXR`, `NKCollision`, `NKSerialization`, `NKAudio`) développés par Rihen et l'équipe Nkentseu.

## Maillages et données de la salle
- **Chaise (six coloris), table, porte, fenêtre** : maillages `.glb` de
  `assets/models/`, produits par Maxence aux cotes mesurées (salle E103), avec
  l'outil Python `claude AI`.
- **Cotes de la salle, de la porte, de la fenêtre, de l'écran, d'une chaise et
  d'une table** : relevé de Maxence et Dimitry le 2 décembre 2026
  (`docs/PIECE.md`).

## Police du panneau
- **`assets/fonts/DroidSans.ttf`** : Droid Sans (Apache License 2.0),
  copiée depuis `Nkentseu/Resources/Fonts/`.

## Son
- **`donnees/sons/ecran.wav`** : science teacher leacturing télécharger sur : https://pixabay.com/fr/users/freesound_community-46691455/.

## Assistance au développement
- **Gemini (Google)** : Aide à la structuration de `src/interaction/XrInteraction.h/.cpp` et à l'adaptation de `src/main.cpp` vers la boucle stéréo `NKXR` et le compteur de cadence `NkChrono` (S1).
- **Codebuff (Buffy AI)** : Aide sur `src/piece/Piece.h/.cpp`, `donnees/piece.json`,
  `donnees/meubles/catalogue.json`, `donnees/dispositions/essai.json`, les
  captures du jalon 2 et la mise à jour de `docs/PIECE.md`, `MESURES.md`,
  `DECISIONS.md` et de ce journal (S2). Maxence doit pouvoir expliquer et
  modifier ce code à la soutenance.
