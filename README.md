# VR-08: La salle de réunion d'une association

Application de réalité virtuelle en C++ bâtie sur les kits Nkentseu permettant à un membre du bureau d'une association de tester à l'échelle 1 des dispositions de 30 chaises et de vérifier la visibilité de l'écran dans le simulateur NKXR.

État : jalons S1 à S3 (pièce aux cotes, meubles chargés depuis des fichiers,
saisie et pose, téléportation, son placé devant l'écran, s'asseoir sur une
chaise, panneau dans la salle, visées des chaises vers l'écran).

## Versions des outils et kits
- **Système de build** : Jenga `v2.10.3`
- **Compilateur** : MSYS2 UCRT64 (`clang++`, `libstdc++`)
- **Kits Nkentseu** : du 2026-12-03 (`KIT.txt`)

## Construction et exécution

```powershell
# Définir le chemin vers les kits si nécessaire
$env:JENGA_KITS = "../../KitNkentseu"

# Construire en Release
jenga build --config Release


# Choisir le backend graphique (vulkan ou opengl) et lancer
$env:NK_GFX_BACKEND = "opengl"
jenga run --config Release
```

Lancer depuis la racine du projet : les données et les maillages sont lus en
chemin relatif (`donnees/`, `assets/models/`).

## Commandes dans le simulateur
- souris : tête ;
- ZQSD / WASD : déplacement ;
- clic droit : saisir ou poser un meuble ; IJKL : tourner le meuble tenu ;
- flèche haut : téléportation ;
- clic gauche : s'asseoir sur la chaise visée ;
- Tab : se lever ;
- Échap : quitter.

Variables utiles : `NK_VR08_MEUBLES=0` masque les meubles (mesure de la pièce
vide), `NK_VR08_DISPO` choisit la disposition (`rangees`, `en_U`, `ilots`,
`essai`, ou un chemin `.json`), `NK_XR_SIM_POSE="yaw,pitch,x,y,z"` fige la tête,
`NK_XR_SHOT=90 NK_XR_SHOT_PREFIX=docs/photos/vue` écrit une image par œil.

## Données
- `donnees/piece.json` : cotes de la salle et des ouvertures (mètres).
- `donnees/meubles/catalogue.json` : type, fichier `.glb`, dimensions, couleur.
- `donnees/dispositions/essai.json` : U de cinq tables et douze chaises.
- `donnees/dispositions/rangees.json`, `en_U.json`, `ilots.json` : trois
  dispositions de 30 chaises pour les visées.
- `assets/fonts/DroidSans.ttf` : police du panneau.
- `donnees/sons/ecran.wav` : son placé devant l'écran (boucle de 27 s).

## Documentation
- `docs/PIECE.md` : relevé de la salle, plan coté, photos.
- `DECISIONS.md`, `MESURES.md`, `CREDITS.md`, `journal/`.

Vidéo du projet : à venir (release v1.0).
