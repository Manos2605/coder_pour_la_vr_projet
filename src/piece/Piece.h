#pragma once

// Base C++ indépendante de l'API Nkentseu.
// À intégrer au rendu NKXR après vérification des types et signatures du kit.

namespace vr08 {

struct PieceDimensions {
    float longueur = 0.0f;       // mètres
    float largeur = 0.0f;        // mètres
    float hauteur = 0.0f;        // mètres
    float epaisseurMur = 0.0f;   // mètres
};

// Vérifie que les dimensions ont été renseignées et sont positives.
// Cette fonction ne charge pas encore le JSON.
bool dimensionsValides(const PieceDimensions& dimensions);

} // namespace vr08
