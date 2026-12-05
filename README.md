# VR-08: La salle de réunion d'une association

Application de réalité virtuelle en C++ bâtie sur les kits Nkentseu permettant à un membre du bureau d'une association de tester à l'échelle 1 des dispositions de 30 chaises et de vérifier la visibilité de l'écran dans le simulateur NKXR.

## Versions des outils et kits
- **Système de build** : Jenga `v2.10.3`
- **Compilateur** : MSYS2 UCRT64 (`clang++`, `libstdc++`)
- **Kits Nkentseu** : v2.9.x dec 2026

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