//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//

#include "bdefs.h"
#include "draw_d3d.h"
#include "d3d_texturemgr.h"
#include "texture.h"
#include "texturedata.h"
#include "ddsfile.h"
#include "iltinstream.h"
#include "editprojectmgr.h"
#include <d3dx9.h>

//the largest size of a texture
#define MAX_TEXTURE_SIZE		2048


// ------------------------------------------------------------------------ //
// Structures.
// ------------------------------------------------------------------------ //

struct Direct3dTexture
{
						Direct3dTexture()
						{
							m_Link.SetData(this);
							m_pTexture = NULL;
							m_pSystemTexture = NULL;
							m_nBindingNumber = 0;
						}
	
	LTLink<Direct3dTexture*>	m_Link;
	
	IDirect3DTexture9	*m_pTexture;

	CTexture			*m_pSystemTexture;
	int					m_nBindingNumber;
};






































































































































































































































// ------------------------------------------------------------------------ //
// Internals.
// ------------------------------------------------------------------------ //

static void d3d_AddBinding(int nBindingNumber, CTexture* pSystemTexture)
{
	//safety check
	ASSERT(pSystemTexture);
	void **pNewBindings;
	// Allocate the block for the binding
	pNewBindings = (void**)dalloc(sizeof(void*) * (nBindingNumber + 1));
	memset(pNewBindings, 0, sizeof(void*) * (nBindingNumber + 1));
	memcpy(pNewBindings, pSystemTexture->m_Bindings, sizeof(void*) * pSystemTexture->m_nBindings);
	if(pSystemTexture->m_Bindings)
	{
		dfree(pSystemTexture->m_Bindings);
	}
	pSystemTexture->m_Bindings	= pNewBindings;
	pSystemTexture->m_nBindings = nBindingNumber + 1;
}
static void d3d_UnloadTexture(Direct3dTexture *pTexture)
{
	pTexture->m_Link.Remove();
	pTexture->m_pTexture->Release();
	if(pTexture->m_pSystemTexture)
	{
		pTexture->m_pSystemTexture->m_Bindings[pTexture->m_nBindingNumber] = NULL;
	}
	delete pTexture;
}
// Copies the mipmaps into the texture
static bool d3d_CopyMipMaps(IDirect3DTexture9* pTexture, CTextureData& Data, uint32 nFirstMip, uint32 nNumMips)
{
	D3DFORMAT eFormat;
	if(!PixelFormatToD3DFormat(Data.GetFormat(), eFormat))
		return false;
	for(uint32 nCurrMip = 0; nCurrMip < nNumMips; nCurrMip++)
	{
		IDirect3DSurface9* pSurface;
		if(FAILED(pTexture->GetSurfaceLevel(nCurrMip, &pSurface)))
			return false;
		void* pData;
		uint32 nWidth, nHeight, nPitch;
		if(!Data.LockSurface(0, nFirstMip + nCurrMip, nWidth, nHeight, nPitch, pData))
		{
			SafeRelease(pSurface);
			return false;
		}
		RECT SrcRect;
		SrcRect.left	= 0;
		SrcRect.top		= 0;
		SrcRect.right	= nWidth;
		SrcRect.bottom	= nHeight;
		HRESULT hResult = D3DXLoadSurfaceFromMemory(pSurface, NULL, NULL, pData, eFormat, nPitch, NULL, &SrcRect, D3DX_FILTER_NONE, 0);
		Data.UnlockSurface(0, nFirstMip + nCurrMip);
		SafeRelease(pSurface);
		if(FAILED(hResult))
			return false;
	}
	return true;
}
// Finds the first mipmap that can be used by the device, 0xFFFFFFFF if there is none
static uint32 d3d_FindFirstMipMap(CTextureData& Data, int nMipOffset)
{
	uint32 nWidth, nHeight, nNumFaces, nNumMips;
	Data.GetDimensions(nWidth, nHeight, nNumFaces, nNumMips);
	//the compressed formats have blocks of 4x4
	uint32 nMinSize = Data.GetFormat().IsCompressed() ? 4 : 1;
	uint32 nBestMip = 0xFFFFFFFF;
	uint32 nOffset = LTCLAMP(nMipOffset, 0, (int)(nNumMips - 1));
	for(uint32 nCurrMip = 0; nCurrMip < nNumMips; nCurrMip++)
	{
		if(	(nWidth <= MAX_TEXTURE_SIZE) && (nWidth >= nMinSize) &&
			(nHeight <= MAX_TEXTURE_SIZE) && (nHeight >= nMinSize))
		{
			nBestMip = nCurrMip;
			if(nCurrMip >= nOffset)
				return nBestMip;
		}
		nWidth = LTMAX(nWidth >> 1, 1);
		nHeight = LTMAX(nHeight >> 1, 1);
	}
	return nBestMip;
}
static IDirect3DTexture9* d3d_CreateTexture(D3DRender *pRender, CTextureData& Data, int nMipOffset)
{
	D3DFORMAT eFormat;
	if(!PixelFormatToD3DFormat(Data.GetFormat(), eFormat))
		return NULL;
	uint32 nFirstMip = d3d_FindFirstMipMap(Data, nMipOffset);
	if(nFirstMip == 0xFFFFFFFF)
		return NULL;
	uint32 nWidth, nHeight, nDepth, nNumMips, nUnused;
	Data.GetDimensions(nUnused, nUnused, nUnused, nNumMips);
	Data.GetMipDimensions(nFirstMip, nWidth, nHeight, nDepth);
	if((nWidth < 1) || (nHeight < 1))
		return NULL;
	IDirect3DTexture9* pTexture;
	uint32 nMipsToUse = nNumMips - nFirstMip;
	if(pRender->m_pDevice->CreateTexture(nWidth, nHeight, nMipsToUse, 0, eFormat, D3DPOOL_MANAGED, &pTexture, NULL) != D3D_OK)
		return NULL;
	if(!d3d_CopyMipMaps(pTexture, Data, nFirstMip, nMipsToUse))
	{
		SafeRelease(pTexture);
		return NULL;
	}
	return pTexture;
}
// Sets D3D up to use this texture slot.
static void d3d_SetupTextureSlot(D3DRender *pRender, Direct3dTexture *pTexture)
{
	// Move it to the end of the LRU.
	pTexture->m_Link.Remove();
	pRender->m_Textures.AddTail(&pTexture->m_Link);
	pRender->m_pDevice->SetTexture(0, pTexture->m_pTexture);
}
static Direct3dTexture* d3d_SetupNewTexture(D3DRender *pRender, CTexture *pInTexture)
{
	Direct3dTexture *pRet;
	ILTInStream* pStream = dfm_OpenFileRelative(GetFileMgr(), pInTexture->m_pIdent->m_Filename);
	if(!pStream)
		return NULL;
	CTextureData Data;
	if(!LoadDDS(*pStream, Data))
	{
		LTSafeRelease(pStream);
		return NULL;
	}
	LTSafeRelease(pStream);
	IDirect3DTexture9* pTexture = d3d_CreateTexture(pRender, Data, GetApp()->GetOptions().GetDisplayOptions()->GetTextureMipOffset());
	if(!pTexture)
		return NULL;
	// Create the texture.
	pRet = new Direct3dTexture;
	if(!pRet)
	{
		pTexture->Release();
		return NULL;
	}
	pRet->m_Link.SetData(pRet);
	pRet->m_pTexture = pTexture;
	pRet->m_pSystemTexture = pInTexture;
	pRet->m_nBindingNumber = pRender->m_BindingNumber;
	pInTexture->m_Bindings[pRender->m_BindingNumber] = pRet;
	pRender->m_Textures.AddTail(&pRet->m_Link);
	return pRet;
}
// ------------------------------------------------------------------------ //
// Interface functions.
// ------------------------------------------------------------------------ //
BOOL d3d_SetupPolyTexture(D3DRender *pRender, DFileIdent_t *pTextureFile)
{
	CTexture *pSystemTexture;
	Direct3dTexture *pTexture;
	if(!pTextureFile)
	{
		return FALSE;
	}
	// Get the system memory texture in memory.
	pSystemTexture = dib_GetDibTexture(pTextureFile);	
	if(!pSystemTexture)
	{
		return FALSE;
	}
	// Get its binding.
	if(pRender->m_BindingNumber < pSystemTexture->m_nBindings)
	{
		pTexture = (Direct3dTexture*)pSystemTexture->m_Bindings[pRender->m_BindingNumber];
		if(pTexture)
		{
			d3d_SetupTextureSlot(pRender, pTexture);
			return TRUE;
		}
	}
	else
	{
		// Add bindings for it..
		d3d_AddBinding(pRender->m_BindingNumber, pSystemTexture);
	}
	// No binding.. make a Direct3dTexture and get it in texture memory.
	pTexture = d3d_SetupNewTexture(pRender, pSystemTexture);
	if(!pTexture)
		return FALSE;
	d3d_SetupTextureSlot(pRender, pTexture);
	return TRUE;
}
void d3d_UnbindFromTexture(void *pBinding)
{
	d3d_UnloadTexture((Direct3dTexture*)pBinding);
}
void d3d_TermTextureStuff(D3DRender *pRender)
{
	// Unload all the textures.
	LTListIter<Direct3dTexture*> pCur = pRender->m_Textures.Begin();
	while(pCur != pRender->m_Textures.End())
	{
		Direct3dTexture* pTexture = *pCur;
		LTListIter<Direct3dTexture*> pNext = pCur.GetNext();
#line 318
		ASSERT(pTexture->m_nBindingNumber == pRender->m_BindingNumber);
		d3d_UnloadTexture(pTexture);
		pCur = pNext;
	}

	pRender->m_Textures.Clear();
}
