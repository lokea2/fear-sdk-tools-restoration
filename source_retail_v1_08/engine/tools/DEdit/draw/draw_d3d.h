//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//

// Defines structures used by DEdit's d3d renderer.
#ifndef __DRAW_D3D_H__
#define __DRAW_D3D_H__

	#include "drawmgr.h"
	#include "regiondoc.h"
	#include "regionview.h"
	#include "edithelpers.h"
	#include "drawbase.h"
	#include "ltlink.h"
	#include "texpixelformat.h"
	#include "linebuffer.h"
	#include <d3d9.h>

	//releases an interface of Direct3D
	template <class T>
	void SafeRelease(T*& pInterface)
	{
		if(pInterface)
		{
			pInterface->Release();
			pInterface = NULL;
		}
	}

	struct Direct3dTexture;

	class D3DRender : public DrawBase
	{
	public:

					D3DRender(CRegionView *pView);
					~D3DRender();

		bool		Init();
		void		Term();
	
	// Overrides.
	public:

		void		Draw();
		void		Resize(int width, int height);

		//saves the image of the view as a bitmap
		void		SaveImage(const char* pszFilename);

		void		DrawFlatPoly2(const LTVector* pPoints, uint32 nPoints, const LTVector& vNormal, uint32 nColor);
		void		DrawTexturedPoly(CEditPoly *pPoly, uint8 nAlpha);
		bool		DrawTexturedPoly(TLVertex* pVerts, uint32 nNumVerts, DFileIdent_t *pTextureFile);

		void		EnableFog(uint32 nColor);
		void		DisableFog();

		void		DrawVert(const LTVector &pos, uint32 borderColor, uint32 fillColor, int nSize);
		
		//draws a model for the specified object
		void		DrawModel(CBaseEditObj* pObject, uint32 nMode, CMeshShapeList* pShapeList, const LTMatrix& mObjTrans, uint32 nColor);

		void		SetZMode(EZMode eMode);
		EZMode		GetZMode();
		void		SetDepthBias(float fSlopeScale, float fBias);
		void		SetCull(bool bCull);
		void		SetBlendMode(EBlendMode eMode);

		void		DrawLine(const LTVector& vStart, const LTVector& vEnd, uint32 nColor);
		void		DrawVertexShadedPoly(CEditPoly* pPoly, bool bShowAlpha);

		void		GetWorldTransform(LTMatrix& mTransform);
		void		SetWorldTransform(const LTMatrix& mTransform);


	public:

		//sets up the device for the frame
		void		InitVars();

		void		DrawTagRectPoly();

		//draws the lines that are in the buffer
		void		FlushLines();

		//the lines without the z-buffer must be drawn before anything that comes later
		void		FlushUnsortedLines()
		{
			if(!m_pDisplayOptions->IsZBufferLines())
				FlushLines();
		}

		//the texture for everything that has none
		bool		CreateWhiteTexture();


	public:

		//determines if we will be shading the brush polygons this update
		bool					m_bShadePolygons;

		bool					m_bPerspectiveProjection;

		LTLink<D3DRender*>		m_Link;
		
		IDirect3D9				*m_pDirect3d;
		IDirect3DDevice9		*m_pDevice;
		IDirect3DTexture9		*m_pWhiteTexture;

		D3DFORMAT				m_eDepthFormat;
		D3DFORMAT				m_eTextureFormat;
		CTexPixelFormat			m_TextureFormat;

		uint32					m_SurfaceWidth, m_SurfaceHeight;
		uint32					m_nMaxTextureWidth, m_nMaxTextureHeight;

		LTList<Direct3dTexture*>	m_Textures;
		int						m_BindingNumber;  // Each drawmgr gets a unique number..

		CLineBuffer				m_LineBuffer;
	};


#endif  // __DRAW_D3D_H__
