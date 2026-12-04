#include "Piece.h"

namespace vr08 {

bool dimensionsValides(const PieceDimensions& d) {
    return d.longueur > 0.0f
        && d.largeur > 0.0f
        && d.hauteur > 0.0f
        && d.epaisseurMur > 0.0f;
}

} // namespace vr08
