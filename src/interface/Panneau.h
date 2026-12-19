#pragma once

// Module src/interface/ (panneau) : Maxence (VR-08)
//
// panneau lisible dans l'espace.
// Une plaque fine (cube aplati) porte du texte 3D extrude
// (NkTextRenderer::ExtrudeText3D). Le texte dit a la personne servie quoi
// faire et donne l'etat : nom de la disposition, nombre de places, places
// qui voient l'ecran.
//
// Le maillage d'une ligne n'est refait que quand son texte change.
// Le panneau est pose sur le mur du fond (Z = largeur), a droite de la porte,
// son centre a 1,55 m du sol, tourne vers le milieu de la salle (face -Z).

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKMath/NkVec.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

namespace nkentseu {
	namespace renderer {
		class NkRender3D;
		class NkMeshSystem;
	} // namespace renderer
} // namespace nkentseu

namespace vr08 {

	class Panneau {
		public:
			static constexpr nkentseu::uint32 kMaxLignes = 5u;

			// Prepare la police et la position du panneau. `texte` vient du
			// renderer principal (For2D : sous-systeme texte actif) ; les deux
			// maillages par ligne sont crees dans le MeshSystem de chaque oeil.
			bool Init(nkentseu::renderer::NkTextRenderer *texte,
					  nkentseu::renderer::NkMeshSystem *meshesOeil[2]);

			// Met a jour le contenu affiche. Ne refait un maillage que si le
			// texte d'une ligne change (nom de disposition ou chiffre).
			void MettreAJour(const char *nomDisposition,
							 nkentseu::uint32 places,
							 nkentseu::uint32 placesQuiVoient);

			// Soumet la plaque et les lignes de texte pour un oeil.
			void Submit(nkentseu::renderer::NkRender3D *r3d,
						nkentseu::renderer::NkMeshSystem *meshes,
						nkentseu::uint32 oeil) const;

			// Libere les maillages de texte dans les deux MeshSystem.
			void Liberer(nkentseu::renderer::NkMeshSystem *meshesOeil[2]);

			bool Pret() const { return mPret; }

			// Centre de la plaque dans la salle (metres).
			const nkentseu::math::NkVec3f &Centre() const { return mCentre; }
			nkentseu::float32 Largeur() const { return mLargeur; }
			nkentseu::float32 Hauteur() const { return mHauteur; }

		private:
			nkentseu::renderer::NkTextRenderer *mTexte = nullptr;
			nkentseu::renderer::NkMeshSystem *mMeshesOeil[2]{ nullptr, nullptr };
			nkentseu::renderer::NkFontHandle mPolice;
			bool mPret = false;

			// Plaque posee sur le mur du fond (Z = largeur), a droite de la porte.
			nkentseu::math::NkVec3f mCentre{ 2.75f, 1.55f, 6.90f };
			nkentseu::float32 mLargeur = 2.60f;
			nkentseu::float32 mHauteur = 1.20f;
			nkentseu::float32 mEpaisseur = 0.04f;

			// Une ligne : son texte, sa hauteur de base (Y salle), son echelle
			// d'extrusion et un maillage par oeil.
			nkentseu::NkString mTexteLigne[kMaxLignes];
			nkentseu::float32 mBaseLigne[kMaxLignes]{};
			nkentseu::float32 mEchelleLigne[kMaxLignes]{};
			nkentseu::renderer::NkMeshHandle mMeshLigne[kMaxLignes][2];
			nkentseu::uint32 mNbLignes = 0u;

			void ReconstruireLigne(nkentseu::uint32 ligne,
								   nkentseu::renderer::NkMeshSystem *meshesOeil[2]);
	};

} // namespace vr08
