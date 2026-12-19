#include "Panneau.h"

#include "NKLogger/NkLog.h"
#include "NKMath/NkAngle.h"
#include "NKMath/NkMat.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include <cstdio>
#include <cstring>

namespace vr08 {

	using namespace nkentseu;
	using namespace nkentseu::math;
	using namespace nkentseu::renderer;

	namespace {

		// Police chargee pour le texte extrude (Droid Sans, Apache 2.0).
		constexpr const char *kCheminPolice = "assets/fonts/DroidSans.ttf";
		constexpr float32 kTaillePolicePx = 32.f;
		// Profondeur d'extrusion du texte (metres) : tres faible, le texte est
		// pose dans l'espace, net dans les deux yeux.
		constexpr float32 kProfondeurTexte = 0.004f;
		// Marge horizontale entre le bord de la plaque et le debut du texte.
		constexpr float32 kMargeTexte = 0.12f;

		// Hauteurs de base des 5 lignes, depuis le haut de la plaque (metres),
		// et hauteur d'em de chaque ligne. Voir DECISIONS.md (lisibilite).
		struct StyleLigne {
			float32 depuisHaut;
			float32 em;
		};
		constexpr StyleLigne kStyles[5] = {
			{ 0.24f, 0.190f }, // titre (lettres ~13 cm de haut)
			{ 0.50f, 0.120f }, // nom de la disposition (~8 cm)
			{ 0.70f, 0.130f }, // nombre de places
			{ 0.90f, 0.130f }, // places qui voient l'ecran
			{ 1.08f, 0.120f }, // consigne
		};

		NkAABB Boite(const NkVec3f &centre, const NkVec3f &taille) {
			NkAABB b;
			b.min = { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f };
			b.max = { centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f };
			return b;
		}

	} // namespace

	bool Panneau::Init(NkTextRenderer *texte, NkMeshSystem *meshesOeil[2]) {
		mTexte = texte;
		mMeshesOeil[0] = (meshesOeil != nullptr) ? meshesOeil[0] : nullptr;
		mMeshesOeil[1] = (meshesOeil != nullptr) ? meshesOeil[1] : nullptr;
		mPret = false;
		for (uint32 i = 0; i < kMaxLignes; ++i) {
			mTexteLigne[i] = NkString();
			mMeshLigne[i][0] = NkMeshHandle{};
			mMeshLigne[i][1] = NkMeshHandle{};
		}
		mNbLignes = 0u;

		if (mTexte == nullptr || meshesOeil == nullptr || meshesOeil[0] == nullptr || meshesOeil[1] == nullptr) {
			logger.Warn("[VR08][Panneau] Texte indisponible : la plaque sera posee sans texte.\n");
			return false;
		}

		mPolice = mTexte->LoadFont(kCheminPolice, kTaillePolicePx, false);
		if (!mPolice.IsValid()) {
			logger.Warnf("[VR08][Panneau] Police %s introuvable : police par defaut.\n", kCheminPolice);
			mPolice = mTexte->GetDefaultFont();
		}
		if (!mPolice.IsValid()) {
			logger.Warn("[VR08][Panneau] Aucune police : la plaque sera posee sans texte.\n");
			return false;
		}

		// Position de la plaque : mur du fond (Z = largeur = 6,92 m), a droite
		// de la porte (centre porte a X = 1,10 m), centre a 1,55 m du sol.
		const float32 murFond = 6.92f;
		mCentre = NkVec3f{ 3.00f, 1.55f, murFond - mEpaisseur * 0.5f };
		mPret = true;
		logger.Infof("[VR08][Panneau] Plaque %.2f x %.2f m au centre (%.2f, %.2f, %.2f), face -Z, police %s (%.0f px).\n",
					 mLargeur, mHauteur, mCentre.x, mCentre.y, mCentre.z, kCheminPolice, kTaillePolicePx);
		return true;
	}

	void Panneau::ReconstruireLigne(uint32 ligne, NkMeshSystem *meshesOeil[2]) {
		if (mTexte == nullptr || !mPolice.IsValid() || ligne >= kMaxLignes) {
			return;
		}
		const float32 echelle = mEchelleLigne[ligne] / kTaillePolicePx;
		for (uint32 oeil = 0; oeil < 2u; ++oeil) {
			if (mMeshLigne[ligne][oeil].IsValid()) {
				meshesOeil[oeil]->Release(mMeshLigne[ligne][oeil]);
			}
			mMeshLigne[ligne][oeil] = NkMeshHandle{};

			// ExtrudeText3D (kits du 2026-12-03) genere les sommets des
			// triangles mais laisse le tableau d'indices vide : le maillage
			// retourne ne dessine rien. On relit donc ses sommets (copie CPU
			// du MeshSystem) et on recree le maillage avec les indices
			// sequentiels 0..N-1 : les sommets sont deja dans l'ordre des
			// triangles (6 sommets par face).
			NkMeshHandle brut = mTexte->ExtrudeText3D(
				mTexteLigne[ligne].CStr(), mPolice, echelle, kProfondeurTexte, meshesOeil[oeil]);
			if (!brut.IsValid()) {
				if (oeil == 0u) {
					logger.Warnf("[VR08][Panneau] Ligne %u : maillage texte invalide.\n", (unsigned)ligne);
				}
				continue;
			}

			const renderer::NkVertexLayout layout = renderer::NkVertexLayout::Default3D();
			const void *sommets = meshesOeil[oeil]->GetVertices(brut);
			const uint32 nbSommets = meshesOeil[oeil]->GetVertexCount(brut);
			const uint32 pas = meshesOeil[oeil]->GetVertexStride(brut);
			if (sommets != nullptr && nbSommets >= 3u && pas >= sizeof(renderer::NkVertex3D)) {
				NkVector<uint8> copie;
				copie.Resize(nbSommets * pas);
				memcpy(copie.Data(), sommets, nbSommets * pas);

				NkVector<uint32> indices;
				indices.Resize(nbSommets);
				NkAABB bornes;
				bornes.min = { 1e30f, 1e30f, 1e30f };
				bornes.max = { -1e30f, -1e30f, -1e30f };
				for (uint32 i = 0; i < nbSommets; ++i) {
					indices[i] = i;
					renderer::NkVertex3D v;
					memcpy(&v, copie.Data() + i * pas, sizeof(renderer::NkVertex3D));
					bornes.min.x = (v.pos.x < bornes.min.x) ? v.pos.x : bornes.min.x;
					bornes.min.y = (v.pos.y < bornes.min.y) ? v.pos.y : bornes.min.y;
					bornes.min.z = (v.pos.z < bornes.min.z) ? v.pos.z : bornes.min.z;
					bornes.max.x = (v.pos.x > bornes.max.x) ? v.pos.x : bornes.max.x;
					bornes.max.y = (v.pos.y > bornes.max.y) ? v.pos.y : bornes.max.y;
					bornes.max.z = (v.pos.z > bornes.max.z) ? v.pos.z : bornes.max.z;
				}

				// Les contours de la police sont en Y vers le bas : le texte
				// sortait inverse haut-bas. On miroite Y autour du centre de
				// la ligne, puis on echange 2 sommets de chaque triangle pour
				// garder le sens des faces.
				const float32 sommeY = bornes.min.y + bornes.max.y;
				for (uint32 i = 0; i < nbSommets; ++i) {
					uint8 *p = copie.Data() + i * pas;
					renderer::NkVertex3D v;
					memcpy(&v, p, sizeof(renderer::NkVertex3D));
					v.pos.y = sommeY - v.pos.y;
					memcpy(p, &v, sizeof(renderer::NkVertex3D));
				}
				for (uint32 t = 0; t + 2 < nbSommets; t += 3) {
					uint8 *a = copie.Data() + (t + 1u) * pas;
					uint8 *b = copie.Data() + (t + 2u) * pas;
					NkVector<uint8> tmp;
					tmp.Resize(pas);
					memcpy(tmp.Data(), a, pas);
					memcpy(a, b, pas);
					memcpy(b, tmp.Data(), pas);
				}

				NkMeshDesc desc = NkMeshDesc::Simple(layout, copie.Data(), nbSommets,
													 indices.Data(), nbSommets);
				desc.debugName = mTexteLigne[ligne];
				desc.bounds = bornes;
				mMeshLigne[ligne][oeil] = meshesOeil[oeil]->Create(desc);

				if (oeil == 0u) {
					logger.Infof("[VR08][Panneau] Ligne %u : \"%s\" echelle %.5f, %u sommets, largeur %.2f m, hauteur %.2f m\n",
								 (unsigned)ligne, mTexteLigne[ligne].CStr(), echelle, (unsigned)nbSommets,
								 bornes.max.x - bornes.min.x, bornes.max.y - bornes.min.y);
				}
			}
			else if (oeil == 0u) {
				logger.Warnf("[VR08][Panneau] Ligne %u : aucun sommet lisible.\n", (unsigned)ligne);
			}
			meshesOeil[oeil]->Release(brut);
		}
	}

	void Panneau::MettreAJour(const char *nomDisposition, uint32 places, uint32 placesQuiVoient) {
		if (!mPret) {
			return;
		}

		char titre[64];
		char ligneDispo[128];
		char lignePlaces[64];
		char ligneVoi[96];
		snprintf(titre, sizeof(titre), "Salle de reunion E103");
		snprintf(ligneDispo, sizeof(ligneDispo), "Disposition : %.56s",
				 (nomDisposition != nullptr) ? nomDisposition : "");
		snprintf(lignePlaces, sizeof(lignePlaces), "Places : %u", (unsigned)places);
		snprintf(ligneVoi, sizeof(ligneVoi), "Places qui voient l'ecran : %u sur %u",
				 (unsigned)placesQuiVoient, (unsigned)places);
		const char *lignes[5] = {
			titre,
			ligneDispo,
			lignePlaces,
			ligneVoi,
			"Visez une chaise et serrez pour la deplacer",
		};

		mNbLignes = kMaxLignes;
		const float32 hautPlaque = mCentre.y + mHauteur * 0.5f;
		for (uint32 i = 0; i < mNbLignes; ++i) {
			mBaseLigne[i] = hautPlaque - kStyles[i].depuisHaut;
			mEchelleLigne[i] = kStyles[i].em;
		}
		// Un maillage n'est refait que si le texte de la ligne change.
		for (uint32 i = 0; i < mNbLignes; ++i) {
			const NkString nouveau(lignes[i]);
			if (!(mTexteLigne[i] == nouveau)) {
				mTexteLigne[i] = nouveau;
				ReconstruireLigne(i, mMeshesOeil);
			}
		}
	}

	void Panneau::Submit(NkRender3D *r3d, NkMeshSystem *meshes, uint32 oeil) const {
		if (r3d == nullptr || meshes == nullptr || oeil >= 2u) {
			return;
		}

		// 1) Plaque fine : cube aplati (1 m, centre), posee sur le mur du fond.
		{
			NkDrawCall3D dc;
			dc.mesh = meshes->GetCube();
			dc.transform = NkMat4f::Translate(mCentre) * NkMat4f::Scale({ mLargeur, mHauteur, mEpaisseur });
			dc.aabb = Boite(mCentre, { mLargeur, mHauteur, mEpaisseur });
			dc.tint = { 0.10f, 0.17f, 0.30f }; // bleu foncé, contraste avec le texte clair
			dc.metallic = 0.f;
			dc.roughness = 0.6f;
			dc.castShadow = false;
			r3d->Submit(dc);
		}

		if (!mPret) {
			return;
		}

		// 2) Le texte est sur le plan local XY (X = lecture, Y = haut,
		//    Z = extrusion). La plaque regarde vers -Z : rotation de 180 deg
		//    autour de Y, puis texte devant la face (local +Z -> salle).
		const float32 largeurUtile = mLargeur - 2.f * kMargeTexte;
		const NkMat4f posePlaque = NkMat4f::Translate(mCentre) *
								   NkMat4f::RotationY(NkAngle::FromRad(NK_PI_F));

		for (uint32 i = 0; i < mNbLignes; ++i) {
			const NkMeshHandle mesh = mMeshLigne[i][oeil];
			if (!mesh.IsValid()) {
				continue;
			}
			NkDrawCall3D dc;
			dc.mesh = mesh;
			dc.transform = posePlaque *
						   NkMat4f::Translate({ -largeurUtile * 0.5f, mBaseLigne[i] - mCentre.y, 0.035f });
			const NkVec3f centreTexte(mCentre.x, mCentre.y, mCentre.z - 0.01f);
			dc.aabb = Boite(centreTexte, { mLargeur, mHauteur, 0.08f });
			dc.tint = { 1.f, 1.f, 1.f };
			dc.metallic = 0.f;
			dc.roughness = 0.9f;
			dc.castShadow = false;
			r3d->Submit(dc);
		}
	}

	void Panneau::Liberer(NkMeshSystem *meshesOeil[2]) {
		for (uint32 i = 0; i < kMaxLignes; ++i) {
			for (uint32 oeil = 0; oeil < 2u; ++oeil) {
				if (meshesOeil != nullptr && meshesOeil[oeil] != nullptr && mMeshLigne[i][oeil].IsValid()) {
					meshesOeil[oeil]->Release(mMeshLigne[i][oeil]);
				}
				mMeshLigne[i][oeil] = NkMeshHandle{};
			}
		}
		mPret = false;
	}

} // namespace vr08
