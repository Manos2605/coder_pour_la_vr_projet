#pragma once

// Module src/interaction/ : Dimitry (VR-08)
//
// Les actions XR sont déclarées ici, une seule fois. main.cpp attache le jeu
// d'actions puis appelle MettreAJour() à chaque image et
// SoumettreIndicateurs() dans la passe de rendu de chaque œil.

#include "NKCore/NkTypes.h"
#include "NKMath/NkVec.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKXR/NkXrInput.h"
#include "NKXR/NkXrPose.h"
#include "NKXR/NkXrSession.h"

namespace nkentseu {
    namespace renderer {
        class NkRender3D;
        class NkMeshSystem;
    } // namespace renderer
} // namespace nkentseu

namespace vr08 {

    class Piece;

    // Les intentions utilisées par l'interaction. Les handles viennent de
    // DeclarerActions() ; ne pas les créer ailleurs (un usage une seule fois).
    struct ActionsInteraction {
        nkentseu::xr::NkXrActionHandle select = nkentseu::xr::NK_XR_ACTION_INVALID;    // clic principal
        nkentseu::xr::NkXrActionHandle grab = nkentseu::xr::NK_XR_ACTION_INVALID;      // clic droit
        nkentseu::xr::NkXrActionHandle aim = nkentseu::xr::NK_XR_ACTION_INVALID;       // pose de visée
        nkentseu::xr::NkXrActionHandle move = nkentseu::xr::NK_XR_ACTION_INVALID;      // stick gauche
        nkentseu::xr::NkXrActionHandle moveRight = nkentseu::xr::NK_XR_ACTION_INVALID; // stick droit
        nkentseu::xr::NkXrActionHandle menu = nkentseu::xr::NK_XR_ACTION_INVALID;      // touche Menu (Tab)
        nkentseu::xr::NkXrActionHandle haptic = nkentseu::xr::NK_XR_ACTION_INVALID;    // vibration
    };

    // déclare GRAB, AIM_POSE et MOVE_RIGHT (plus SELECT, MOVE, MENU et
    // HAPTIC déjà nécessaires au reste de l'application).
    ActionsInteraction DeclarerActions(nkentseu::xr::NkXrActionSet &actions);

    // état de l'interaction d'une image.
    class Interaction {
        public:
            // Appelée chaque image, avant le rendu.
            //  - vise et met en surbrillance le meuble touché par le rayon ;
            //  - saisit / déplace / tourne / pose le meuble tenu ;
            //  - arme et exécute la téléportation du visiteur ;
            //  - s'assied sur une chaise visée (sélectionner) et se relève
            //    avec la touche Menu.
            void MettreAJour(Piece &piece,
                             nkentseu::xr::NkXrSession *session,
                             const nkentseu::xr::NkXrSpace &space,
                             nkentseu::xr::NkXrTime time,
                             const nkentseu::xr::NkXrView &vue,
                             nkentseu::math::NkVec3f &viewerOffset,
                             nkentseu::float32 dt);

            // Disque de téléportation (vert : valide, rouge : refusé).
            void SoumettreIndicateurs(nkentseu::renderer::NkRender3D *r3d,
                                      nkentseu::renderer::NkMeshSystem *meshes,
                                      const nkentseu::math::NkVec3f &viewerOffset) const;

            int MeubleSaisi() const { return mIndexSaisi; }
            int MeubleVise() const { return mIndexVise; }
            bool TeleportArme() const { return mTeleportArme; }
            bool Assis() const { return mAssis; }

            void SetActions(const ActionsInteraction &actions) { mActions = actions; }

        private:
            ActionsInteraction mActions;

            int mIndexVise = -1;
            int mIndexSaisi = -1;

            // Décalage entre le point du sol visé et le centre du meuble au
            // moment de la saisie : le meuble ne saute pas sous le rayon.
            nkentseu::math::NkVec2f mDecalageSaisie{ 0.f, 0.f };
            bool mStickAuRepos = true;

            bool mTeleportArme = false;
            bool mCibleValide = false;
            nkentseu::math::NkVec3f mCibleTeleport{ 0.f, 0.f, 0.f };

            // Assise : la chaise occupée, et le décalage de monde qui place
            // les yeux à la hauteur d'une personne assise.
            bool mAssis = false;
            int mChaise = -1;
    };

} // namespace vr08
