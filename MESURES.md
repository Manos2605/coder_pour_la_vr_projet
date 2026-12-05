# Mesures et performances

Toutes les mesures doivent être réellement effectuées. Ne pas remplacer les champs vides
par des estimations. Pour chaque essai, indiquer la date, la machine et la méthode.

## Jalon S1: Pièce vide en stéréo
### S1: Maxence 23P004
- Date :
- Processeur :
- Carte graphique :
- Mémoire RAM :
- Version des kits :
- Configuration : Release
- Durée : 60 secondes
- Temps d'image moyen (ms) :
- Temps d'image maximal / pire temps (ms) :
- Méthode / observations :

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
