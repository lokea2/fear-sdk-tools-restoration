//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditPoly.h
//
//	PURPOSE	  : Defines the CEditPoly class.
//
//	CREATED	  : October 5 1996
//
//
//------------------------------------------------------------------

#ifndef __EDITPOLY_H__
	#define __EDITPOLY_H__


	// Includes....
	#include "basepoly.h"
	#include "editregion.h"
	#include "texturedplane.h"


	// Defines....
	class CRegionView;
	class CPrePoly;
	class CLTANode;
	class CLTAFile;


	class CEditPoly : public CBasePoly
	{
		public:



			enum	{ NUM_MAPPINGS	= 4 };
								CEditPoly();
								CEditPoly( CEditPoly *pCopyFrom );
								CEditPoly( CEditBrush *pBrush );
								~CEditPoly();
			void				Term();
			CTexturedPlane&			GetMapping(uint32 nMapping)
			{
				ASSERT(nMapping < NUM_MAPPINGS);
				return m_Mappings[nMapping];
			}

			char*					GetMaterial() const			{ return m_pMaterial; }
			char*					GetOcclusion() const		{ return m_pOcclusion; }
#ifdef DIRECTEDITOR_BUILD
			struct DFileIdent_t*	GetMaterialFile() const		{ return m_pMaterialFile; }
#endif

			BOOL					HasMaterial() const			{ return m_pMaterial != NULL; }
			BOOL					HasOcclusion() const		{ return m_pOcclusion != NULL; }

			void					SetMaterial(char* pszMaterial);
			void					ClearMaterial();
			void					SetOcclusion(char* pszOcclusion);
			void					ClearOcclusion();

		private:

			void				CommonConstructor( );

		// Loading/saving.
		public:

			BOOL				LoadEditPolyLTA( CLTANode* pNode, CStringHolder *pStringHolder );
			void				SaveEditPolyLTA( CLTAFile* pFile, uint32 level );


		// Functionality.
		public:

			void				CopyAttributes( CBasePoly *pOther, CStringHolder *pStringHolder=NULL );
			
			// Decrements all indices >= index.
			void				DecrementPoints( uint32 index );

			// Tells if and where the ray intersects the poly.
			BOOL				IntersectRay( CEditRay &ray, CReal &t, BOOL bBackface );

			BOOL				CopyEditPoly( CEditPoly *pPoly, BOOL bCopyIndices=TRUE, CStringHolder *pStringHolder=NULL );
			
			void				Flip();
			
			void				SetupBaseTextureSpace(uint32 nTex, float fScaleU = 100.0f, float fScaleV = 100.0f);

			void				SetTextureSpace(uint32 nTex, const LTVector& newO, const LTVector& newP, const LTVector& newQ);

			// sets up OPQs based on uv coordinates of the first 3 verts

			//determines if this polygon is concave or not
			bool				IsConcave();

			//determines if this polygon lies entirely within a single plane
			bool				IsCoplanar();

			//determines the surface area of the polygon
			CReal				GetSurfaceArea();

			//removes duplicate adjacent vertices; returns true if poly still has > 2 verts
			bool				RemoveDuplicateVerts();

			//retrieves the normal that should be used for various texture operations
			const LTVector&		GetTextureNormal()			{return Normal();}

		private:

			//the textures
			CTexturedPlane			m_Mappings[NUM_MAPPINGS];
		public:
			char					*m_pMaterial;
			char					*m_pOcclusion;

			// the file of the material, NULL if it does not exist
#ifdef DIRECTEDITOR_BUILD
			struct DFileIdent_t		*m_pMaterialFile;
#endif
	};


	typedef CMoArray<CEditPoly*> CEditPolyArray;


#endif  // __EDITPOLY_H__



