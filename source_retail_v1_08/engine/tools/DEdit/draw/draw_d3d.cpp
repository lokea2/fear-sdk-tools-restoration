//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//

#include "bdefs.h"
#include "dedit.h"
#include "draw_d3d.h"
#include "d3d_texturemgr.h"
#include "deditmaterialinstancemgr.h"
#include "meshshapelist.h"
#include "meshshape.h"
#include "optionsmodels.h"
#include "ddsfile.h"


// ------------------------------------------------------------------------ //
// Structures.
// ------------------------------------------------------------------------ //

// Vertex borders aren't drawn when vertex is smaller than this number.
#define VERT_SIZE_BORDER_CUTOFF 2.0f

// The most points of a polygon
static const uint32 MAX_POLY_VERTS = 128;

// The size of the texture that is used when there is none
#define WHITE_TEXTURE_SIZE	16

// The number of lines that are drawn with one call
#define MAX_BUFFERED_LINES	2048


// ------------------------------------------------------------------------ //
// Globals.
// ------------------------------------------------------------------------ //

static float g_xMax, g_yMax;

static LTList<D3DRender*> g_Direct3dDrawMgrs;

// The formats in order of preference
static const D3DFORMAT g_DepthFormats[] = 
{
	D3DFMT_D32, D3DFMT_D24X8, D3DFMT_D24X4S4, D3DFMT_D24S8, D3DFMT_D16, D3DFMT_D15S1
};

static const D3DFORMAT g_TextureFormats[] = 
{
	D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_R8G8B8, D3DFMT_R5G6B5, D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5
};


// ------------------------------------------------------------------------ //
// Initialization.
// ------------------------------------------------------------------------ //

// Finds a format for the z-buffer
static bool ChooseDepthFormat(IDirect3D9* pDirect3d, D3DFORMAT& eFormat)
{
	eFormat = D3DFMT_UNKNOWN;

	D3DDISPLAYMODE Mode;
	if(!pDirect3d)
		return false;
	if(FAILED(pDirect3d->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &Mode)))
		return false;

	for(uint32 nCurrFormat = 0; nCurrFormat < LTARRAYSIZE(g_DepthFormats); nCurrFormat++)
	{
		if(pDirect3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, Mode.Format, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, g_DepthFormats[nCurrFormat]) == D3D_OK)
		{
			eFormat = g_DepthFormats[nCurrFormat];
			return true;
		}
	}

	return false;
}

// Finds a format for the textures without compression
static bool ChooseTextureFormat(IDirect3D9* pDirect3d, D3DFORMAT& eFormat, CTexPixelFormat& PixelFormat)
{
	eFormat = D3DFMT_UNKNOWN;

	D3DDISPLAYMODE Mode;
	if(!pDirect3d)
		return false;
	if(FAILED(pDirect3d->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &Mode)))
		return false;

	for(uint32 nCurrFormat = 0; nCurrFormat < LTARRAYSIZE(g_TextureFormats); nCurrFormat++)
	{
		if(	(pDirect3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, Mode.Format, 0, D3DRTYPE_TEXTURE, g_TextureFormats[nCurrFormat]) == D3D_OK) &&
			D3DFormatToPixelFormat(g_TextureFormats[nCurrFormat], PixelFormat))
		{
			eFormat = g_TextureFormats[nCurrFormat];
			return true;
		}
	}

	return false;
}


D3DRender::D3DRender(CRegionView *pView) : DrawBase(pView)
{
	m_bPerspectiveProjection = false;
	m_pDevice = NULL;
	m_pDirect3d = NULL;
	m_pWhiteTexture = NULL;
	m_SurfaceWidth = 0;
	m_SurfaceHeight = 0;
	m_nMaxTextureWidth = 0;
	m_nMaxTextureHeight = 0;
	m_eDepthFormat = D3DFMT_UNKNOWN;
	m_eTextureFormat = D3DFMT_UNKNOWN;
	m_BindingNumber = 0;
	m_Link.SetData(this);
}


D3DRender::~D3DRender()
{
	Term();
}


bool D3DRender::CreateWhiteTexture()
{
	SafeRelease(m_pWhiteTexture);

	IDirect3DTexture9* pTexture = NULL;
	if(FAILED(m_pDevice->CreateTexture(WHITE_TEXTURE_SIZE, WHITE_TEXTURE_SIZE, 1, 0, m_eTextureFormat, D3DPOOL_MANAGED, &pTexture, NULL)))
		return false;

	m_pWhiteTexture = pTexture;

	D3DLOCKED_RECT LockedRect;
	if(FAILED(m_pWhiteTexture->LockRect(0, &LockedRect, NULL, 0)))
	{
		SafeRelease(m_pWhiteTexture);
		return false;
	}

	for(uint32 nY = 0; nY < WHITE_TEXTURE_SIZE; nY++)
	{
		uint32* pLine = (uint32*)((uint8*)LockedRect.pBits + LockedRect.Pitch * nY);
		for(uint32 nX = 0; nX < WHITE_TEXTURE_SIZE; nX++)
		{
			pLine[nX] = 0xFFFFFFFF;
		}
	}

	m_pWhiteTexture->UnlockRect(0);
	return true;
}


bool D3DRender::Init()
{
	Term();

	if(!m_LineBuffer.Init(MAX_BUFFERED_LINES))
		return false;

	HWND hWnd = m_pView->GetSafeHwnd();

	RECT rect;
	if(!GetWindowRect(hWnd, &rect))
		return false;

	// Store more variables.
	m_SurfaceWidth = rect.right - rect.left;
	m_SurfaceHeight = rect.bottom - rect.top;
	if((m_SurfaceWidth == 0) || (m_SurfaceHeight == 0))
		return false;

	m_pDirect3d = Direct3DCreate9(D3D_SDK_VERSION);
	if(!m_pDirect3d)
		return false;

	if(!ChooseDepthFormat(m_pDirect3d, m_eDepthFormat))
	{
		if(m_pDirect3d)
		{
			m_pDirect3d->Release();
			m_pDirect3d = NULL;
		}
		return false;
	}

	D3DPRESENT_PARAMETERS Params;
	memset(&Params, 0, sizeof(Params));
	Params.BackBufferFormat		= D3DFMT_UNKNOWN;
	Params.BackBufferCount			= 1;
	Params.SwapEffect				= D3DSWAPEFFECT_COPY;
	Params.hDeviceWindow			= hWnd;
	Params.Windowed				= TRUE;
	Params.EnableAutoDepthStencil	= TRUE;
	Params.AutoDepthStencilFormat	= m_eDepthFormat;
	Params.Flags					= D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;

	if(FAILED(m_pDirect3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_MIXED_VERTEXPROCESSING, &Params, &m_pDevice)))
	{
		if(m_pDirect3d)
		{
			m_pDirect3d->Release();
			m_pDirect3d = NULL;
		}
		return false;
	}

	// Come up with a unique ID.
	uint32 uniqueID;
	for(uniqueID=0; uniqueID < 32000; uniqueID++)
	{
		bool bUnique = true;
		
		for(LTListIter<D3DRender*> it = g_Direct3dDrawMgrs.Begin(); it != g_Direct3dDrawMgrs.End(); it++)
		{
			if((*it)->m_BindingNumber == uniqueID)
			{
				bUnique = false;
				break;
			}
		}

		if(bUnique)
			break;
	}

	m_BindingNumber = uniqueID;

	if(!ChooseTextureFormat(m_pDirect3d, m_eTextureFormat, m_TextureFormat))
	{
		Term();
		return false;
	}

	if(!CreateWhiteTexture())
	{
		Term();
		return false;
	}

	D3DCAPS9 Caps;
	if(SUCCEEDED(m_pDevice->GetDeviceCaps(&Caps)))
	{
		m_nMaxTextureWidth = Caps.MaxTextureWidth;
		m_nMaxTextureHeight = Caps.MaxTextureHeight;
	}

	// Add it to the list of draw managers.
	g_Direct3dDrawMgrs.AddHead(&m_Link);

	return true;
}


void D3DRender::Term()
{
	d3d_TermTextureStuff(this);

	SafeRelease(m_pWhiteTexture);
	SafeRelease(m_pDevice);
	SafeRelease(m_pDirect3d);

	m_eDepthFormat = D3DFMT_UNKNOWN;
	m_eTextureFormat = D3DFMT_UNKNOWN;
	m_nMaxTextureWidth = 0;
	m_nMaxTextureHeight = 0;

	m_Link.Remove();
}


// ------------------------------------------------------------------------ //
// Overrides.
// ------------------------------------------------------------------------ //

void D3DRender::DrawFlatPoly2(const LTVector* pPoints, uint32 nPoints, const LTVector& vNormal, uint32 nColor)
{
	FlushUnsortedLines();

	static CFlatVertex verts[MAX_POLY_VERTS];

	uint32 nNumVerts = LTMIN(nPoints, MAX_POLY_VERTS);
	for(uint32 nCurrVert = 0; nCurrVert < nNumVerts; nCurrVert++)
	{
		verts[nCurrVert].m_vPos			= pPoints[nCurrVert];
		verts[nCurrVert].m_vNormal		= vNormal;
		verts[nCurrVert].m_nColor		= nColor;
		verts[nCurrVert].m_nSpecular	= D3DVERTEX_SPECULAR;
	}

	m_pDevice->SetFVF(FLATVERTEX_FORMAT);
	m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, nNumVerts - 2, verts, sizeof(CFlatVertex));
}


bool D3DRender::DrawTexturedPoly(TLVertex* pVerts, uint32 nNumVerts, DFileIdent_t *pTextureFile)
{
	if((nNumVerts < 3) || !d3d_SetupPolyTexture(this, pTextureFile))
		return false;

	FlushUnsortedLines();

	static CTexturedVertex verts[MAX_POLY_VERTS];

	//calculate the polygon normal
	TLVertex* pSrcEnd = pVerts + nNumVerts;
	LTVector vNormal = (pSrcEnd[-1].m_Vec - pVerts[0].m_Vec).Cross(pVerts[1].m_Vec - pVerts[0].m_Vec);
	vNormal.Normalize();

	//now we need to copy over the vertex information
	TLVertex* pSrc = pVerts;
	CTexturedVertex* pCur = verts;

	while(pSrc < pSrcEnd)
	{
		pCur->m_vPos		= pSrc->m_Vec;
		pCur->m_vNormal		= vNormal;
		pCur->m_fU			= pSrc->tu;
		pCur->m_fV			= pSrc->tv;
		pCur->m_nColor		= pSrc->color;
		pCur->m_nSpecular	= D3DVERTEX_SPECULAR;

		++pCur;
		++pSrc;
	}

	m_pDevice->SetFVF(TEXTUREDVERTEX_FORMAT);
	m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, nNumVerts - 2, verts, sizeof(CTexturedVertex));
	m_pDevice->SetTexture(0, m_pWhiteTexture);

	return true;
}

















































































void D3DRender::DrawVertexShadedPoly(CEditPoly* pPoly, bool bShowAlpha)
{
	FlushUnsortedLines();

	ASSERT(pPoly);

	static CFlatVertex verts[MAX_POLY_VERTS];

	uint32 nNumVerts = LTMIN(MAX_POLY_VERTS, pPoly->NumVerts());
	CFlatVertex* pOut = verts;
	for(uint32 nCurrVert = 0; nCurrVert < nNumVerts; nCurrVert++)
	{
		CEditVert& Vert = pPoly->Pt(nCurrVert);

		pOut->m_vPos			= Vert;
		pOut->m_nSpecular	= D3DVERTEX_SPECULAR;
		pOut->m_vNormal		= pPoly->Normal();

		if(bShowAlpha)
			pOut->m_nColor	= MakeColor(Vert.m_nA, Vert.m_nA, Vert.m_nA, 255);
		else
			pOut->m_nColor	= MakeColor(Vert.m_nR, Vert.m_nG, Vert.m_nB, 255);
	
		pOut++;
	}

	m_pDevice->SetFVF(FLATVERTEX_FORMAT);
	m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, nNumVerts - 2, verts, sizeof(CFlatVertex));
}








void D3DRender::DrawTexturedPoly(CEditPoly *pPoly, uint8 nAlpha)
{
	FlushUnsortedLines();
	//sanity checks
	ASSERT(pPoly);

	static CTexturedVertex verts[MAX_POLY_VERTS];

	uint32 nNumVerts = LTMIN(MAX_POLY_VERTS, pPoly->NumVerts());
	uint32 nColor = MakeColor(255, 255, 255, nAlpha);

	CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pPoly->GetMaterialFile());
	if(!pInstance || !d3d_SetupPolyTexture(this, pInstance->GetTexture(GetCurrMapping(), GetCurrTexture())))
	{
		//the polygons without a texture get different colors
		nColor = (nAlpha << 24) | (((uint32)pPoly * 0xFFFF) & 0xFFFFFF);
	}

	//get the texture we will be working with
	CTexturedPlane& Texture = pPoly->GetMapping(GetCurrMapping());

	const LTVector& vP = Texture.GetP();
	const LTVector& vO = Texture.GetO();
	float oDotP = (Texture.GetP().Dot(vO));
	float oDotQ = Texture.GetQ().Dot(vO);

	CTexturedVertex* pOut = verts;
	for(uint32 nCurrVert = 0; nCurrVert < nNumVerts; nCurrVert++)
	{
		CEditVert& Vert = pPoly->Pt(nCurrVert);

		pOut->m_vPos			= Vert;
		pOut->m_nColor		= nColor;
		pOut->m_nSpecular	= D3DVERTEX_SPECULAR;
		pOut->m_vNormal		= pPoly->Normal();
		pOut->m_fU			= vP.Dot(Vert) - oDotP;
		pOut->m_fV			= (Texture.GetQ().Dot(Vert)) - oDotQ;
	
		pOut++;
	}

	m_pDevice->SetFVF(TEXTUREDVERTEX_FORMAT);
	m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, nNumVerts - 2, verts, sizeof(CTexturedVertex));
	m_pDevice->SetTexture(0, m_pWhiteTexture);
}




























//draws a model for the specified object
void D3DRender::DrawModel(CBaseEditObj* pObject, uint32 nMode, CMeshShapeList* pShapeList, const LTMatrix& mObjTrans, uint32 nColor)
{
	ASSERT(pObject);
	ASSERT(pShapeList);

	//for preserving render states
	DWORD nOldFillMode, nOldColorArg, nOldFactor;
	m_pDevice->GetRenderState(D3DRS_FILLMODE, &nOldFillMode);

	//setup the fill mode
	if(nMode == COptionsModels::VIEWMODEL_WIREFRAME)
	{
		m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
	}
	else
	{
		m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
	}

	LTMatrix mOldWorld;
	GetWorldTransform(mOldWorld);

	SetWorldTransform((mOldWorld * mObjTrans));

	//the models are drawn with a constant color
	m_pDevice->GetTextureStageState(0, D3DTSS_COLORARG1, &nOldColorArg);
	m_pDevice->GetRenderState(D3DRS_TEXTUREFACTOR, &nOldFactor);
	m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
	m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, nColor);

	m_pDevice->SetFVF(TEXTUREDVERTEX_FORMAT);

	//we need to run through and draw each and every piece
	for(uint32 nCurrShape = 0; nCurrShape < pShapeList->GetNumShapes(); nCurrShape++)
	{
		//get the shape
		CMeshShape* pShape = pShapeList->GetShape(nCurrShape);









		//sanity check
		ASSERT(pShape);

		//see if we are going to be applying textures
		if(nMode == COptionsModels::VIEWMODEL_TEXTURED)
		{
			//get the shape's texture
			if(pShape->m_pTextureFile)
			{
				if(!d3d_SetupPolyTexture(this, pShape->m_pTextureFile))
				{
					m_pDevice->SetTexture(0, m_pWhiteTexture);
				}
			}
		}

		//get the primitives for this shape
		CTexturedVertex*	pVertList	= pShape->GetVertexList();
		uint16*				pTriList	= pShape->GetTriangleList();

		//sanity checks
		ASSERT(pVertList);
		ASSERT(pTriList);

		uint32 nNumVerts = pShape->GetNumVertices();

		m_pDevice->DrawIndexedPrimitiveUP(	D3DPT_TRIANGLELIST, 0, nNumVerts, pShape->GetNumTriangles(),
											pTriList, D3DFMT_INDEX16, pVertList, sizeof(CTexturedVertex));

		m_pDevice->SetTexture(0, m_pWhiteTexture);
	}

	m_pDevice->SetRenderState(D3DRS_FILLMODE, nOldFillMode);
	m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, nOldColorArg);
	m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, nOldFactor);

	SetWorldTransform(mOldWorld);
}


void D3DRender::DrawLine(const LTVector& vStart, const LTVector& vEnd, uint32 nColor)
{
	if(m_LineBuffer.IsFull())
		FlushLines();

	m_LineBuffer.AddLine(vStart, vEnd, nColor);
}


void D3DRender::FlushLines()
{
	uint32 nNumLines = m_LineBuffer.GetNumLines();
	if(!nNumLines)
		return;

	m_pDevice->SetFVF(LINEVERTEX_FORMAT);

	if (!m_pDisplayOptions->IsZBufferLines())
	{
		// Disable the Z buffer
		m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);

		m_pDevice->DrawPrimitiveUP(D3DPT_LINELIST, nNumLines, m_LineBuffer.GetVerts(), sizeof(CLineVertex));

		// Enable the Z buffer
		m_pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
	}
	else
	{
		m_pDevice->DrawPrimitiveUP(D3DPT_LINELIST, nNumLines, m_LineBuffer.GetVerts(), sizeof(CLineVertex));
	}

	m_LineBuffer.Clear();
}


void D3DRender::EnableFog(uint32 nColor)
{
	m_pDevice->SetRenderState(D3DRS_FOGENABLE, TRUE);
	m_pDevice->SetRenderState(D3DRS_FOGCOLOR, nColor);
}


void D3DRender::DisableFog()
{
	m_pDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
}


EZMode D3DRender::GetZMode()
{
	DWORD nEnable, nWrite;
	m_pDevice->GetRenderState(D3DRS_ZENABLE, &nEnable);
	m_pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &nWrite);

	if(nEnable)
		return nWrite ? eZMode_ReadWrite : eZMode_ReadOnly;
	else
		return nWrite ? eZMode_WriteOnly : eZMode_None;
}






















































void D3DRender::SetZMode(EZMode eMode)
{
	switch(eMode)
	{
	case eZMode_ReadWrite:
		m_pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
		m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
		break;
	case eZMode_ReadOnly:
		m_pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
		m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		break;
	case eZMode_WriteOnly:
		m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
		m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
		break;
	case eZMode_None:
		m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
		m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		break;
	default:
		LTERROR("Error: Invalid Z mode specified");
		break;
	}
}


// Gives the bits of a float as they are needed for the render states
static inline DWORD FloatToDWORD(float fVal)
{
	return *((DWORD*)&fVal);
}
void D3DRender::SetDepthBias(float fSlopeScale, float fBias)
{
	m_pDevice->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, FloatToDWORD(fSlopeScale));
	m_pDevice->SetRenderState(D3DRS_DEPTHBIAS, FloatToDWORD(fBias));
}
void D3DRender::SetCull(bool bCull)
{
	m_pDevice->SetRenderState(D3DRS_CULLMODE, bCull ? D3DCULL_CCW : D3DCULL_NONE);
}
void D3DRender::SetBlendMode(EBlendMode eMode)
{
	switch(eMode)
	{
	case eBlendMode_None:
		m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		break;
	case eBlendMode_Add:
		m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
		break;
	case eBlendMode_Alpha:
		m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		break;
	default:
		LTERROR("Error: Invalid blend mode specified");
		break;
	}
}


void D3DRender::GetWorldTransform(LTMatrix& mTransform)
{
	if(m_pDevice)
	{
		m_pDevice->GetTransform(D3DTS_WORLD, (D3DMATRIX*)&mTransform);
		mTransform.Transpose();
	}
	else
	{
		mTransform.Identity();
	}
}


void D3DRender::SetWorldTransform(const LTMatrix& mTransform)
{
	if(!m_pDevice)
		return;

	//everything in the buffer has the old transformation
	FlushLines();

	LTMatrix mD3DTransform = mTransform;
	mD3DTransform.Transpose();
	m_pDevice->SetTransform(D3DTS_WORLD, (D3DMATRIX*)&mD3DTransform);
}


void D3DRender::DrawVert(const LTVector &pos, uint32 borderColor, uint32 fillColor, int nSize)
{
	TLVertex verts[5], *pVert;
	
	float z				= 1.0f;
	float oneOverZ		= 1.0f / z;
	float vertSize		= (float)nSize;
	bool bDrawOutline	= true;

	float fNearZ = m_pViewDef->m_NearZ;
	float fFarZ = m_pViewDef->m_FarZ;

	if(m_bPerspectiveProjection)
	{
		z = pos.z;
		if(z > m_pViewDef->m_FarZ || z < fNearZ)
			return;
		
		oneOverZ = 1.0f / pos.z;
		vertSize = 1.0f - (z / fFarZ);
		vertSize *= (float)nSize;

		bDrawOutline = vertSize > VERT_SIZE_BORDER_CUTOFF;
	}

	float fA = fFarZ / (fFarZ - fNearZ);
	float fSZ = fA - fA * oneOverZ;

	pVert = &verts[0];
	pVert->m_Vec.x = pos.x - vertSize;
	pVert->m_Vec.y = pos.y - vertSize;
	pVert->rhw = oneOverZ;
	pVert->m_Vec.z = fSZ;
	pVert->color = fillColor;
	if(pVert->m_Vec.x < 0.0f || pVert->m_Vec.y > g_xMax || pVert->m_Vec.y < 0.0f || pVert->m_Vec.y > g_yMax)
		return;

	++pVert;
	pVert->m_Vec.x = pos.x + vertSize;
	pVert->m_Vec.y = pos.y - vertSize;
	pVert->rhw = oneOverZ;
	pVert->m_Vec.z = fSZ;
	pVert->color = fillColor;
	if(pVert->m_Vec.x < 0.0f || pVert->m_Vec.y > g_xMax || pVert->m_Vec.y < 0.0f || pVert->m_Vec.y > g_yMax)
		return;

	++pVert;
	pVert->m_Vec.x = pos.x + vertSize;
	pVert->m_Vec.y = pos.y + vertSize;
	pVert->rhw = oneOverZ;
	pVert->m_Vec.z = fSZ;
	pVert->color = fillColor;
	if(pVert->m_Vec.x < 0.0f || pVert->m_Vec.y > g_xMax || pVert->m_Vec.y < 0.0f || pVert->m_Vec.y > g_yMax)
		return;

	++pVert;
	pVert->m_Vec.x = pos.x - vertSize;
	pVert->m_Vec.y = pos.y + vertSize;
	pVert->rhw = oneOverZ;
	pVert->m_Vec.z = fSZ;
	pVert->color = fillColor;
	if(pVert->m_Vec.x < 0.0f || pVert->m_Vec.y > g_xMax || pVert->m_Vec.y < 0.0f || pVert->m_Vec.y > g_yMax)
		return;

	FlushLines();

	if (!m_pDisplayOptions->IsZBufferLines())
	{
		// Disable the Z buffer
		m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	}

	m_pDevice->SetFVF(TLVERTEX_FORMAT);
	m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, verts, sizeof(TLVertex));

	if(bDrawOutline)
	{
		verts[0].color = verts[1].color = verts[2].color = verts[3].color = borderColor;
		verts[4] = verts[0];		

		m_pDevice->DrawPrimitiveUP(D3DPT_LINESTRIP, 4, verts, sizeof(TLVertex));
	}

	if (!m_pDisplayOptions->IsZBufferLines())
	{
		// Enable the Z buffer
		m_pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
	}
}


void D3DRender::InitVars()
{
	g_xMax = (float)m_SurfaceWidth - 1.0f;
	g_yMax = (float)m_SurfaceHeight - 1.0f;

	m_bPerspectiveProjection = m_pViewDef->ViewType() == PERSPECTIVE_VIEWTYPE;

	D3DVIEWPORT9 Viewport;
	Viewport.X		= 0;
	Viewport.Y		= 0;
	Viewport.Width	= m_SurfaceWidth;
	Viewport.Height	= m_SurfaceHeight;
	Viewport.MinZ	= 0.0f;
	Viewport.MaxZ	= 1.0f;
	m_pDevice->SetViewport(&Viewport);

	//setup the transformations
	LTMatrix mView = m_pView->m_Transform;
	mView.Transpose();
	m_pDevice->SetTransform(D3DTS_VIEW, (D3DMATRIX*)&mView);

	LTMatrix mWorld;
	mWorld.Identity();
	m_pDevice->SetTransform(D3DTS_WORLD, (D3DMATRIX*)&mWorld);

	LTMatrix mProjection;
	mProjection.Identity();
	if(m_bPerspectiveProjection)
	{
		float fZScale = m_pViewDef->m_FarZ / (m_pViewDef->m_FarZ - m_pViewDef->m_NearZ);
		float fXScale = 1.0f / tanf(((CPerspectiveViewDef*)m_pViewDef)->GetHorzFOV() / 2.0f);
		float fYScale = 1.0f / tanf(((CPerspectiveViewDef*)m_pViewDef)->GetVertFOV() / 2.0f);

		mProjection.m[0][0] = fXScale;
		mProjection.m[1][1] = fYScale;
		mProjection.m[2][2] = fZScale;
		mProjection.m[2][3] = -(fZScale * m_pViewDef->m_NearZ);
		mProjection.m[3][2] = 1.0f;
		mProjection.m[3][3] = 0.0f;
	}
	else
	{
		mProjection.m[0][0] = (m_pViewDef->m_Magnify * 2.0f) / (float)LTMAX(1, (int)m_SurfaceWidth);
		mProjection.m[1][1] = (m_pViewDef->m_Magnify * 2.0f) / (float)LTMAX(1, (int)m_SurfaceHeight);
		mProjection.m[2][2] = 0.0f;
	}
	mProjection.Transpose();
	m_pDevice->SetTransform(D3DTS_PROJECTION, (D3DMATRIX*)&mProjection);

	for(uint32 nCurrStage = 0; nCurrStage < 4; nCurrStage++)
	{
		m_pDevice->SetTexture(nCurrStage, m_pWhiteTexture);
		m_pDevice->SetSamplerState(nCurrStage, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetSamplerState(nCurrStage, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetSamplerState(nCurrStage, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetSamplerState(nCurrStage, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
		m_pDevice->SetSamplerState(nCurrStage, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
		m_pDevice->SetSamplerState(nCurrStage, D3DSAMP_ADDRESSW, D3DTADDRESS_WRAP);
	}

	// Set render states.
	m_pDevice->SetRenderState(D3DRS_CLIPPING, TRUE);
	m_pDevice->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
	m_pDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
	m_pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
	m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
	m_pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	m_pDevice->SetRenderState(D3DRS_LIGHTING, m_bPerspectiveProjection);

	//setup two opposite lights
	LTVector vLightDir = LTVector(2.0f, 3.0f, 4.0f).GetUnit();

	D3DLIGHT9 Light;
	Light.Type = D3DLIGHT_DIRECTIONAL;
	Light.Diffuse.r = Light.Diffuse.g = Light.Diffuse.b = 0.4f;
	Light.Diffuse.a = 1.0f;
	Light.Specular.r = Light.Specular.g = Light.Specular.b = 1.0f;
	Light.Specular.a = 1.0f;
	Light.Ambient.r = Light.Ambient.g = Light.Ambient.b = 0.0f;
	Light.Ambient.a = 1.0f;
	Light.Direction.x = vLightDir.x;
	Light.Direction.y = vLightDir.y;
	Light.Direction.z = vLightDir.z;
	Light.Attenuation0 = Light.Attenuation1 = Light.Attenuation2 = Light.Theta = Light.Phi = 0.0f;
	Light.Falloff = 1.0f;
	Light.Range = 0.0f;
	m_pDevice->SetLight(0, &Light);
	m_pDevice->LightEnable(0, TRUE);

	Light.Direction.x = -vLightDir.x;
	Light.Direction.y = -vLightDir.y;
	Light.Direction.z = -vLightDir.z;
	m_pDevice->SetLight(1, &Light);
	m_pDevice->LightEnable(1, TRUE);

	m_pDevice->SetRenderState(D3DRS_AMBIENT, m_pDisplayOptions->IsShadePolygons() ? 0xFF787878 : 0xFFFFFFFF);
	m_pDevice->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);

	m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
	m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);

	m_pDevice->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
	m_pDevice->SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
	m_pDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
	m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
	m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

	SetBlendMode(eBlendMode_None);
	SetCull(true);
}


void D3DRender::DrawTagRectPoly()
{
	CRect tagRect, clientRect;
	TLVertex verts[4];
	DWORD oldAlpha, oldSrc, oldDest, oldZEnable, oldZWriteEnable;

	FlushLines();

	tagRect = m_pView->m_TagDrawRect;
	tagRect.NormalizeRect();
	
	m_pView->GetClientRect( &clientRect );
	tagRect.left = MAX( tagRect.left, 0 );
	tagRect.top = MAX( tagRect.top, 0 );
	tagRect.right = MIN( tagRect.right, clientRect.right );
	tagRect.bottom = MIN( tagRect.bottom, clientRect.bottom );

	if(tagRect.IsRectEmpty())
		return;

	verts[0].m_Vec.Init((float)tagRect.left, (float)tagRect.top, 0.0f);
	verts[1].m_Vec.Init((float)tagRect.right, (float)tagRect.top, 0.0f);
	verts[2].m_Vec.Init((float)tagRect.right, (float)tagRect.bottom, 0.0f);
	verts[3].m_Vec.Init((float)tagRect.left, (float)tagRect.bottom, 0.0f);
	verts[0].color = verts[1].color = verts[2].color = verts[3].color = 0xFFFFFFFF;

	// Invert color..
	m_pDevice->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldAlpha);
	m_pDevice->GetRenderState(D3DRS_SRCBLEND, &oldSrc);
	m_pDevice->GetRenderState(D3DRS_DESTBLEND, &oldDest);
	m_pDevice->GetRenderState(D3DRS_ZENABLE, &oldZEnable);
	m_pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &oldZWriteEnable);

	m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_INVDESTCOLOR);
	m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
	m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	m_pDevice->SetFVF(TLVERTEX_FORMAT);
	m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, verts, sizeof(TLVertex));
	m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, oldAlpha);
	m_pDevice->SetRenderState(D3DRS_SRCBLEND, oldSrc);
	m_pDevice->SetRenderState(D3DRS_DESTBLEND, oldDest);
	m_pDevice->SetRenderState(D3DRS_ZENABLE, oldZEnable);
	m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, oldZWriteEnable);
}
void D3DRender::Draw()
{
	if(!m_pDevice || !m_pDirect3d || !m_pView)
	{
		return;
	}
	// See if the device was lost
	HRESULT hResult = m_pDevice->TestCooperativeLevel();
	if(hResult == D3DERR_DEVICELOST)
		return;
	if(hResult == D3DERR_DEVICENOTRESET)
	{
		D3DPRESENT_PARAMETERS Params;
		memset(&Params, 0, sizeof(Params));
		Params.BackBufferFormat		= D3DFMT_UNKNOWN;
		Params.BackBufferCount			= 1;
		Params.SwapEffect				= D3DSWAPEFFECT_COPY;
		Params.hDeviceWindow			= m_pView->GetSafeHwnd();
		Params.Windowed				= TRUE;
		Params.EnableAutoDepthStencil	= TRUE;
		Params.AutoDepthStencilFormat	= m_eDepthFormat;
		if(FAILED(m_pDevice->Reset(&Params)))
			return;
	}
	if(!DrawBase::InitFrame())
		return;
	//make sure we have our options
	ASSERT(m_pDisplayOptions);

	m_bShadePolygons = m_pDisplayOptions->IsShadePolygons() != FALSE;

	// Clear everything.
	m_pDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, GetDisplayColorD3D(COptionsDisplay::kColorBackground), 1.0f, 0);

	if(m_pDevice->BeginScene() != D3D_OK)
		return;

	// Do the real drawing.
	InitVars();
	DrawBase::Draw();

	DrawTagRectPoly();
	FlushLines();

	m_pDevice->EndScene();

	if(m_pDevice->Present(NULL, NULL, NULL, NULL) == D3DERR_DEVICELOST)
	{
		Init();
	}
}


void D3DRender::Resize(int width, int height)
{
	Term();
	Init();
}


//saves the image of the view as a bitmap
void D3DRender::SaveImage(const char* pszFilename)
{
	IDirect3DSurface9* pSurface = NULL;
	if(FAILED(m_pDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &pSurface)))
		return;

	D3DSURFACE_DESC Desc;
	pSurface->GetDesc(&Desc);

	CMoArray<uint32> Pixels;
	if(!Pixels.SetSize(Desc.Width * Desc.Height))
	{
		SafeRelease(pSurface);
		return;
	}

	D3DLOCKED_RECT LockedRect;
	HRESULT hResult = pSurface->LockRect(&LockedRect, NULL, 0);
	if(FAILED(hResult))
	{
		SafeRelease(pSurface);
		return;
	}

	CTexPixelFormat SrcFormat;
	if(!D3DFormatToPixelFormat(Desc.Format, SrcFormat))
	{
		SafeRelease(pSurface);
		return;
	}

	CTexPixelFormat DestFormat = CTexPixelFormat::ARGB8888();
	ConvertPixels(	Desc.Width, Desc.Height, SrcFormat, LockedRect.pBits, LockedRect.Pitch,
					DestFormat, Pixels.GetArray(), DestFormat.m_nBytesPerPixel * Desc.Width);
	pSurface->UnlockRect();

	FILE* pFile = fopen(pszFilename, "wb");
	if(!pFile)
	{
		SafeRelease(pSurface);
		return;
	}

	BITMAPFILEHEADER FileHeader;
	BITMAPINFOHEADER InfoHeader;
	memset(&InfoHeader, 0, sizeof(InfoHeader));
	InfoHeader.biSize			= sizeof(InfoHeader);
	InfoHeader.biWidth			= Desc.Width;
	InfoHeader.biHeight			= Desc.Height;
	InfoHeader.biPlanes			= 1;
	InfoHeader.biBitCount		= 24;
	InfoHeader.biCompression	= BI_RGB;
	uint32 nPitch = ((Desc.Width * 24 + 7) / 8 + 3) & ~3;
	memset(&FileHeader, 0, sizeof(FileHeader));
	FileHeader.bfType			= 0x4D42;		//'BM'
	FileHeader.bfOffBits		= sizeof(FileHeader) + sizeof(InfoHeader);
	FileHeader.bfSize			= FileHeader.bfOffBits + nPitch * Desc.Height;
	fwrite(&FileHeader, sizeof(FileHeader), 1, pFile);
	fwrite(&InfoHeader, sizeof(InfoHeader), 1, pFile);

	//the lines are stored from the bottom to the top
	for(uint32 nY = 0; nY < Desc.Height; nY++)
	{
		uint32* pPixel = &Pixels[(Desc.Height - nY - 1) * Desc.Width];
		for(uint32 nX = 0; nX < Desc.Width; nX++)
		{
			fwrite(pPixel, 3, 1, pFile);
			pPixel++;
		}

		uint8 nPad = 0;
		fwrite(&nPad, 1, nPitch - Desc.Width * 3, pFile);
	}

	fclose(pFile);
	SafeRelease(pSurface);
}

	

// ------------------------------------------------------------------------ //
// Interface functions.
// ------------------------------------------------------------------------ //

DrawMgr* dm_CreateDirect3dDrawMgr(CRegionView *pView)
{				
	D3DRender *pRet = new D3DRender(pView);
	if(pRet->Init())
		return pRet;

	delete pRet;
	return NULL;
}
