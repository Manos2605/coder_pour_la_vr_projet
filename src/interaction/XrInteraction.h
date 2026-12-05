#pragma once

#include "NKCore/NkTypes.h"
#include "NKMath/NkVec.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKTime/NkChrono.h"
#include "NKXR/NkXrSession.h"

namespace vr08 {

    struct EtatInteraction {
        nkentseu::math::NkVec3f viewerOffset{0.0f, 0.0f, 1.80f};
        nkentseu::float32 ipdMeters = 0.063f;
    };

    // Fiche 1.3 : Construit une caméra 3D à partir d'une vue XR (projection décentrée)
    nkentseu::renderer::NkCamera3D CameraFromXrView(
        const nkentseu::xr::NkXrView &view,
        const nkentseu::math::NkVec3f &viewerOffset,
        nkentseu::float32 nearPlane,
        nkentseu::float32 farPlane);

    // Fiche 1.5 : Compteur de temps d'image et métriques CPU/GPU sur 300 images
    class CompteurCadence {
    public:
        void DebutImage();
        void FinImage(nkentseu::xr::NkXrSession *session);

    private:
        nkentseu::NkChrono m_chrono;
        nkentseu::uint32 m_nbImages = 0;
        nkentseu::float64 m_sommeMs = 0.0;
        nkentseu::float64 m_pireMs = 0.0;
    };

}