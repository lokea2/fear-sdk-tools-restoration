//------------------------------------------------------------------
//
//	FILE	  : PrePoly.h
//
//	PURPOSE	  : Defines the CPrePoly class, which is used 
//              in the preprocessing phase.
//
//	CREATED	  : 2nd May 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

#ifndef __PREPOLY_H__
#define __PREPOLY_H__

	// Defines....	
	#define CPrePolyPtrArray			CMoArray<CPrePoly*>
	
	
	// Includes....
	#include "bdefs.h"
	#include "preplane.h"
	#include "presurface.h"
	#include "prebasepoly.h"


	// Defines....
	class CPreWorld;
	class LMMWorld;
	
	#define PP_POSTREMOVE						(1<<0)	// Used in various places..

	class CPrePoly : public CGLLNode
	{
		public:

			// Constructor
								CPrePoly();
			virtual				~CPrePoly();


		public:

			// Member functions
			void				Term();
			
			void CopySplitAttributes(const CPrePoly *pPoly)
			{
				m_nName = pPoly->m_nName;
				m_pSurface = pPoly->m_pSurface;
				m_pReplacement = pPoly->m_pReplacement;
				m_pOriginalBrushPoly = pPoly->m_pOriginalBrushPoly;
				m_WorldIndex = pPoly->m_WorldIndex;
			}
			
			// Sets up the poly lightmap origin.  If pPolyO is NULL, it uses m_PolyO.
			void				FindTextureOrigin(PVector *pPolyO, BOOL bAdjust, float lmGridSize);
			
			void				CalculateTextureSize(BOOL bCapSizes, 
													float maxTextureSize, float lmGridSize,
													uint16 &xPixels, uint16 &yPixels);

			void				RemoveCollinearVertices();
			BOOL				PostJoinFixup(PReal convexThreshold);

			// Make a copy of the poly.
			CPrePoly*			Clone() const;

			const PVector&		TextureO(uint32 nTex) const	{ ASSERT(GetSurface()); return GetSurface()->m_Texture[nTex].m_TextureO; }
			const PVector&		TextureP(uint32 nTex) const	{ ASSERT(GetSurface()); return GetSurface()->m_Texture[nTex].m_TextureP; }
			const PVector&		TextureQ(uint32 nTex) const	{ ASSERT(GetSurface()); return GetSurface()->m_Texture[nTex].m_TextureQ; }

			const PVector&		Normal() const			{ const CPrePlane *pPlane = m_pSurface->m_pPlane; return pPlane->m_Normal; }
			PReal				Dist() const			{ return m_pSurface->m_Dist; }

			const PVector&		PolyO() const			{ return m_pSurface->m_Texture[0].m_TextureO; }

			CPreSurface*		GetSurface()			{ return m_pSurface; }
			const CPreSurface*	GetSurface() const		{ return m_pSurface; }
			CPrePlane*			GetPlane()				{ ASSERT(GetSurface()); return GetSurface()->m_pPlane; }
			const CPrePlane*	GetPlane() const		{ ASSERT(GetSurface()); return GetSurface()->m_pPlane; }

			uint32&				Index(uint32 i)			{ ASSERT(i<NumVerts()); return Vert(i).m_Index; }
			const uint32&		Index(uint32 i)	const	{ ASSERT(i<NumVerts()); return Vert(i).m_Index; }

			uint32&				NextIndex(uint32 i)			{ return Index((i+1) % NumVerts());}
			const uint32&		NextIndex(uint32 i) const	{ return Index((i+1) % NumVerts());}

			inline uint32		GetSurfaceFlags() const	{ return GetSurface()->m_nSurfaceFlags;}

			// Set the PostRemove flag.
			inline BOOL			GetPostRemove() const	{ return !!(m_PPFlags & PP_POSTREMOVE);}
			inline void			SetPostRemove(BOOL bSet){ if(bSet) m_PPFlags |= PP_POSTREMOVE; else m_PPFlags &= ~PP_POSTREMOVE;}

			// Get/set PP_ flags.
			inline uint32		GetPPFlags() const		{ return m_PPFlags;}
			inline void			SetPPFlags(uint32 flags){ m_PPFlags = flags;}

			// Find the center of the polygon
			inline LTVector CalcCenter() const
			{
				LTVector vRV(0, 0, 0);

				for(uint32 nCurrVert = 0; nCurrVert < NumVerts(); nCurrVert++)
				{
					vRV += Pt(nCurrVert);
				}

				vRV /= (float)NumVerts();
				return vRV;
			}

			// Extents tracking 
			inline void CalcExtents(PReal fExpand = 0.0f) const
			{
				m_vExtentsMin = Pt(0);
				m_vExtentsMax = m_vExtentsMin;

				for (uint32 nVertLoop = 1; nVertLoop < NumVerts(); ++nVertLoop)
				{
					const PVector& vPt = Pt(nVertLoop);
					m_vExtentsMin.Min(vPt);
					m_vExtentsMax.Max(vPt);
				}

				m_vExtentsMin -= fExpand;
				m_vExtentsMax += fExpand;
			}

			inline bool OverlapExtents(const CPrePoly &pOtherPoly) const
			{
				return	(pOtherPoly.m_vExtentsMin.x < m_vExtentsMax.x) && (pOtherPoly.m_vExtentsMax.x > m_vExtentsMin.x) &&
						(pOtherPoly.m_vExtentsMin.y < m_vExtentsMax.y) && (pOtherPoly.m_vExtentsMax.y > m_vExtentsMin.y) &&
						(pOtherPoly.m_vExtentsMin.z < m_vExtentsMax.z) && (pOtherPoly.m_vExtentsMax.z > m_vExtentsMin.z);
			}

		public:

			CPrePoly *m_pReplacement;          // 0x0C
			CMLLNode m_PolyListNode;          // 0x10
			mutable PVector m_vExtentsMin;    // 0x1C
			mutable PVector m_vExtentsMax;    // 0x28

			// The legacy names for the copied slots at 0x34 and 0x3C are provisional.
			union
			{
				CPrePoly *m_pOriginalBrushPoly;
				uint32 m_nRenderFlags;        // 0x34
			};
			CPreSurface *m_pSurface;          // 0x38
			uint32 m_nName;                   // 0x3C
			uint32 m_nSaveIndex;                   // 0x40
			union
			{
				uint8 m_WorldIndex;
				uint8 m_nOcclusionGroup;       // 0x44
			};

		protected:
			uint8 m_PPFlags;

		public:
			//this must come last
			BASEPOLY_MEMBER()

	};


	typedef CGLinkedList<CPrePoly*> CPrePolyList;
	typedef CMoArray<CPrePoly*> PrePolyArray;

#endif

