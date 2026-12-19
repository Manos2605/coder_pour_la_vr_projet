#include "Interaction.h"

#include "NKCollision/NkColTests.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkAngle.h"
#include "NKMath/NkMat.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include "../piece/Piece.h"

namespace vr08 {

    using namespace nkentseu;
    using namespace nkentseu::math;
    using namespace nkentseu::renderer;
    namespace nkxr = nkentseu::xr;

    namespace {

        constexpr float32 kPorteeRayon = 20.0f;
        constexpr float32 kPasRotationDeg = 15.0f;
        constexpr float32 kSeuilStick = 0.6f;
        constexpr float32 kSeuilRelache = 0.25f;
        constexpr float32 kRayonVisiteur = 0.30f;

        // Fiche 3.4 : hauteur des yeux d'une personne assise sur les chaises de
        // la salle. Valeur provisoire (1,70 m debout moins 0,50 m) ; elle doit
        // être remplacée par la mesure de la fiche 3.2 (Maxence, MESURES.md),
        // sinon la vue assise contredit la couleur des chaises.
        constexpr float32 kHauteurYeuxAssis = 1.20f;

        // Point où un rayon touche le sol (y = 0) : t = -origine.y / dir.y.
        bool ToucheSol(const NkVec3f &origine, const NkVec3f &direction, NkVec3f &point) {
            if (direction.y > -1e-4f) {
                return false;
            }
            const float32 t = -origine.y / direction.y;
            if (t <= 0.f || t > kPorteeRayon) {
                return false;
            }
            point = origine + direction * t;
            point.y = 0.f;
            return true;
        }

    } // namespace

    ActionsInteraction DeclarerActions(nkxr::NkXrActionSet &actions) {
        ActionsInteraction result;
        result.select = actions.CreateAction(
            { "selectionner", nkxr::NkXrActionType::NK_XR_ACTION_BOOL,
              nkxr::NkXrActionUsage::NK_XR_USAGE_SELECT });
        result.grab = actions.CreateAction(
            { "attraper", nkxr::NkXrActionType::NK_XR_ACTION_BOOL,
              nkxr::NkXrActionUsage::NK_XR_USAGE_GRAB });
        result.aim = actions.CreateAction(
            { "viser", nkxr::NkXrActionType::NK_XR_ACTION_POSE,
              nkxr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE });
        result.move = actions.CreateAction(
            { "deplacer", nkxr::NkXrActionType::NK_XR_ACTION_VEC2,
              nkxr::NkXrActionUsage::NK_XR_USAGE_MOVE });
        result.moveRight = actions.CreateAction(
            { "tourner", nkxr::NkXrActionType::NK_XR_ACTION_VEC2,
              nkxr::NkXrActionUsage::NK_XR_USAGE_MOVE_RIGHT });
        result.menu = actions.CreateAction(
            { "menu", nkxr::NkXrActionType::NK_XR_ACTION_BOOL,
              nkxr::NkXrActionUsage::NK_XR_USAGE_MENU });
        result.haptic = actions.CreateAction(
            { "vibrer", nkxr::NkXrActionType::NK_XR_ACTION_HAPTIC,
              nkxr::NkXrActionUsage::NK_XR_USAGE_HAPTIC });
        return result;
    }

    void Interaction::MettreAJour(Piece &piece,
                                  nkxr::NkXrSession *session,
                                  const nkxr::NkXrSpace &space,
                                  nkxr::NkXrTime time,
                                  const nkxr::NkXrView &vue,
                                  NkVec3f &viewerOffset,
                                  float32 dt) {
        (void)dt;
        if (session == nullptr) {
            return;
        }

        // 1) Rayon de la main droite (AIM_POSE), exprimé dans la salle.
        nkxr::NkXrPose main;
        const bool haveHand = session->LocateActionPose(mActions.aim, space, time, main);
        const NkVec3f origine = haveHand ? main.position + viewerOffset : NkVec3f{};
        const NkVec3f direction = haveHand ? nkxr::NkXrForward(main.orientation) : NkVec3f{};

        collision::NkRay3D rayon;
        rayon.origin = origine;
        rayon.dir = direction;
        rayon.maxT = kPorteeRayon;

        // Touche Menu (Tab dans le simulateur) : front montant.
        nkxr::NkXrActionStateBool menu;
        const bool haveMenu = session->GetActionStateBool(mActions.menu, menu) && menu.active;
        const bool frontMenu = haveMenu && menu.changed && menu.current;

        // Assis : on ne peut ni saisir un meuble ni se téléporter. La touche
        // Menu relève le visiteur au-dessus de la chaise occupée.
        if (mAssis) {
            if (frontMenu && mChaise >= 0 && uint32(mChaise) < piece.NombreMeubles()) {
                const Meuble &chaise = piece.MeubleAt(uint32(mChaise));
                viewerOffset.x = chaise.x - vue.position.x;
                viewerOffset.z = chaise.z - vue.position.z;
                viewerOffset.y = 0.f;
                logger.Infof("[VR08][Interaction] Relevé : tête debout en (%.2f, %.2f).\n",
                             chaise.x, chaise.z);
                mAssis = false;
                mChaise = -1;
            }
            mIndexVise = -1;
            piece.SetMeubleVise(-1);
            piece.SetMeubleSaisi(-1);
            return;
        }

        // 2) Meuble visé : le plus proche le long du rayon (OBB 3D).
        mIndexVise = -1;
        if (haveHand && mIndexSaisi < 0) {
            float32 meilleurT = kPorteeRayon;
            for (uint32 i = 0; i < piece.NombreMeubles(); ++i) {
                const Meuble &meuble = piece.MeubleAt(i);
                const ModeleMeuble *modele = piece.ModeleDe(meuble.type);
                if (modele == nullptr) {
                    continue;
                }
                const NkVec3f centre{ meuble.x, modele->hauteur * 0.5f, meuble.z };
                const NkVec3f demi{ modele->largeur * 0.5f, modele->hauteur * 0.5f,
                                    modele->profondeur * 0.5f };
                const NkQuatf rotation = NkQuatf::RotateY(NkAngle::FromDeg(meuble.angle));
                collision::NkRayHit3D hit;
                if (collision::NkRayOBB3D(rayon, centre, demi, rotation, hit) && hit.t < meilleurT) {
                    meilleurT = hit.t;
                    mIndexVise = int(i);
                }
            }
        }

        // 3) S'asseoir : viser une chaise puis appuyer sur « sélectionner ».
        nkxr::NkXrActionStateBool select;
        const bool haveSelect = session->GetActionStateBool(mActions.select, select) && select.active;
        if (haveSelect && select.changed && select.current &&
            mIndexSaisi < 0 && mIndexVise >= 0 &&
            piece.MeubleAt(uint32(mIndexVise)).type.StartsWith("chaise")) {
            const Meuble &chaise = piece.MeubleAt(uint32(mIndexVise));
            // Le décalage vertical vaut hauteur assise moins hauteur actuelle
            // de la tête : la pose de tracking reste la vérité, on déplace le
            // monde sous elle.
            viewerOffset.x = chaise.x - vue.position.x;
            viewerOffset.z = chaise.z - vue.position.z;
            viewerOffset.y = kHauteurYeuxAssis - vue.position.y;
            mAssis = true;
            mChaise = mIndexVise;
            logger.Infof("[VR08][Interaction] Assis sur %s en (%.2f, %.2f), angle %.0f deg ; "
                         "yeux à %.2f m (Tab pour se lever).\n",
                         chaise.type.CStr(), chaise.x, chaise.z, chaise.angle,
                         kHauteurYeuxAssis);
            mIndexVise = -1;
            piece.SetMeubleVise(-1);
            piece.SetMeubleSaisi(-1);
            return;
        }

        // 4) Attraper : front montant de GRAB.
        nkxr::NkXrActionStateBool grab;
        const bool haveGrab = session->GetActionStateBool(mActions.grab, grab) && grab.active;
        if (haveGrab && grab.changed && grab.current &&
            mIndexSaisi < 0 && mIndexVise >= 0) {
            mIndexSaisi = mIndexVise;
            NkVec3f sol;
            if (ToucheSol(origine, direction, sol)) {
                const Meuble &meuble = piece.MeubleAt(uint32(mIndexSaisi));
                mDecalageSaisie = NkVec2f{ meuble.x - sol.x, meuble.z - sol.z };
            }
            else {
                mDecalageSaisie = NkVec2f{ 0.f, 0.f };
            }
            mStickAuRepos = true;
            logger.Infof("[VR08][Interaction] Saisie du meuble %d (%s).\n",
                         mIndexSaisi, piece.MeubleAt(uint32(mIndexSaisi)).type.CStr());
        }

        // 5) Pendant la saisie : rotation au stick droit, puis position au sol.
        if (mIndexSaisi >= 0) {
            const uint32 index = uint32(mIndexSaisi);
            const Meuble &meuble = piece.MeubleAt(index);
            float32 angle = meuble.angle;
            float32 x = meuble.x;
            float32 z = meuble.z;

            nkxr::NkXrActionStateVec2 stick;
            const bool haveStick = session->GetActionStateVec2(mActions.moveRight, stick) && stick.active;
            if (haveStick) {
                const float32 axe = stick.current.x;
                if (mStickAuRepos && NkAbs(axe) > kSeuilStick) {
                    angle += (axe > 0.f) ? kPasRotationDeg : -kPasRotationDeg;
                    if (angle > 180.f) {
                        angle -= 360.f;
                    }
                    if (angle < -180.f) {
                        angle += 360.f;
                    }
                    mStickAuRepos = false;
                }
                else if (NkAbs(axe) < 0.3f) {
                    mStickAuRepos = true;
                }
            }

            NkVec3f sol;
            if (ToucheSol(origine, direction, sol)) {
                x = sol.x + mDecalageSaisie.x;
                z = sol.z + mDecalageSaisie.y;
            }

            // Refus si le meuble sort de la salle ou chevauche un autre meuble :
            // il reste à sa dernière place libre.
            if (piece.PositionLibre(index, x, z, angle)) {
                piece.DeplacerMeuble(index, x, z, angle);
            }

            // 6) Relâcher GRAB pose le meuble (dernière place libre conservée).
            if (!haveGrab || (grab.changed && !grab.current)) {
                logger.Infof("[VR08][Interaction] Pose du meuble %d en (%.2f, %.2f) angle %.0f deg.\n",
                             mIndexSaisi, piece.MeubleAt(index).x, piece.MeubleAt(index).z,
                             piece.MeubleAt(index).angle);
                mIndexSaisi = -1;
            }
        }

        piece.SetMeubleVise(mIndexVise);
        piece.SetMeubleSaisi(mIndexSaisi);

        // 7) Téléportation : stick gauche poussé vers l'avant, relâché pour
        //    déplacer le visiteur au-dessus du disque.
        nkxr::NkXrActionStateVec2 move;
        const bool haveMove = session->GetActionStateVec2(mActions.move, move) && move.active;
        const bool pousse = haveMove && move.current.y > kSeuilStick;
        if (pousse) {
            mTeleportArme = true;
        }
        if (mTeleportArme) {
            NkVec3f sol;
            if (ToucheSol(origine, direction, sol)) {
                mCibleTeleport = sol;
                mCibleValide = piece.PointLibre(sol.x, sol.z, kRayonVisiteur);
            }
            else {
                mCibleValide = false;
            }

            const bool relache = !haveMove || move.current.y < kSeuilRelache;
            if (relache) {
                if (mCibleValide) {
                    // La tête arrive au-dessus du disque : on décale le monde
                    // sous le tracking, jamais la pose de la tête.
                    viewerOffset.x = mCibleTeleport.x - vue.position.x;
                    viewerOffset.z = mCibleTeleport.z - vue.position.z;
                    logger.Infof("[VR08][Interaction] Téléportation en (%.2f, %.2f).\n",
                                 mCibleTeleport.x, mCibleTeleport.z);
                }
                else {
                    logger.Info("[VR08][Interaction] Téléportation refusée (hors salle ou dans un meuble).\n");
                }
                mTeleportArme = false;
            }
        }
    }

    void Interaction::SoumettreIndicateurs(NkRender3D *r3d,
                                           NkMeshSystem *meshes,
                                           const NkVec3f &viewerOffset) const {
        (void)viewerOffset;
        if (r3d == nullptr || meshes == nullptr || !mTeleportArme) {
            return;
        }

        NkDrawCall3D dc;
        dc.mesh = meshes->GetCylinder(32);
        dc.transform = NkMat4f::Translate({ mCibleTeleport.x, 0.012f, mCibleTeleport.z }) *
                       NkMat4f::Scale({ 0.70f, 0.01f, 0.70f });
        dc.aabb = { { mCibleTeleport.x - 0.35f, 0.f, mCibleTeleport.z - 0.35f },
                    { mCibleTeleport.x + 0.35f, 0.03f, mCibleTeleport.z + 0.35f } };
        dc.tint = mCibleValide ? NkVec3f{ 0.20f, 0.90f, 0.30f } : NkVec3f{ 0.95f, 0.20f, 0.20f };
        dc.metallic = 0.f;
        dc.roughness = 0.5f;
        dc.castShadow = false;
        r3d->Submit(dc);
    }

}
