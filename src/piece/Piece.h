#pragma once

// Module src/piece/ : Maxence (VR-08)
// La pièce aux cotes, les meubles chargés depuis des fichiers
// et la disposition courante.
//
// Repère commun (DECISIONS.md, S1) :
//   origine au sol dans le coin (0, 0) ;
//   +X vers la droite ;
//   +Y vers le haut ;
//   +Z vers le fond de la salle ;
//   unité : le mètre.
//   L'écran est sur le mur court x = 0 : une personne qui regarde l'écran
//   regarde vers -X.
//
// Le code du module est indépendant de la boucle XR : main.cpp appelle
// Charger(), ChargerMaillages() puis Submit() pour chaque œil.

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {
		class NkRender3D;
		class NkMeshSystem;
		class NkRenderer;
	} // namespace renderer
} // namespace nkentseu

namespace vr08 {

	// Cotes intérieures de la salle (mètres).
	struct PieceDimensions {
		nkentseu::float32 longueur = 0.0f;      // X, d'un mur court à l'autre
		nkentseu::float32 largeur = 0.0f;      // Z, du mur avant au mur du fond
		nkentseu::float32 hauteur = 0.0f;      // Y, sous plafond
		nkentseu::float32 epaisseurMur = 0.10f; // posée vers l'extérieur
	};

	// Ouverture ou équipement posé sur un mur.
	//  - porte   : position = centre sur X, sur le mur Z = largeur (mur du fond) ;
	//  - fenêtre : position = centre sur X, sur le mur Z = 0 (mur avant),
	//              donc face à la porte ;
	//  - écran   : position = centre sur Z, sur le mur X = 0 (mur court le plus
	//              proche de la porte) ; il regarde vers +X.
	struct Ouverture {
		nkentseu::float32 position = 0.0f; // mètre, le long du mur
		nkentseu::float32 largeur = 0.0f;
		nkentseu::float32 hauteur = 0.0f;
		nkentseu::float32 appui = 0.0f;    // hauteur du bas au-dessus du sol
	};

	// Un meuble de la disposition courante.
	struct Meuble {
		nkentseu::NkString type;
		nkentseu::float32 x = 0.0f;
		nkentseu::float32 z = 0.0f;
		nkentseu::float32 angle = 0.0f; // degrés autour de +Y
	};

	// Une ligne de donnees/meubles/catalogue.json.
	struct ModeleMeuble {
		nkentseu::NkString type;
		nkentseu::NkString fichier;
		nkentseu::float32 largeur = 0.0f;
		nkentseu::float32 profondeur = 0.0f;
		nkentseu::float32 hauteur = 0.0f;
		nkentseu::float32 r = 0.8f;
		nkentseu::float32 g = 0.8f;
		nkentseu::float32 b = 0.8f;
	};

	struct Disposition {
		nkentseu::NkString nom;
		nkentseu::NkVector<Meuble> meubles;
	};

	// resultat des visees des chaises vers l'ecran.
	// `voit[i]` vaut 1 si la chaise i voit l'ecran (au moins 3 des 5 points
	// vises sont libres), 0 sinon ; les meubles qui ne sont pas des chaises
	// valent 1. `places` compte les chaises, `placesQuiVoient` celles qui voient.
	struct Visibilite {
		nkentseu::NkVector<nkentseu::uint8> voit;
		nkentseu::uint32 places = 0u;
		nkentseu::uint32 placesQuiVoient = 0u;
		nkentseu::float32 dureeMs = 0.f;
	};

	// Hauteur des yeux d'une personne assise sur les chaises de la salle.
	// Valeur PROVISOIRE 1,20 m (1,70 m debout moins 0,50 m), commune a la vue
	// assise et aux visees. A remplacer par la moyenne mesuree (MESURES.md).
	constexpr nkentseu::float32 kVisHauteurYeux = 1.20f;
	// Haut de la tete d'une personne assise (provisoire : yeux + 0,10 m).
	constexpr nkentseu::float32 kVisHautTete = 1.30f;
	// Demi-largeur et demi-profondeur de la tete (boite obstacle sur chaque chaise).
	constexpr nkentseu::float32 kVisDemiTete = 0.10f;

	// Un maillage importé une seule fois par type et par œil.
	struct MaillagePrepare {
		nkentseu::renderer::NkMeshHandle mesh;
	};

	// la salle et ses meubles.
	class Piece {
		public:
			// Lit donnees/piece.json, le catalogue et la disposition (NKSerialization).
			bool Charger(const char *cheminPiece,
						 const char *cheminCatalogue,
						 const char *cheminDisposition);

			// Importe chaque maillage une seule fois par type pour un œil et
			// prépare les matériaux des sous-maillages. À appeler avec le
			// renderer de chaque œil (chaque renderer possède son MeshSystem).
			bool ChargerMaillages(nkentseu::renderer::NkRenderer *renderer, nkentseu::uint32 oeil);

			// Soumet le sol, les murs, la porte, la fenêtre, l'écran et les meubles
			// virtuel et la disposition courante.
			void Submit(nkentseu::renderer::NkRender3D *r3d,
						nkentseu::renderer::NkMeshSystem *meshes,
						nkentseu::uint32 oeil) const;

			// Fonction prévue pour 2.2 : l'interaction déplace un meuble par son index.
			bool DeplacerMeuble(nkentseu::uint32 index, nkentseu::float32 x,
								nkentseu::float32 z, nkentseu::float32 angle);

			// Accès pour la saisie et la téléportation
			// La liste des meubles et le catalogue restent la propriété de ce
			// module : l'interaction les lit, elle ne les modifie pas.
			nkentseu::uint32 NombreMeubles() const { return nkentseu::uint32(mDispo.meubles.Size()); }
			const Meuble &MeubleAt(nkentseu::uint32 index) const { return mDispo.meubles[index]; }
			const ModeleMeuble *ModeleDe(const nkentseu::NkString &type) const;

			// Vrai si le meuble `index` peut prendre cette pose : entièrement dans
			// la salle et sans chevauchement avec un autre meuble (vu de dessus).
			bool PositionLibre(nkentseu::uint32 index, nkentseu::float32 x,
							   nkentseu::float32 z, nkentseu::float32 angle) const;

			// Vrai si un visiteur de rayon `rayon` tient debout à (x, z).
			bool PointLibre(nkentseu::float32 x, nkentseu::float32 z,
							nkentseu::float32 rayon) const;

			// Surbrillance : -1 pour aucune. Visé = jaune, saisi = orange.
			void SetMeubleVise(int index) { mMeubleVise = index; }
			void SetMeubleSaisi(int index) { mMeubleSaisi = index; }

			void SetMeublesVisibles(bool visible) { mMeublesVisibles = visible; }

			const PieceDimensions &Dimensions() const { return mDimensions; }
			const Ouverture &Porte() const { return mPorte; }
			const Ouverture &Fenetre() const { return mFenetre; }
			const Ouverture &Ecran() const { return mEcran; }
			const Disposition &Dispo() const { return mDispo; }

			// Visees des chaises vers l'ecran.
			// Recalculees au chargement et apres chaque deplacement de meuble.
			void MettreAJourVisibilite();
			const Visibilite &Visi() const { return mVisibilite; }

		private:
			PieceDimensions mDimensions;
			Ouverture mPorte;
			Ouverture mFenetre;
			Ouverture mEcran;

			Disposition mDispo;
			nkentseu::NkVector<ModeleMeuble> mModeles;

			// Un jeu de maillages par œil : chaque renderer possède son MeshSystem.
			nkentseu::NkVector<MaillagePrepare> mMaillages[2];
			MaillagePrepare mPorteMesh[2];
			MaillagePrepare mFenetreMesh[2];

			bool mMeublesVisibles = true;
			int mMeubleVise = -1;
			int mMeubleSaisi = -1;

			Visibilite mVisibilite;
			bool mVisibiliteAJour = false;

			int IndexModele(const nkentseu::NkString &type) const;
			void RecalculerVisibilite();
	};

} // namespace vr08
