// VR08 : La salle de réunion d'une association (Jalon S1)
//
// Architecture de rendu reprise de NKXRDemo (Nkentseu, Rihen) :
//   - Session NKXR dans l'espace STAGE (casque OpenXR ou simulateur stéréo) ;
//   - rMain (For2D + OFFSCREEN) : possède la frame, compose les deux yeux
//     côte à côte ou en vue spectateur ;
//   - rEye[2] (ForGame) : un renderer 3D par œil en mode partagé ;
//   - Mesure de cadence toutes les 300 images (moyenne et pire temps en ms) ;
//   - Hooks d'agent : NK_XR_SIM_POSE, NK_XR_SIM_IPD, NK_XR_SHOT,
//     NK_XR_SHOT_PREFIX, NK_XR_EXIT.

#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkTime.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#ifdef NK_RHI_VK_ENABLED
#include "NKRHI/Vulkan/NkVulkanDevice.h"
#endif
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Overlay/NkOverlayRenderer.h"

#include "NKXR/NKXR.h"

#include <cstdlib>
#include <cstdio>
#include <cstring>

// modules src/piece/ (Maxence) et src/interaction/, src/interface/ (Dimitry)
#include "piece/Piece.h"
#include "interaction/Interaction.h"
#include "interface/Son.h"
#include "interface/Panneau.h"

#ifdef DrawText
#undef DrawText
#endif

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) {
	d.appName = "VR08";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	// La scène de la salle vient de src/piece/ (module de Maxence).
	// L'instance et le chargement sont faits dans nkmain.

	// Caméra NKRenderer depuis une vue XR (pose + FOV asymétrique).
	NkCamera3D CameraFromXrView(const nkxr::NkXrView &view, const math::NkVec3f &viewerOffset) {
		NkCamera3DData cd;
		cd.position = view.position + viewerOffset;
		cd.target = cd.position + nkxr::NkXrForward(view.orientation);
		cd.up = nkxr::NkXrUp(view.orientation);
		cd.fovY = (view.fov.angleUp - view.fov.angleDown) * 180.f / math::NK_PI_F;
		const float32 tanW = math::NkTan(view.fov.angleRight) - math::NkTan(view.fov.angleLeft);
		const float32 tanH = math::NkTan(view.fov.angleUp) - math::NkTan(view.fov.angleDown);
		cd.aspect = (tanH > 1e-6f) ? (tanW / tanH) : 1.f;
		cd.nearPlane = 0.05f;
		cd.farPlane = 200.f;
		cd.useFovAsym = true;
		cd.fovLeft = view.fov.angleLeft;
		cd.fovRight = view.fov.angleRight;
		cd.fovUp = view.fov.angleUp;
		cd.fovDown = view.fov.angleDown;
		return NkCamera3D(cd);
	}

	uint64 EnvU64(const char *name, uint64 fallback) {
		const char *text = getenv(name);
		if (text == nullptr || *text == '\0') {
			return fallback;
		}
		return uint64(atoll(text));
	}

#ifdef NK_RHI_VK_ENABLED
	uint32 SplitExtensionList(char *list, const char **out, uint32 cap) {
		uint32 count = 0;
		char *cursor = list;
		while (*cursor != '\0' && count < cap) {
			while (*cursor == ' ') {
				++cursor;
			}
			if (*cursor == '\0') {
				break;
			}
			out[count] = cursor;
			++count;
			while (*cursor != '\0' && *cursor != ' ') {
				++cursor;
			}
			if (*cursor == ' ') {
				*cursor = '\0';
				++cursor;
			}
		}
		return count;
	}

	void *NkXrPickPhysicalDevice(void *vkInstance, void *user) {
		return static_cast<nkxr::NkXrSession *>(user)->GetVulkanPhysicalDevice(vkInstance);
	}
#endif

	// Compteur de cadence : moyenne et pire temps sur 300 images.
	struct CompteurCadence300 {
		static constexpr uint32 kFenetre = 300u;
		NkChrono chronoFrame;
		uint32 compteur = 0;
		float64 sommeMs = 0.0;
		float64 pireMs = 0.0;

		void DemarrerImage() {
			(void)chronoFrame.Reset();
		}

		void TerminerImage(nkxr::NkXrSession *session) {
			const float64 dtMs = chronoFrame.Elapsed().seconds * 1000.0;
			sommeMs += dtMs;
			if (dtMs > pireMs) {
				pireMs = dtMs;
			}
			++compteur;

			if (compteur >= kFenetre) {
				const float64 moyMs = sommeMs / float64(compteur);
				const float64 fps = (moyMs > 1e-6) ? (1000.0 / moyMs) : 0.0;

				nkxr::NkXrPerfMetrics metrics;
				if (session != nullptr && session->GetPerfMetrics(metrics) && metrics.available) {
					logger.Infof("[VR08][Cadence 300 img] moyen=%.2f ms (%.1f i/s) | pire=%.2f ms | "
								 "app CPU=%.2f GPU=%.2f ms | comp CPU=%.2f GPU=%.2f ms | rejouees=%d\n",
								 moyMs, fps, pireMs, metrics.appCpuMs, metrics.appGpuMs,
								 metrics.compositorCpuMs, metrics.compositorGpuMs, metrics.staleFrames);
				}
				else {
					logger.Infof("[VR08][Cadence 300 img] moyen=%.2f ms (%.1f i/s) | pire=%.2f ms\n",
								 moyMs, fps, pireMs);
				}

				compteur = 0;
				sommeMs = 0.0;
				pireMs = 0.0;
			}
		}
	};

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const uint64 shotFrame = EnvU64("NK_XR_SHOT", 0u);
	const uint64 exitFrame = EnvU64("NK_XR_EXIT", 0u);
	const char *shotPrefixEnv = getenv("NK_XR_SHOT_PREFIX");
	const char *shotPrefix = (shotPrefixEnv && *shotPrefixEnv) ? shotPrefixEnv : "vr08";

	// 1) Fenêtre
	NkWindowConfig winCfg;
	winCfg.title = "VR0: Salle de reunion (NKXR : souris = tete, ZQSD/WASD, Echap = quitter)";
	winCfg.width = 1280;
	winCfg.height = 720;
	winCfg.centered = true;
	winCfg.resizable = true;

	NkWindow window(winCfg);
	if (!window.IsValid()) {
		logger.Error("[VR08] Création fenêtre KO");
		return 1;
	}

	// 2) Session XR D'ABORD, device ENSUITE
	nkxr::NkXrSessionDesc xrDesc;
	xrDesc.window = &window;
	xrDesc.renderScale = 0.85f;
	xrDesc.halfRate = false;
	xrDesc.submitDepthLayer = true;
	nkxr::NkXrApplyEnvOverrides(xrDesc);

	const bool wantOpenXR = (xrDesc.backend == nkxr::NkXrBackendType::NK_XR_BACKEND_OPENXR);
	if (wantOpenXR) {
		logger.Info("[VR08] Backend XR demandé : OPENXR (NK_XR_BACKEND=openxr).");
	}
	else {
		logger.Info("[VR08] Backend XR demandé : SIMULATEUR (NK_XR_BACKEND=openxr pour tenter un casque).");
	}
	nkxr::NkXrSession *xrSession = nkxr::NkXrSession::Create(xrDesc);

	NkDeviceInitInfo devInfo{};
	devInfo.surface = window.GetSurfaceDesc();
	devInfo.width = (uint32)window.GetSize().width;
	devInfo.height = (uint32)window.GetSize().height;

	NkIDevice *device = nullptr;
	bool xrBound = false;

#ifdef NK_RHI_VK_ENABLED
	nkxr::NkXrVulkanRequirements xrVkReqs;
	const char *xrInstExt[32];
	const char *xrDevExt[32];

	if (xrSession != nullptr && wantOpenXR) {
		if (xrSession->GetVulkanRequirements(xrVkReqs)) {
			devInfo.api = NkGraphicsApi::NK_GFX_API_VULKAN;
			devInfo.context.vulkan.extraInstanceExt = xrInstExt;
			devInfo.context.vulkan.extraInstanceExtCount =
				SplitExtensionList(xrVkReqs.instanceExtensions, xrInstExt, 32);
			devInfo.context.vulkan.extraDeviceExt = xrDevExt;
			devInfo.context.vulkan.extraDeviceExtCount =
				SplitExtensionList(xrVkReqs.deviceExtensions, xrDevExt, 32);
			devInfo.context.vulkan.pickPhysicalDevice = &NkXrPickPhysicalDevice;
			devInfo.context.vulkan.pickPhysicalDeviceUser = xrSession;

			device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_VULKAN, devInfo);
			if (device != nullptr && device->IsValid()) {
				auto *vkDevice = static_cast<NkVulkanDevice *>(device);
				nkxr::NkXrVulkanBinding binding;
				binding.instance = vkDevice->GetVkInstance();
				binding.physicalDevice = vkDevice->GetNativePhysicalDevice();
				binding.device = vkDevice->GetVkDevice();
				binding.queueFamilyIndex = vkDevice->GetGraphicsQueueFamilyIndex();
				binding.queueIndex = 0;
				xrBound = xrSession->BindVulkan(binding);
			}
			if (!xrBound) {
				logger.Warn("[VR08] Liaison Vulkan/OpenXR échouée : repli sur le SIMULATEUR.");
			}
		}
		else {
			logger.Warn("[VR08] Runtime sans XR_KHR_vulkan_enable : repli sur le SIMULATEUR.");
		}
		if (!xrBound) {
			nkxr::NkXrSession::Destroy(xrSession);
		}
	}
#else
	if (xrSession != nullptr && wantOpenXR) {
		logger.Warn("[VR08] Kit compilé sans NK_RHI_VK_ENABLED : repli sur le SIMULATEUR.");
		nkxr::NkXrSession::Destroy(xrSession);
	}
#endif

	if (device == nullptr || !device->IsValid()) {
		devInfo.context.vulkan.extraInstanceExtCount = 0;
		devInfo.context.vulkan.extraDeviceExtCount = 0;
		devInfo.context.vulkan.pickPhysicalDevice = nullptr;
		devInfo.context.vulkan.pickPhysicalDeviceUser = nullptr;
		if (device != nullptr) {
			NkDeviceFactory::Destroy(device);
		}
		devInfo.api = NkGraphicsApi::NK_GFX_API_OPENGL;
		device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_OPENGL, devInfo);
		if (device == nullptr || !device->IsValid()) {
			devInfo.api = NkGraphicsApi::NK_GFX_API_NONE;
			device = NkDeviceFactory::CreateAutoDetect(devInfo);
		}
	}
	
	if (!device || !device->IsValid()) {
		logger.Error("[VR08] Création device RHI KO");
		if (xrSession != nullptr) {
			nkxr::NkXrSession::Destroy(xrSession);
		}
		window.Close();
		return 2;
	}

	uint32 W = devInfo.width;
	uint32 H = devInfo.height;

	NkRendererConfig cfgMain = NkRendererConfig::For2D(devInfo.api, W, H);
	cfgMain.Enable(NK_SS_OFFSCREEN);
	if (xrBound) {
		cfgMain.vsync = false;
	}
	NkRenderer *rMain = NkRenderer::Create(device, cfgMain);
	if (!rMain) {
		logger.Error("[VR08] Init compositeur 2D KO");
		NkDeviceFactory::Destroy(device);
		window.Close();
		return 3;
	}

	// 3) Repli simulateur si aucun casque n'a pris
	if (xrSession == nullptr) {
		xrDesc.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
		xrSession = nkxr::NkXrSession::Create(xrDesc);
	}
	if (xrSession == nullptr) {
		logger.Error("[VR08] Création session XR KO");
		NkRenderer::Destroy(rMain);
		NkDeviceFactory::Destroy(device);
		window.Close();
		return 4;
	}

	const nkxr::NkXrSystemInfo xrInfo = xrSession->GetSystemInfo();
	uint32 eyeW = W / 2;
	uint32 eyeH = H;
	if (xrBound) {
		const float32 renderScale = math::NkClamp(xrDesc.renderScale, 0.2f, 2.f);
		eyeW = uint32(float32(xrInfo.views[0].recommendedWidth) * renderScale);
		eyeH = uint32(float32(xrInfo.views[0].recommendedHeight) * renderScale);
		if (eyeW < 64u) eyeW = 64u;
		if (eyeH < 64u) eyeH = 64u;
		if (!xrSession->CreateHmdSwapchains(eyeW, eyeH)) {
			logger.Warn("[VR08] Swapchains casque KO.");
		}
	}
	logger.Infof("[VR08] Système : %s (%s) : rendu %ux%u par œil.\n",
				 xrInfo.systemName, xrBound ? "SESSION CASQUE RÉELLE" : "simulateur", eyeW, eyeH);

	NkOffscreenTarget *eyeTargets[nkxr::NK_XR_EYE_COUNT] = { nullptr, nullptr };
	NkRenderer *rEye[nkxr::NK_XR_EYE_COUNT] = { nullptr, nullptr };
	nkxr::NkXrSwapchain *eyeSwapchains[nkxr::NK_XR_EYE_COUNT] = { nullptr, nullptr };

	for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
		NkOffscreenDesc od;
		od.width = eyeW;
		od.height = eyeH;
		od.hasDepth = true;
		od.hdr = false;
		od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
		od.readable = true;
		od.readback = true;
		const char *eyeName = (e == 0) ? "VR08_OeilGauche" : "VR08_OeilDroit";
		od.name = eyeName;

		eyeTargets[e] = rMain->CreateOffscreen(od);
		if (eyeTargets[e] == nullptr) {
			logger.Errorf("[VR08] Cible œil %u KO\n", e);
			return 5;
		}

		NkRendererConfig cfgEye = NkRendererConfig::ForGame(devInfo.api, eyeW, eyeH);
		cfgEye.Disable(NK_SS_RENDER2D);
		cfgEye.Disable(NK_SS_TEXT);
		cfgEye.Disable(NK_SS_OVERLAY);
		cfgEye.Enable(NK_SS_OFFSCREEN);
		if (xrBound) {
			cfgEye.postProcess.ssao = (EnvU64("NK_XR_SSAO", 0) != 0);
			cfgEye.postProcess.fxaa = true;
			cfgEye.postProcess.bloom = (EnvU64("NK_XR_BLOOM", 0) != 0);
			cfgEye.shadow.resolution = uint32(EnvU64("NK_XR_SHADOW_RES", 1024));
			cfgEye.shadow.cascadeCount = uint32(EnvU64("NK_XR_SHADOW_CASCADES", 2));
			cfgEye.postProcess.taa = (EnvU64("NK_XR_TAA", 1) != 0);
		}

		rEye[e] = NkRenderer::Create(device, cfgEye);
		if (rEye[e] == nullptr) {
			logger.Errorf("[VR08] Renderer œil %u KO\n", e);
			return 6;
		}
		rEye[e]->SetRenderSizeOverride(eyeW, eyeH);
		rEye[e]->SetFinalColorTarget(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()));
		rEye[e]->SetBackgroundColor({ 0.08f, 0.09f, 0.12f, 1.f });
		if (auto *shadow = rEye[e]->GetShadow()) {
			shadow->GetConfig().autoFitDirectional = true;
		}

		nkxr::NkXrSwapchainDesc scDesc;
		scDesc.width = eyeW;
		scDesc.height = eyeH;
		scDesc.imageCount = 1;
		scDesc.eye = nkxr::NkXrEye(e);
		scDesc.name = eyeName;
		eyeSwapchains[e] = xrSession->CreateSwapchain(scDesc);
		eyeSwapchains[e]->SetImageNative(0, uint64(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()).id));
	}

	// 4) Actions XR : déclarées dans src/interaction/
	nkxr::NkXrActionSet actions;
	const vr08::ActionsInteraction act = vr08::DeclarerActions(actions);
	xrSession->AttachActionSet(actions);

	// 5) Événements fenêtre 
	bool running = true;
	bool pendingResize = false;
	uint32 pendingW = W, pendingH = H;
	NkEventSystem &events = NkEvents();

	events.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) {
		running = false;
	});
	events.AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent *e) {
		if (e->GetKey() == NkKey::NK_ESCAPE) {
			xrSession->RequestExit();
		}
	});
	events.AddEventCallback<NkWindowResizeEvent>([&](NkWindowResizeEvent *e) {
		const uint32 w = (uint32)e->GetWidth(), h = (uint32)e->GetHeight();
		if (w >= 64 && h >= 32 && (w != W || h != H)) {
			pendingResize = true;
			pendingW = w;
			pendingH = h;
		}
	});

	window.ShowMouse(false);
	window.ClipMouseToClient(true);

	// 6) Boucle principale XR 
	nkxr::NkXrSpace stageSpace(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
	uint64 frameIdx = 0;
	bool sessionRunning = false;

	const bool xrHalfRate = xrDesc.halfRate;
	NkChrono frameLimiter;
	const bool xrShadowOn = (EnvU64("NK_XR_SHADOW", 1) != 0);
	const bool spectatorView = (EnvU64("NK_XR_SPECTATOR", xrBound ? 1 : 0) != 0);

	// Position initiale de départ dans la pièce (au milieu, à 3 m du mur avant)
	NkVec3f worldOffset(4.38f, 0.0f, 3.0f);
	NkChrono locoChrono;
	CompteurCadence300 cadence;

	// saisie des meubles et téléportation.
	vr08::Interaction interaction;
	interaction.SetActions(act);

	// la salle et les meubles.
	// NK_VR08_DISPO choisit la disposition : nom (rangees, en_U, ilots, essai)
	// ou chemin complet (donnees/dispositions/rangees.json).
	NkString cheminDisposition("donnees/dispositions/essai.json");
	{
		const char *dispoEnv = getenv("NK_VR08_DISPO");
		if (dispoEnv != nullptr && *dispoEnv != '\0') {
			if (strchr(dispoEnv, '/') != nullptr || strchr(dispoEnv, '\\') != nullptr ||
				strstr(dispoEnv, ".json") != nullptr) {
				cheminDisposition = dispoEnv;
			}
			else {
				char buf[256];
				snprintf(buf, sizeof(buf), "donnees/dispositions/%s.json", dispoEnv);
				cheminDisposition = buf;
			}
		}
	}
	vr08::Piece piece;
	if (!piece.Charger("donnees/piece.json", "donnees/meubles/catalogue.json",
					   cheminDisposition.CStr())) {
		logger.Error("[VR08] Chargement de la salle KO : la scène restera vide.");
	}
	piece.SetMeublesVisibles(EnvU64("NK_VR08_MEUBLES", 1) != 0);
	for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
		piece.ChargerMaillages(rEye[e], e);
	}
	piece.MettreAJourVisibilite();
	logger.Infof("[VR08] Repère : origine au sol au coin (0, 0), +X à droite, +Z vers le fond ; écran sur le mur X = 0.");

	// panneau lisible dans l'espace (module src/interface/).
	// Le texte est pris sur rMain (For2D : sous-système texte actif) et les
	// maillages extrudés sont créés dans le MeshSystem de chaque oeil.
	vr08::Panneau panneau;
	NkMeshSystem *meshesPanneau[2] = { rEye[0]->GetMeshSystem(), rEye[1]->GetMeshSystem() };
	{
		NkTextRenderer *texte = rMain->GetTextRenderer();
		if (panneau.Init(texte, meshesPanneau)) {
			panneau.MettreAJour(piece.Dispo().nom.CStr(), piece.Visi().places,
								piece.Visi().placesQuiVoient);
		}
		else {
			logger.Warn("[VR08] Panneau texte indisponible : la plaque reste posée sans texte.");
		}
	}

	// son placé devant l'écran (module src/interface/).
	// La source est fixe, à hauteur de l'écran, à 10 cm du mur.
	vr08::SonPiece son;
	{
		const auto &ecran = piece.Ecran();
		const NkVec3f positionEcran(0.10f, ecran.appui + ecran.hauteur * 0.5f, ecran.position);
		if (!son.Charger(positionEcran, "donnees/sons/ecran.wav")) {
			logger.Warn("[VR08] Son placé indisponible : la scène continue sans son.");
		}
	}

	while (running && window.IsOpen()) {
		events.PollEvents();
		if (!running) {
			break;
		}

		nkxr::NkXrEvent xev;
		while (xrSession->PollEvent(xev)) {
			if (xev.type != nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED) {
				continue;
			}
			switch (xev.state) {
				case nkxr::NkXrSessionState::NK_XR_STATE_READY:
					sessionRunning = xrSession->Begin();
					break;
				case nkxr::NkXrSessionState::NK_XR_STATE_STOPPING:
					xrSession->End();
					sessionRunning = false;
					break;
				case nkxr::NkXrSessionState::NK_XR_STATE_EXITING:
					running = false;
					break;
				default:
					break;
			}
		}
		if (!running || !sessionRunning) {
			NkChrono::SleepMilliseconds(5);
			continue;
		}

		if (pendingResize) {
			pendingResize = false;
			W = pendingW;
			H = pendingH;
			rMain->OnResize(W, H);
			if (!xrBound) {
				eyeW = W / 2;
				eyeH = H;
				for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
					eyeTargets[e]->Resize(eyeW, eyeH);
					rEye[e]->SetRenderSizeOverride(eyeW, eyeH);
					rEye[e]->SetFinalColorTarget(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()));
					xrSession->DestroySwapchain(eyeSwapchains[e]);

					nkxr::NkXrSwapchainDesc scDesc;
					scDesc.width = eyeW;
					scDesc.height = eyeH;
					scDesc.imageCount = 1;
					scDesc.eye = nkxr::NkXrEye(e);
					eyeSwapchains[e] = xrSession->CreateSwapchain(scDesc);
					eyeSwapchains[e]->SetImageNative(0, uint64(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()).id));
				}
			}
		}

		nkxr::NkXrFrameState frameState;
		if (!xrSession->WaitFrame(frameState)) {
			continue;
		}

		cadence.DemarrerImage();
		xrSession->BeginFrame();
		++frameIdx;

		xrSession->SyncActions();
		nkxr::NkXrActionStateBool selectState;
		xrSession->GetActionStateBool(act.select, selectState);
		if (selectState.changed && selectState.current) {
			xrSession->ApplyHaptic(act.haptic, 0.7f, 0.06f);
		}

		nkxr::NkXrView views[nkxr::NK_XR_EYE_COUNT];
		const bool haveViews = xrSession->LocateViews(stageSpace, frameState.predictedDisplayTime, views);

		// Journalisation unique des 4 angles de FOV et de l'écart interpupillaire (IPD)
		{
			static bool viewsJournalisees = false;
			if (haveViews && !viewsJournalisees) {
				viewsJournalisees = true;
				for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
					logger.Infof("[VR08] Oeil %u : fov gauche %.2f droite %.2f haut %.2f bas %.2f (deg) | pos %.4f %.4f %.4f\n",
								 e,
								 views[e].fov.angleLeft * 180.f / math::NK_PI_F,
								 views[e].fov.angleRight * 180.f / math::NK_PI_F,
								 views[e].fov.angleUp * 180.f / math::NK_PI_F,
								 views[e].fov.angleDown * 180.f / math::NK_PI_F,
								 views[e].position.x, views[e].position.y, views[e].position.z);
				}
				const math::NkVec3f d = views[1].position - views[0].position;
				const float32 ipdMm = 1000.f * math::NkSqrt(d.x * d.x + d.y * d.y + d.z * d.z);
				logger.Infof("[VR08] Espace: STAGE | Ecart interpupillaire (IPD) : %.1f mm\n", ipdMm);
			}
		}

		float32 locoDt = float32(locoChrono.Reset().seconds);
		if (locoDt < 0.f || locoDt > 0.25f) {
			locoDt = 1.f / 36.f;
		}

		// visée, saisie des meubles, téléportation, assise.
		if (haveViews) {
			interaction.MettreAJour(piece, xrSession, stageSpace,
									frameState.predictedDisplayTime, views[0], worldOffset, locoDt);

			// Les oreilles suivent la tête (tracking plus viewerOffset).
			son.MettreAJour(views[0].position + worldOffset,
							nkxr::NkXrForward(views[0].orientation),
							nkxr::NkXrUp(views[0].orientation));
		}

		// Les visées sont recalculées seulement si un meuble a bougé ; le
		// panneau n'est reconstruit que si un chiffre change.
		piece.MettreAJourVisibilite();
		panneau.MettreAJour(piece.Dispo().nom.CStr(), piece.Visi().places,
							piece.Visi().placesQuiVoient);

		nkxr::NkXrPose aimPose;
		const bool haveHand = xrSession->LocateActionPose(act.aim, stageSpace, frameState.predictedDisplayTime, aimPose);

		const float32 animTime = float32(frameIdx) / 72.f;

		if (frameState.shouldRender && haveViews && rMain->BeginFrame()) {
			NkICommandBuffer *cmd = rMain->GetCmd();

			for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
				uint32 imageIndex = 0;
				eyeSwapchains[e]->AcquireImage(imageIndex);

				NkRenderer *r = rEye[e];
				NkRender3D *r3d = r->GetRender3D();
				r->FlushGraphRebuilds();
				r3d->ResetFrame();
				if (auto *mc = r->GetMaterialCollection()) {
					mc->Upload();
				}

				NkSceneContext sctx;
				sctx.camera = CameraFromXrView(views[e], worldOffset);
				sctx.time = animTime;

				NkLightDesc sun;
				sun.type = NkLightType::NK_DIRECTIONAL;
				sun.direction = { -0.3f, -1.f, -0.4f };
				sun.color = { 1.f, 0.96f, 0.90f };
				sun.intensity = 2.8f;
				sun.castShadow = xrShadowOn;
				sun.shadowStatic = false;
				sctx.lights.PushBack(sun);

				// Lumière d'appoint : sans elle, le mur de la porte et le mur droit
				// restent noirs (aucune lumière ambiante dans le moteur).
				// Pas d'ombre : simple remplissage.
				NkLightDesc appoint;
				appoint.type = NkLightType::NK_DIRECTIONAL;
				appoint.direction = { 0.4f, -0.5f, 0.3f };
				appoint.color = { 0.85f, 0.88f, 1.f };
				appoint.intensity = 0.9f;
				appoint.castShadow = false;
				sctx.lights.PushBack(appoint);

				r3d->BeginScene(sctx);
				piece.Submit(r3d, r->GetMeshSystem(), e);
				panneau.Submit(r3d, r->GetMeshSystem(), e);
				interaction.SoumettreIndicateurs(r3d, r->GetMeshSystem(), worldOffset);

				if (haveHand) {
					NkDrawCall3D dc;
					dc.mesh = r->GetMeshSystem()->GetCube();
					const NkVec3f handPos = aimPose.position + worldOffset;
					dc.transform = NkMat4f::Translate(handPos) * aimPose.orientation.ToMat4() *
								   NkMat4f::Scale({ 0.04f, 0.04f, 0.15f });
					dc.aabb = { { handPos.x - 0.2f, handPos.y - 0.2f, handPos.z - 0.2f },
								{ handPos.x + 0.2f, handPos.y + 0.2f, handPos.z + 0.2f } };
					dc.tint = selectState.current ? NkVec3f{ 1.f, 0.3f, 0.2f } : NkVec3f{ 0.2f, 0.85f, 1.f };
					dc.metallic = 0.f;
					dc.roughness = 0.4f;
					dc.castShadow = false;
					r3d->Submit(dc);
				}

				if (auto *graph = r->GetRenderGraph()) {
					graph->Execute(cmd);
				}

				eyeSwapchains[e]->ReleaseImage();
			}

			NkOverlayRenderer *overlay = rMain->GetOverlay();
			NkRender2D *r2d = rMain->GetRender2D();
			if (overlay && r2d) {
				overlay->BeginOverlay(cmd, W, H);
				const bool flipY = (devInfo.api == NkGraphicsApi::NK_GFX_API_OPENGL);
				const NkRectF uvRect = flipY ? NkRectF{ 0.f, 1.f, 1.f, -1.f } : NkRectF{ 0.f, 0.f, 1.f, 1.f };

				if (spectatorView) {
					const float32 srcAspect = float32(eyeW) / float32(eyeH > 0u ? eyeH : 1u);
					const float32 dstAspect = float32(W) / float32(H > 0u ? H : 1u);
					NkRectF dst{ 0.f, 0.f, float32(W), float32(H) };
					if (srcAspect > dstAspect) {
						dst.height = float32(W) / srcAspect;
						dst.y = (float32(H) - dst.height) * 0.5f;
					}
					else {
						dst.width = float32(H) * srcAspect;
						dst.x = (float32(W) - dst.width) * 0.5f;
					}
					r2d->DrawImage(eyeTargets[0]->GetColorResult(), dst, uvRect);
				}
				else {
					r2d->DrawImage(eyeTargets[0]->GetColorResult(), { 0.f, 0.f, float32(W) * 0.5f, float32(H) }, uvRect);
					r2d->DrawImage(eyeTargets[1]->GetColorResult(),
								{ float32(W) * 0.5f, 0.f, float32(W) * 0.5f, float32(H) }, uvRect);
					r2d->FillRect({ float32(W) * 0.5f - 1.f, 0.f, 2.f, float32(H) }, { 0.f, 0.f, 0.f, 1.f });
				}
				overlay->DrawText({ 12.f, 20.f }, "VR-08 : Salle de reunion (Jalon 3 : son place, s'asseoir)");
				overlay->DrawText({ 12.f, 40.f }, "Clic droit = saisir/poser | IJKL = tourner | Fleche haut = teleportation | Clic gauche sur une chaise = s'asseoir | Tab = se lever");
				overlay->EndOverlay();
			}

			rMain->Present();
			rMain->EndFrame();

			#ifdef NK_RHI_VK_ENABLED
				if (xrBound) {
					auto *vkDevice = static_cast<NkVulkanDevice *>(device);
					const uint64 imageLeft = uint64(uintptr_t(
						vkDevice->GetVkImage(rMain->GetTextures()->GetRHIHandle(eyeTargets[0]->GetColorResult()).id)));
					const uint64 imageRight = uint64(uintptr_t(
						vkDevice->GetVkImage(rMain->GetTextures()->GetRHIHandle(eyeTargets[1]->GetColorResult()).id)));
					const uint64 depthLeft = uint64(uintptr_t(
						vkDevice->GetVkImage(rMain->GetTextures()->GetRHIHandle(eyeTargets[0]->GetDepthResult()).id)));
					const uint64 depthRight = uint64(uintptr_t(
						vkDevice->GetVkImage(rMain->GetTextures()->GetRHIHandle(eyeTargets[1]->GetDepthResult()).id)));
					xrSession->SubmitEyes(views, imageLeft, imageRight, eyeW, eyeH, depthLeft, depthRight, 0.05f, 200.f);
				}
			#endif
		}

		nkxr::NkXrLayerProjection projLayer;
		projLayer.space = nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE;
		for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
			projLayer.views[e].pose.position = views[e].position;
			projLayer.views[e].pose.orientation = views[e].orientation;
			projLayer.views[e].fov = views[e].fov;
			projLayer.views[e].swapchain = eyeSwapchains[e];
			projLayer.views[e].imageIndex = eyeSwapchains[e]->GetLastReleasedIndex();
		}
		nkxr::NkXrFrameEndInfo endInfo;
		endInfo.displayTime = frameState.predictedDisplayTime;
		endInfo.projection = haveViews ? &projLayer : nullptr;
		xrSession->EndFrame(endInfo);

		if (!frameState.shouldRender) {
			NkChrono::SleepMilliseconds(4);
		}

		if (xrBound && xrHalfRate && frameState.predictedDisplayPeriod > 0) {
			const float64 targetSeconds = 2.0 * float64(frameState.predictedDisplayPeriod) * 1e-9;
			const float64 elapsedSeconds = frameLimiter.Elapsed().seconds;
			if (elapsedSeconds < targetSeconds) {
				NkChrono::SleepNanoseconds(int64((targetSeconds - elapsedSeconds) * 1e9));
			}
			(void)frameLimiter.Reset();
		}

		cadence.TerminerImage(xrSession);

		// Crochets d'agent (captures stéréo S1)
		if (shotFrame != 0 && frameIdx == shotFrame) {
			device->WaitIdle();
			char path[256];
			snprintf(path, sizeof(path), "%s_L.png", shotPrefix);
			const bool okL = eyeTargets[0]->Capture(path);
			snprintf(path, sizeof(path), "%s_R.png", shotPrefix);
			const bool okR = eyeTargets[1]->Capture(path);
			logger.Infof("[VR08] NK_XR_SHOT frame %llu -> %s_{L,R}.png (%s/%s)\n",
						 (unsigned long long)frameIdx, shotPrefix, okL ? "ok" : "ECHEC", okR ? "ok" : "ECHEC");
		}
		if (exitFrame != 0 && frameIdx == exitFrame) {
			xrSession->RequestExit();
		}
	}

	// 7) Fermeture propre 
	son.Arreter();
	panneau.Liberer(meshesPanneau);
	device->WaitIdle();
	for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
		if (eyeSwapchains[e] != nullptr) {
			xrSession->DestroySwapchain(eyeSwapchains[e]);
		}
		NkRenderer::Destroy(rEye[e]);
		rMain->DestroyOffscreen(eyeTargets[e]);
	}
	nkxr::NkXrSession::Destroy(xrSession);
	NkRenderer::Destroy(rMain);
	NkDeviceFactory::Destroy(device);
	window.Close();
	logger.Info("[VR08] Terminé proprement.");
	return 0;
}