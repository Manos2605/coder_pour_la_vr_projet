#include "XrInteraction.h"
#include "NKLogger/NkLog.h"

namespace vr08 {

    using namespace nkentseu;
    using namespace nkentseu::math;
    using namespace nkentseu::renderer;
    using namespace nkentseu::xr;

    NkCamera3D CameraFromXrView(const NkXrView &view,
                                const NkVec3f &viewerOffset,
                                float32 nearPlane,
                                float32 farPlane) {
        NkCamera3D cam;
        cam.SetNearFar(nearPlane, farPlane);

        const NkVec3f posOeil = view.position + viewerOffset;
        const NkVec3f forward = NkXrForward(view.orientation);
        const NkVec3f up = NkXrUp(view.orientation);

        cam.SetPosition(posOeil);
        cam.SetTarget(posOeil + forward);
        cam.SetUp(up);

        cam.SetFovAsym(view.fov.angleLeft, view.fov.angleRight,
                       view.fov.angleUp, view.fov.angleDown);
        return cam;
    }

    void CompteurCadence::DebutImage() {
        (void)m_chrono.Reset();
    }

    void CompteurCadence::FinImage(NkXrSession *session) {
        const float64 dtMs = m_chrono.Elapsed().ToMilliseconds();
        m_sommeMs += dtMs;
        if (dtMs > m_pireMs) {
            m_pireMs = dtMs;
        }
        ++m_nbImages;

        if (m_nbImages >= 300) {
            const float64 moyMs = m_sommeMs / static_cast<float64>(m_nbImages);

            NkXrPerfMetrics perf{};
            if (session != nullptr && session->GetPerfMetrics(perf) && perf.available) {
                logger.Info("[Cadence 300 img] Moy: %.2f ms | Pire: %.2f ms | App CPU: %.2f ms | App GPU: %.2f ms",
                            moyMs, m_pireMs, perf.appCpuMs, perf.appGpuMs);
            } else {
                logger.Info("[Cadence 300 img] Moy: %.2f ms | Pire: %.2f ms", moyMs, m_pireMs);
            }

            m_nbImages = 0;
            m_sommeMs = 0.0;
            m_pireMs = 0.0;
        }
    }

}