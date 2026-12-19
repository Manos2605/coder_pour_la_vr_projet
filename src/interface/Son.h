#pragma once

// Module src/interface/ (son) : Dimitry (VR-08)
//
// Fiche 3.3 : le son est placé dans la pièce, devant l'écran, et spatialisé
// avec NKAudio. Les oreilles du visiteur suivent la tête (pose de tracking
// plus le décalage de monde `viewerOffset`).
//
// Le module ne connaît ni la pièce ni NKXR : main.cpp lui donne la position
// de la source et, à chaque image, la position et l'orientation de la tête.

#include "NKCore/NkTypes.h"
#include "NKMath/NkVec.h"
#include "NKAudio/NkAudio.h"

namespace vr08 {

	class SonPiece {
		public:
			// Initialise le moteur audio, charge le fichier, le joue en boucle à
			// `positionSource` et active la spatialisation 3D (HRTF synthétique).
			// Retourne false si le fichier ou le moteur audio n'est pas disponible :
			// la scène continue alors sans son.
			bool Charger(const nkentseu::math::NkVec3f &positionSource, const char *chemin);

			// À appeler chaque image : donne la position et l'orientation de la
			// tête au moteur (avec viewerOffset déjà ajouté par l'appelant).
			void MettreAJour(const nkentseu::math::NkVec3f &positionTete,
							 const nkentseu::math::NkVec3f &avant,
							 const nkentseu::math::NkVec3f &haut);

			// Arrête la voix, libère l'échantillon et ferme le moteur audio.
			void Arreter();

			bool Pret() const { return mPret; }

		private:
			nkentseu::audio::AudioSample mEchantillon{};
			nkentseu::audio::AudioHandle mVoix{};
			bool mPret = false;
	};

} // namespace vr08
