#include "Piece.h"

#include "NKCollision/NkColSAT.h"
#include "NKCollision/NkColTests.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkAngle.h"
#include "NKMath/NkMat.h"
#include "NKTime/NkTime.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKSerialization/JSON/NkJSONReader.h"
#include "NKSerialization/NkArchive.h"

namespace vr08 {

	using namespace nkentseu;
	using namespace nkentseu::math;
	using namespace nkentseu::renderer;

	namespace {

		constexpr float32 kCotePorteModele = 1.088f;   // largeur du .glb
		constexpr float32 kHauteurPorteModele = 2.225f;
		constexpr float32 kCoteFenetreModele = 7.110f;
		constexpr float32 kHauteurFenetreModele = 1.753f;

		bool LireJSON(const char *chemin, NkArchive &out) {
			const NkString texte = NkFile::ReadAllText(chemin);
			if (texte.Empty()) {
				logger.Errorf("[VR08][Piece] Fichier illisible ou vide : %s\n", chemin);
				return false;
			}
			NkString erreur;
			if (!NkJSONReader::ReadArchive(texte.View(), out, &erreur)) {
				logger.Errorf("[VR08][Piece] JSON invalide dans %s : %s\n", chemin, erreur.CStr());
				return false;
			}
			return true;
		}

		bool LireFloat(const NkArchive &arc, const char *cle, float32 &valeur) {
			return arc.GetFloat32(cle, valeur);
		}

		NkVec3f Taille(float32 x, float32 y, float32 z) {
			return NkVec3f(x, y, z);
		}

		NkAABB Boite(const NkVec3f &centre, const NkVec3f &taille) {
			NkAABB b;
			b.min = { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f };
			b.max = { centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f };
			return b;
		}

		// Boîte simple : le cube du NkMeshSystem mesure 1 m et il est centré.
		void SoumettreBoite(NkRender3D *r3d, NkMeshSystem *meshes,
							const NkVec3f &centre, const NkVec3f &taille,
							const NkVec3f &tint, float32 rugosite, bool ombre) {
			NkDrawCall3D dc;
			dc.mesh = meshes->GetCube();
			dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
			dc.aabb = Boite(centre, taille);
			dc.tint = tint;
			dc.metallic = 0.f;
			dc.roughness = rugosite;
			dc.castShadow = ombre;
			r3d->Submit(dc);
		}

		void SoumettreMur(NkRender3D *r3d, NkMeshSystem *meshes,
						  float32 xMin, float32 xMax, float32 yMin, float32 yMax,
						  float32 zMin, float32 zMax) {
			const float32 lx = xMax - xMin;
			const float32 ly = yMax - yMin;
			const float32 lz = zMax - zMin;
			if (lx <= 1e-4f || ly <= 1e-4f || lz <= 1e-4f) {
				return;
			}
			const NkVec3f centre((xMin + xMax) * 0.5f, (yMin + yMax) * 0.5f, (zMin + zMax) * 0.5f);
			SoumettreBoite(r3d, meshes, centre, Taille(lx, ly, lz), NkVec3f{ 0.86f, 0.84f, 0.78f }, 0.9f, true);
		}

	} // namespace

	bool Piece::Charger(const char *cheminPiece,
						const char *cheminCatalogue,
						const char *cheminDisposition) {
		NkArchive racine;
		if (!LireJSON(cheminPiece, racine)) {
			return false;
		}

		NkArchive salle;
		if (!racine.GetObject("salle", salle)) {
			logger.Error("[VR08][Piece] Objet \"salle\" absent de piece.json\n");
			return false;
		}
		if (!LireFloat(salle, "longueur", mDimensions.longueur) ||
			!LireFloat(salle, "largeur", mDimensions.largeur) ||
			!LireFloat(salle, "hauteur", mDimensions.hauteur)) {
			logger.Error("[VR08][Piece] Cotes de la salle incomplètes dans piece.json\n");
			return false;
		}
		if (!LireFloat(salle, "epaisseur_mur", mDimensions.epaisseurMur)) {
			mDimensions.epaisseurMur = 0.10f;
		}

		NkArchive ouverture;
		if (racine.GetObject("porte", ouverture)) {
			LireFloat(ouverture, "position", mPorte.position);
			LireFloat(ouverture, "largeur", mPorte.largeur);
			LireFloat(ouverture, "hauteur", mPorte.hauteur);
			LireFloat(ouverture, "appui", mPorte.appui);
		}
		if (racine.GetObject("fenetre", ouverture)) {
			LireFloat(ouverture, "position", mFenetre.position);
			LireFloat(ouverture, "largeur", mFenetre.largeur);
			LireFloat(ouverture, "hauteur", mFenetre.hauteur);
			LireFloat(ouverture, "appui", mFenetre.appui);
		}
		if (racine.GetObject("ecran", ouverture)) {
			LireFloat(ouverture, "position", mEcran.position);
			LireFloat(ouverture, "largeur", mEcran.largeur);
			LireFloat(ouverture, "hauteur", mEcran.hauteur);
			LireFloat(ouverture, "appui", mEcran.appui);
		}

		NkArchive catalogue;
		if (!LireJSON(cheminCatalogue, catalogue)) {
			return false;
		}
		NkVector<NkArchive> lignes;
		if (!catalogue.GetObjectArray("modeles", lignes)) {
			logger.Error("[VR08][Piece] Tableau \"modeles\" absent de %s\n", cheminCatalogue);
			return false;
		}
		mModeles.Clear();
		for (nkentseu::uint32 i = 0; i < nkentseu::uint32(lignes.Size()); ++i) {
			ModeleMeuble modele;
			if (!lignes[i].GetString("type", modele.type) ||
				!lignes[i].GetString("fichier", modele.fichier)) {
				logger.Warn("[VR08][Piece] Modèle sans type ou sans fichier ignoré.\n");
				continue;
			}
			LireFloat(lignes[i], "largeur", modele.largeur);
			LireFloat(lignes[i], "profondeur", modele.profondeur);
			LireFloat(lignes[i], "hauteur", modele.hauteur);
			LireFloat(lignes[i], "r", modele.r);
			LireFloat(lignes[i], "g", modele.g);
			LireFloat(lignes[i], "b", modele.b);
			mModeles.PushBack(modele);
		}

		NkArchive dispo;
		if (!LireJSON(cheminDisposition, dispo)) {
			return false;
		}
		(void)dispo.GetString("nom", mDispo.nom);
		NkVector<NkArchive> places;
		if (!dispo.GetObjectArray("meubles", places)) {
			logger.Error("[VR08][Piece] Tableau \"meubles\" absent de %s\n", cheminDisposition);
			return false;
		}
		mDispo.meubles.Clear();
		for (nkentseu::uint32 i = 0; i < nkentseu::uint32(places.Size()); ++i) {
			Meuble meuble;
			if (!places[i].GetString("type", meuble.type)) {
				logger.Warn("[VR08][Piece] Meuble sans type ignoré.\n");
				continue;
			}
			LireFloat(places[i], "x", meuble.x);
			LireFloat(places[i], "z", meuble.z);
			LireFloat(places[i], "angle", meuble.angle);
			mDispo.meubles.PushBack(meuble);
		}

		logger.Infof("[VR08][Piece] Salle %.2f x %.2f x %.2f m | disposition \"%s\" : %u meuble(s) | %u modèle(s)\n",
					 mDimensions.longueur, mDimensions.largeur, mDimensions.hauteur,
					 mDispo.nom.CStr(), (unsigned)mDispo.meubles.Size(), (unsigned)mModeles.Size());
		mVisibiliteAJour = false;
		MettreAJourVisibilite();
		return true;
	}

	void Piece::MettreAJourVisibilite() {
		if (!mVisibiliteAJour) {
			RecalculerVisibilite();
			mVisibiliteAJour = true;
		}
	}

	// pour chaque chaise, un point oeil a hauteur d'une personne
	// assise et 5 points vises sur l'ecran (le centre et 4 points pres des
	// coins). Un rayon par couple oeil-point est lance contre tous les autres
	// meubles et contre une boite "tete" posee sur chaque autre chaise.
	// Une chaise voit l'ecran si au moins 3 des 5 points sont libres.
	void Piece::RecalculerVisibilite() {
		NkChrono chrono;
		(void)chrono.Reset();

		mVisibilite.voit.Clear();
		mVisibilite.places = 0u;
		mVisibilite.placesQuiVoient = 0u;
		mVisibilite.dureeMs = 0.f;

		const uint32 nbMeubles = uint32(mDispo.meubles.Size());
		if (mEcran.largeur <= 0.f || mEcran.hauteur <= 0.f) {
			for (uint32 i = 0; i < nbMeubles; ++i) {
				mVisibilite.voit.PushBack(1u);
			}
			return;
		}

		// 5 points de l'ecran : centre + 4 points a 10 % des coins.
		// L'ecran est sur le mur X = 0 (surface a x = 0,05 m), centre sur Z.
		const float32 xEcran = 0.05f;
		const float32 zCentre = NkClamp(mEcran.position, 0.f, mDimensions.largeur);
		const float32 demiL = NkClamp(mEcran.largeur * 0.5f, 0.f, mDimensions.largeur * 0.5f);
		const float32 yBas = NkClamp(mEcran.appui, 0.f, mDimensions.hauteur);
		const float32 yHaut = NkClamp(mEcran.appui + mEcran.hauteur, 0.f, mDimensions.hauteur);
		const float32 zBas = zCentre - 0.8f * demiL;
		const float32 zHaut = zCentre + 0.8f * demiL;
		const float32 yCoinsBas = yBas + 0.1f * (yHaut - yBas);
		const float32 yCoinsHaut = yBas + 0.9f * (yHaut - yBas);
		const NkVec3f points[5] = {
			{ xEcran, (yBas + yHaut) * 0.5f, zCentre },
			{ xEcran, yCoinsBas, zBas },
			{ xEcran, yCoinsHaut, zBas },
			{ xEcran, yCoinsBas, zHaut },
			{ xEcran, yCoinsHaut, zHaut },
		};

		// Boite "tete" d'une personne assise : de 1,20 - 0,12 = 1,08 m a 1,30 m.
		const float32 yTeteBas = kVisHauteurYeux - 0.12f;
		float32 yTeteHaut = kVisHautTete;
		if (yTeteHaut < yTeteBas + 0.05f) {
			yTeteHaut = yTeteBas + 0.05f;
		}
		const NkVec3f demiTete{ kVisDemiTete, (yTeteHaut - yTeteBas) * 0.5f, kVisDemiTete };

		for (uint32 i = 0; i < nbMeubles; ++i) {
			const Meuble &meuble = mDispo.meubles[i];
			const ModeleMeuble *modele = ModeleDe(meuble.type);
			if (modele == nullptr || !meuble.type.StartsWith("chaise")) {
				mVisibilite.voit.PushBack(1u);
				continue;
			}

			++mVisibilite.places;
			const NkVec3f oeil{ meuble.x, kVisHauteurYeux, meuble.z };
			uint32 libres = 0u;

			for (uint32 p = 0; p < 5u; ++p) {
				const NkVec3f vers = points[p] - oeil;
				const float32 dist = NkSqrt(vers.Dot(vers));
				if (dist < 1e-3f) {
					++libres;
					continue;
				}
				collision::NkRay3D rayon;
				rayon.origin = oeil;
				rayon.dir = vers * (1.f / dist);
				// maxT = distance jusqu'a l'ecran, moins une petite marge.
				rayon.maxT = dist - 0.02f;

				bool bloque = false;
				for (uint32 j = 0; j < nbMeubles && !bloque; ++j) {
					if (j == i) {
						continue; // ignorer sa propre chaise
					}
					const Meuble &autre = mDispo.meubles[j];
					const ModeleMeuble *modeleAutre = ModeleDe(autre.type);
					if (modeleAutre == nullptr) {
						continue;
					}
					// 1) Le meuble lui-meme (OBB 3D : centre a mi-hauteur, dimension mesuree).
					{
						const NkVec3f centre{ autre.x, modeleAutre->hauteur * 0.5f, autre.z };
						const NkVec3f demi{ modeleAutre->largeur * 0.5f, modeleAutre->hauteur * 0.5f,
										   modeleAutre->profondeur * 0.5f };
						const NkQuatf rotation = NkQuatf::RotateY(NkAngle::FromDeg(autre.angle));
						collision::NkRayHit3D hit;
						if (collision::NkRayOBB3D(rayon, centre, demi, rotation, hit)) {
							bloque = true;
							break;
						}
					}
					// 2) La personne assise sur une autre chaise : sa tete cache l'ecran.
					if (autre.type.StartsWith("chaise")) {
						const NkVec3f centreTete{ autre.x, (yTeteBas + yTeteHaut) * 0.5f, autre.z };
						const NkVec3f mn = centreTete - demiTete;
						const NkVec3f mx = centreTete + demiTete;
						collision::NkRayHit3D hit;
						if (collision::NkRayAABB3D(rayon, mn, mx, hit)) {
							bloque = true;
						}
					}
				}
				if (!bloque) {
					++libres;
				}
			}

			const bool voit = (libres >= 3u);
			mVisibilite.voit.PushBack(voit ? 1u : 0u);
			if (voit) {
				++mVisibilite.placesQuiVoient;
			}
		}

		mVisibilite.dureeMs = float32(chrono.Elapsed().seconds * 1000.0);
		logger.Infof("[VR08][Piece] Visibilite : %u / %u place(s) voient l'ecran | %u meuble(s) | calcul %.2f ms "
					 "(yeux %.2f m, regle 3 points sur 5)\n",
					 (unsigned)mVisibilite.placesQuiVoient, (unsigned)mVisibilite.places,
					 (unsigned)nbMeubles, mVisibilite.dureeMs, kVisHauteurYeux);
		for (uint32 i = 0; i < nbMeubles; ++i) {
			if (mDispo.meubles[i].type.StartsWith("chaise") && mVisibilite.voit[i] == 0u) {
				logger.Infof("[VR08][Piece] Ne voit pas : meuble %u (%s) en (%.2f, %.2f) angle %.0f deg\n",
							 (unsigned)i, mDispo.meubles[i].type.CStr(),
							 mDispo.meubles[i].x, mDispo.meubles[i].z, mDispo.meubles[i].angle);
			}
		}
	}

	bool Piece::ChargerMaillages(NkRenderer *renderer, uint32 oeil) {
		if (renderer == nullptr || oeil >= 2u) {
			return false;
		}
		NkMeshSystem *meshes = renderer->GetMeshSystem();
		if (meshes == nullptr) {
			return false;
		}
		mMaillages[oeil].Clear();
		for (nkentseu::uint32 i = 0; i < nkentseu::uint32(mModeles.Size()); ++i) {
			MaillagePrepare prepare;
			prepare.mesh = meshes->Import(mModeles[i].fichier);
			if (!prepare.mesh.IsValid()) {
				logger.Warnf("[VR08][Piece] Import KO : %s (boîte de secours utilisée)\n",
							 mModeles[i].fichier.CStr());
			}
			mMaillages[oeil].PushBack(prepare);
		}
		mPorteMesh[oeil].mesh = meshes->Import(NkString("assets/models/Porte_bois.glb"));
		mFenetreMesh[oeil].mesh = meshes->Import(NkString("assets/models/Fenetre_alu.glb"));
		if (!mPorteMesh[oeil].mesh.IsValid() || !mFenetreMesh[oeil].mesh.IsValid()) {
			logger.Warn("[VR08][Piece] Import porte/fenêtre KO (boîtes de secours utilisées).\n");
		}
		return true;
	}

	int Piece::IndexModele(const NkString &type) const {
		for (nkentseu::uint32 i = 0; i < nkentseu::uint32(mModeles.Size()); ++i) {
			if (mModeles[i].type == type) {
				return int(i);
			}
		}
		return -1;
	}

	const ModeleMeuble *Piece::ModeleDe(const NkString &type) const {
		const int index = IndexModele(type);
		if (index < 0) {
			return nullptr;
		}
		return &mModeles[uint32(index)];
	}

	bool Piece::PositionLibre(uint32 index, float32 x, float32 z, float32 angle) const {
		if (index >= uint32(mDispo.meubles.Size())) {
			return false;
		}
		const Meuble &meuble = mDispo.meubles[index];
		const ModeleMeuble *modele = ModeleDe(meuble.type);
		if (modele == nullptr) {
			return false;
		}

		// Boîte alignée qui contient le meuble tourné : refus si elle sort de la
		// salle. Les murs ferment la salle sur les quatre côtés.
		const float32 rad = angle * NK_PI_F / 180.f;
		const float32 c = NkAbs(NkCos(rad));
		const float32 s = NkAbs(NkSin(rad));
		const float32 demiX = c * modele->largeur * 0.5f + s * modele->profondeur * 0.5f;
		const float32 demiZ = s * modele->largeur * 0.5f + c * modele->profondeur * 0.5f;
		if (x - demiX < 0.f || x + demiX > mDimensions.longueur ||
			z - demiZ < 0.f || z + demiZ > mDimensions.largeur) {
			return false;
		}

		// Chevauchement avec un autre meuble, vu de dessus (SAT OBB 2D).
		for (uint32 i = 0; i < uint32(mDispo.meubles.Size()); ++i) {
			if (i == index) {
				continue;
			}
			const Meuble &autre = mDispo.meubles[i];
			const ModeleMeuble *modeleAutre = ModeleDe(autre.type);
			if (modeleAutre == nullptr) {
				continue;
			}
			collision::NkManifold2D contact;
			const bool touche = NkOBB2DvsOBB2D(
				NkVec2f{ x, z },
				NkVec2f{ modele->largeur * 0.5f, modele->profondeur * 0.5f }, rad,
				NkVec2f{ autre.x, autre.z },
				NkVec2f{ modeleAutre->largeur * 0.5f, modeleAutre->profondeur * 0.5f },
				autre.angle * NK_PI_F / 180.f, contact);
			// Tolérance de 2 cm : les meubles du U se touchent bord à bord.
			if (touche && contact.points[0].depth > 0.02f) {
				return false;
			}
		}
		return true;
	}

	bool Piece::PointLibre(float32 x, float32 z, float32 rayon) const {
		if (x - rayon < 0.f || x + rayon > mDimensions.longueur ||
			z - rayon < 0.f || z + rayon > mDimensions.largeur) {
			return false;
		}
		for (uint32 i = 0; i < uint32(mDispo.meubles.Size()); ++i) {
			const Meuble &meuble = mDispo.meubles[i];
			const ModeleMeuble *modele = ModeleDe(meuble.type);
			if (modele == nullptr) {
				continue;
			}
			collision::NkManifold2D contact;
			if (NkOBB2DvsCircle(NkVec2f{ meuble.x, meuble.z },
								NkVec2f{ modele->largeur * 0.5f, modele->profondeur * 0.5f },
								meuble.angle * NK_PI_F / 180.f,
								NkVec2f{ x, z }, rayon, contact)) {
				return false;
			}
		}
		return true;
	}

	bool Piece::DeplacerMeuble(uint32 index, float32 x, float32 z, float32 angle) {
		if (index >= nkentseu::uint32(mDispo.meubles.Size())) {
			return false;
		}
		Meuble &m = mDispo.meubles[index];
		if (m.x != x || m.z != z || m.angle != angle) {
			mVisibiliteAJour = false;
		}
		m.x = x;
		m.z = z;
		m.angle = angle;
		return true;
	}

	void Piece::Submit(NkRender3D *r3d, NkMeshSystem *meshes, uint32 oeil) const {
		if (r3d == nullptr || meshes == nullptr || oeil >= 2u) {
			return;
		}

		const float32 L = mDimensions.longueur;
		const float32 W = mDimensions.largeur;
		const float32 H = mDimensions.hauteur;
		const float32 e = mDimensions.epaisseurMur;

		// 1) Sol, de x = 0..L et z = 0..W ; le dessus est à y = 0.
		SoumettreBoite(r3d, meshes,
					   NkVec3f(L * 0.5f, -0.05f, W * 0.5f), Taille(L, 0.10f, W),
					   NkVec3f{ 0.72f, 0.70f, 0.66f }, 0.85f, true);

		// 2) Murs latéraux pleins.
		SoumettreMur(r3d, meshes, -e, 0.f, 0.f, H, 0.f, W);
		SoumettreMur(r3d, meshes, L, L + e, 0.f, H, 0.f, W);

		// 3) Mur avant (z = 0), découpé autour de la fenêtre.
		//    La fenêtre fait face à la porte du mur du fond.
		if (mFenetre.largeur > 0.f && mFenetre.hauteur > 0.f) {
			const float32 cx = NkClamp(mFenetre.position, 0.f, L);
			const float32 hw = NkClamp(mFenetre.largeur * 0.5f, 0.f, L * 0.5f);
			const float32 y0 = NkClamp(mFenetre.appui, 0.f, H);
			const float32 y1 = NkClamp(mFenetre.appui + mFenetre.hauteur, 0.f, H);
			SoumettreMur(r3d, meshes, 0.f, cx - hw, 0.f, H, -e, 0.f);
			SoumettreMur(r3d, meshes, cx + hw, L, 0.f, H, -e, 0.f);
			SoumettreMur(r3d, meshes, cx - hw, cx + hw, 0.f, y0, -e, 0.f);
			SoumettreMur(r3d, meshes, cx - hw, cx + hw, y1, H, -e, 0.f);

			// Fenêtre posée dans l'ouverture.
			const MaillagePrepare &fenetre = mFenetreMesh[oeil];
			if (fenetre.mesh.IsValid()) {
				NkDrawCall3D dc;
				dc.mesh = fenetre.mesh;
				const float32 sx = mFenetre.largeur / kCoteFenetreModele;
				const float32 sy = mFenetre.hauteur / kHauteurFenetreModele;
				// Le modèle est éclairé dos tourné vers -Z : sur ce mur il reste
				// dans son sens d'origine, comme sur l'ancien mur du fond.
				dc.transform = NkMat4f::Translate({ cx, y0, 0.05f }) *
							   NkMat4f::Scale(Taille(sx, sy, 1.f));
				dc.aabb = Boite({ cx, y0 + mFenetre.hauteur * 0.5f, 0.05f },
								Taille(mFenetre.largeur, mFenetre.hauteur, 0.10f));
				dc.tint = { 0.90f, 0.93f, 0.96f };
				dc.metallic = 0.f;
				dc.roughness = 0.25f;
				dc.castShadow = false;
				r3d->Submit(dc);
			}
		}
		else {
			SoumettreMur(r3d, meshes, 0.f, L, 0.f, H, -e, 0.f);
		}

		// 4) Mur du fond (z = largeur), découpé autour de la porte.
		//    La porte fait face à la fenêtre du mur avant.
		if (mPorte.largeur > 0.f && mPorte.hauteur > 0.f) {
			const float32 cx = NkClamp(mPorte.position, 0.f, L);
			const float32 hw = NkClamp(mPorte.largeur * 0.5f, 0.f, L * 0.5f);
			const float32 h = NkClamp(mPorte.appui + mPorte.hauteur, 0.f, H);
			SoumettreMur(r3d, meshes, 0.f, cx - hw, 0.f, H, W, W + e);
			SoumettreMur(r3d, meshes, cx + hw, L, 0.f, H, W, W + e);
			SoumettreMur(r3d, meshes, cx - hw, cx + hw, h, H, W, W + e);

			const MaillagePrepare &porte = mPorteMesh[oeil];
			if (porte.mesh.IsValid()) {
				NkDrawCall3D dc;
				dc.mesh = porte.mesh;
				const float32 sx = mPorte.largeur / kCotePorteModele;
				const float32 sy = mPorte.hauteur / kHauteurPorteModele;
				// L'avant du modèle regarde -Z : la porte regarde donc dans la salle.
				dc.transform = NkMat4f::Translate({ cx, mPorte.appui, W - 0.04f }) *
							   NkMat4f::Scale(Taille(sx, sy, 1.f));
				dc.aabb = Boite({ cx, mPorte.appui + mPorte.hauteur * 0.5f, W - 0.04f },
								Taille(mPorte.largeur, mPorte.hauteur, 0.15f));
				dc.tint = { 0.52f, 0.36f, 0.20f };
				dc.metallic = 0.f;
				dc.roughness = 0.6f;
				r3d->Submit(dc);
			}
		}
		else {
			SoumettreMur(r3d, meshes, 0.f, L, 0.f, H, W, W + e);
		}

		// 5) Écran (tableau blanc) posé sur le mur court x = 0, le plus proche de
		//    la porte. Position = centre sur Z, largeur le long de Z, il regarde +X.
		if (mEcran.largeur > 0.f && mEcran.hauteur > 0.f) {
			const NkVec3f centre(0.03f,
								 NkClamp(mEcran.appui + mEcran.hauteur * 0.5f, 0.f, H),
								 NkClamp(mEcran.position, 0.f, W));
			SoumettreBoite(r3d, meshes, centre,
						   Taille(0.05f, mEcran.hauteur, mEcran.largeur),
						   NkVec3f{ 0.96f, 0.97f, 0.98f }, 0.35f, false);
		}

		// 6) Les meubles de la disposition courante.
		if (!mMeublesVisibles) {
			return;
		}
		for (nkentseu::uint32 i = 0; i < nkentseu::uint32(mDispo.meubles.Size()); ++i) {
			const Meuble &meuble = mDispo.meubles[i];
			const int indexModele = IndexModele(meuble.type);
			if (indexModele < 0) {
				logger.Warnf("[VR08][Piece] Type inconnu : %s\n", meuble.type.CStr());
				continue;
			}
			const ModeleMeuble &modele = mModeles[nkentseu::uint32(indexModele)];
			const NkMat4f pose = NkMat4f::Translate({ meuble.x, 0.f, meuble.z }) *
								 NkMat4f::RotationY(NkAngle::FromDeg(meuble.angle));

			// Surbrillance de l'interaction : jaune pour la cible du rayon,
			// orange pour le meuble tenu.
			NkVec3f teinte{ modele.r, modele.g, modele.b };
			if (mMeubleSaisi == int(i)) {
				teinte = { 1.f, 0.55f, 0.10f };
			}
			else if (mMeubleVise == int(i)) {
				teinte = { 1.f, 0.90f, 0.15f };
			}
			else if (meuble.type.StartsWith("chaise") &&
					 i < nkentseu::uint32(mVisibilite.voit.Size()) &&
					 mVisibilite.voit[i] == 0u) {
				// une chaise qui ne voit pas l'ecran passe en rouge.
				teinte = { 0.95f, 0.05f, 0.05f };
			}

			const float32 demi = NkSqrt(modele.largeur * modele.largeur +
										modele.profondeur * modele.profondeur) * 0.5f;
			const NkAABB boite = Boite({ meuble.x, modele.hauteur * 0.5f, meuble.z },
									   Taille(2.f * demi, modele.hauteur, 2.f * demi));

			const nkentseu::uint32 indexMaillage = nkentseu::uint32(indexModele);
			const MaillagePrepare *prepare = (indexMaillage < nkentseu::uint32(mMaillages[oeil].Size()))
											 ? &mMaillages[oeil][indexMaillage]
											 : nullptr;
			if (prepare != nullptr && prepare->mesh.IsValid()) {
				NkDrawCall3D dc;
				dc.mesh = prepare->mesh;
				dc.transform = pose;
				dc.aabb = boite;
				dc.tint = teinte;
				dc.metallic = 0.f;
				dc.roughness = 0.55f;
				r3d->Submit(dc);
			}
			else {
				SoumettreBoite(r3d, meshes,
							   NkVec3f(meuble.x, modele.hauteur * 0.5f, meuble.z),
							   Taille(modele.largeur, modele.hauteur, modele.profondeur),
							   teinte, 0.6f, true);
			}
		}
	}

} // namespace vr08
