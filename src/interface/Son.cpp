#include "Son.h"

#include "NKLogger/NkLog.h"

namespace vr08 {

	using namespace nkentseu;
	using namespace nkentseu::audio;
	using namespace nkentseu::math;

	bool SonPiece::Charger(const NkVec3f &positionSource, const char *chemin) {
		Arreter();

		mEchantillon = AudioLoader::Load(chemin);
		if (!mEchantillon.IsValid()) {
			logger.Errorf("[VR08][Son] Chargement KO : %s\n", chemin);
			return false;
		}

		// Même fréquence que le fichier : évite un resampling inutile.
		AudioEngineConfig config;
		config.sampleRate = mEchantillon.sampleRate;
		config.channels = 2;
		config.bufferSize = 1024;
		config.enableHrtf = true;
		config.enableMasterLimiter = true;

		AudioEngine &moteur = AudioEngine::Instance();
		if (!moteur.IsInitialized() && !moteur.Initialize(config)) {
			logger.Error("[VR08][Son] Moteur audio KO (aucune sortie audio ?).\n");
			AudioLoader::Free(mEchantillon);
			mEchantillon = AudioSample{};
			return false;
		}

		// Dataset HRTF synthétique : pas de fichier à fournir.
		const bool hrtf = moteur.GenerateSyntheticHrtf(128, 36, 9);
		if (!hrtf) {
			logger.Warn("[VR08][Son] HRTF synthétique KO : spatialisation simple.\n");
		}

		VoiceParams params;
		params.volume = 0.55f;
		params.looping = true;
		params.bus = "Voice";
		params.source3d.positional = true;
		params.source3d.useHrtf = hrtf;
		params.source3d.minDistance = 1.0f;
		params.source3d.maxDistance = 25.0f;
		params.source3d.rolloffFactor = 1.0f;
		params.source3d.position[0] = positionSource.x;
		params.source3d.position[1] = positionSource.y;
		params.source3d.position[2] = positionSource.z;

		mVoix = moteur.Play(mEchantillon, params);
		if (!mVoix.IsValid()) {
			logger.Error("[VR08][Son] Play KO (pool de voix plein ?).\n");
			moteur.Shutdown();
			AudioLoader::Free(mEchantillon);
			mEchantillon = AudioSample{};
			return false;
		}

		// La source est fixe : devant l'écran, à hauteur de l'écran.
		moteur.SetSourcePositional(mVoix, true);
		moteur.SetSourcePosition(mVoix, positionSource.x, positionSource.y, positionSource.z);
		if (hrtf) {
			moteur.SetSourceHRTF(mVoix, true);
		}

		mPret = true;
		logger.Infof("[VR08][Son] %s : %.2f s, %d Hz, source (%.2f, %.2f, %.2f), HRTF %s.\n",
					 chemin, mEchantillon.GetDuration(), mEchantillon.sampleRate,
					 positionSource.x, positionSource.y, positionSource.z,
					 hrtf ? "active" : "inactive");
		return true;
	}

	void SonPiece::MettreAJour(const NkVec3f &positionTete,
							   const NkVec3f &avant,
							   const NkVec3f &haut) {
		if (!mPret) {
			return;
		}
		AudioEngine &moteur = AudioEngine::Instance();
		moteur.SetListenerPosition(positionTete.x, positionTete.y, positionTete.z);
		moteur.SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);
	}

	void SonPiece::Arreter() {
		if (!mPret) {
			return;
		}
		AudioEngine &moteur = AudioEngine::Instance();
		if (mVoix.IsValid()) {
			moteur.Stop(mVoix, 0.1f);
		}
		moteur.Shutdown();
		AudioLoader::Free(mEchantillon);
		mEchantillon = AudioSample{};
		mVoix = AudioHandle{};
		mPret = false;
		logger.Info("[VR08][Son] Arrêté.\n");
	}

} // namespace vr08
