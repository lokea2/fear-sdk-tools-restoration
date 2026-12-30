//------------------------------------------------------------------
//
//	FILE	  : PreSurface.h
//
//	PURPOSE	  : Defines the CPreSurface class, which is a surface description
//              (basically a polygon without the vertices) for world polies.
//
//	CREATED	  : February 12 1997
//
//	COPYRIGHT : Microsoft 1997 All Rights Reserved
//
//------------------------------------------------------------------

#ifndef __PRESURFACE_H__
	#define __PRESURFACE_H__

	#include "PreTexture.h"

	class CPrePlane;
	class CPrePoly;
	class CEditPoly;

	class CPreSurface : public CGLLNode
	{
		public:

			enum	{ NUM_TEXTURES = 4 };

							CPreSurface();

			inline uint32	GetLMPlaneIndex() const		{return m_nSurfaceFlags >> 29;}

		public:

			//the textures for this surface
			CPreTexture		m_Texture[NUM_TEXTURES];

			// The poly this surface came from.. only valid while the CEditRegion is around.
			union
			{
				CEditPoly		*m_pOriginalPoly;
				const char* m_pMaterialName;
			};

			// List of polies on this surface.
			CMultiLinkList<CPrePoly*> m_PolyList;

			// Plane for this surface.
			CPrePlane		*m_pPlane;
			PReal				m_Dist;

			// Surface flags (flags defined in surface.h).
			uint32			m_nSurfaceFlags;
			uint16			m_nMaterialFlags;

	};

	template<>
	inline CPrePoly* CMultiLinkList<CPrePoly*>::GetHead() const
	{
#line 102 "c:\\proj\\fear\\source_retail_v1_08\\libs\\stdlith\\../stdlith/multilinklist.h"
		LTASSERT(m_pHead, "Invalid head pointer encountered");
		return (CPrePoly*)m_pHead->m_pObject;
	}


#endif  // __PRESURFACE_H__

