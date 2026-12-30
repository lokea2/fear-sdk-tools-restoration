//------------------------------------------------------------------
//
//	FILE	  : Texture.cpp
//
//	PURPOSE	  : Implements the CTexture class and its support stuff.
//
//	CREATED	  : October 15 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

// Includes....
#include "bdefs.h"
#include "texture.h"
#include "dedit.h"
#include "editprojectmgr.h"
#include "d_filemgr.h"
#include "optionsdisplay.h"
#include "texturedata.h"
#include "ddsfile.h"
#include "iltinstream.h"
#include "iltoutstream.h"
#include "iltoutconverter.h"
#include "load_pcx.h"

extern ILTInStream* OpenInFile(const char* pszFilename);
extern void d3d_UnbindFromTexture(void *pBinding);

DWORD g_TextureMemory = 0;
LTList<CTexture*> g_Textures;
// Frees textures from the head of g_Textures until g_TextureMemory < wantedVal.
static void dib_FreeTextures(DWORD wantedVal)
{
	while(g_TextureMemory > wantedVal)
	{
		if(g_Textures.IsEmpty())
		{
			AddDebugMessage("Internal error in texture list!");
			return;
		}

		dib_DestroyDibTexture(g_Textures.Begin()->GetData());
	}
}

void dib_EnforceTextureCacheSize()
{
	dib_FreeTextures(GetApp()->GetOptions().GetDisplayOptions()->GetTextureCacheMB() * 1024 * 1024);
}

void dib_FreeAllTextures()
{
	dib_FreeTextures(0);
}

CTexture* dib_LoadMipmap(ILTInStream *pStream, int iMipmap)
{
	CTextureData Texture;
	if(!LoadDDS(*pStream, Texture))
		return NULL;

	uint32 nWidth, nHeight, nSlices, nMipMaps;
	Texture.GetDimensions(nWidth, nHeight, nSlices, nMipMaps);

	// Make sure the mipmap is valid.
	iMipmap = LTCLAMP(iMipmap, 0, LTMAX(1, nMipMaps) - 1);

	uint32 nMipWidth = nWidth >> iMipmap;
	uint32 nMipHeight = nHeight >> iMipmap;

	CDib* pDib = GetProject()->GetDibMgr()->AddDib(nMipWidth, -(int)nMipHeight, 16, 0);
	if(!pDib)
		return NULL;

	CTexture* pTexture = new CTexture;
	if(!pTexture)
	{
		GetProject()->GetDibMgr()->RemoveDib(pDib);
		return NULL;
	}

	pTexture->m_Bindings = NULL;
	pTexture->m_nBindings = 0;
	pTexture->m_pDib = pDib;

	uint32 nSurfaceWidth, nSurfaceHeight, nPitch;
	void* pData;
	if(!Texture.LockSurface(0, iMipmap, nSurfaceWidth, nSurfaceHeight, nPitch, pData))
	{
		delete pTexture;
		GetProject()->GetDibMgr()->RemoveDib(pDib);
		return NULL;
	}

	// Convert the data.
	CTexPixelFormat Format = CTexPixelFormat::RGB555();
	ConvertPixels(	nSurfaceWidth, nSurfaceHeight,
					Texture.GetFormat(), pData, Texture.GetFormat().CalcPitch(nSurfaceWidth),
					Format, pDib->GetBuf16(), Format.CalcPitch(nSurfaceWidth));
	Texture.UnlockSurface(0, iMipmap);

	// Determine the size of the texture, including all of the mipmaps
	uint32 nTextureSize = 0;
	void* pTextureData = NULL;
	if(Texture.LockData(pTextureData, nTextureSize))
	{
		pTexture->m_MemorySize = nTextureSize;
		Texture.UnlockData();
	}
	else
	{
		pTexture->m_MemorySize = 0;
	}

	// Free up older textures
	pTexture->m_MemoryUse = nMipWidth * nMipHeight * 2;
	g_TextureMemory += pTexture->m_MemoryUse;
	dib_EnforceTextureCacheSize();

	// Put it at the end of the textures list.
	pTexture->m_Link.SetData(pTexture);
	g_Textures.AddTail(&pTexture->m_Link);
	return pTexture;
}

CTexture* dib_LoadMipmap(struct DFileIdent_t *pIdent, int iMipmap)
{
	CString fullName = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);

	ILTInStream* pStream = OpenInFile(fullName);
	if(!pStream)
	{
		AddDebugMessage("Unable to open texture file: %s.", fullName);
		return NULL;
	}

	CTexture* pTexture = dib_LoadMipmap(pStream, iMipmap);
	pStream->Release();
	return pTexture;
}





























CTexture* dib_GetDibTexture(struct DFileIdent_t *pIdent)
{
	// Quick check to see if it's already loaded.
	if(!pIdent)
		return NULL;

	if(pIdent->m_UserType == DFileIdent::USER_TEXTURE)
		return (CTexture*)pIdent->m_pUser;

	if(pIdent->m_UserType != DFileIdent::USER_NONE)
	{
		LTERROR("Error: Found a texture file associated with a different type of file!");
		return NULL;
	}

	CTexture* pTexture = dib_LoadMipmap(pIdent, GetApp()->GetOptions().GetDisplayOptions()->GetTextureMipOffset());

	// Bind the texture to the file.
	pIdent->m_pUser = pTexture;
	pIdent->m_UserType = DFileIdent::USER_TEXTURE;

	if(pTexture)
		pTexture->m_pIdent = pIdent;

	return pTexture;
}



void dib_DestroyDibTexture(CTexture *pTexture)
{
	// Remove it from the global list.
	ASSERT(g_TextureMemory >= pTexture->m_MemoryUse);
	g_TextureMemory -= pTexture->m_MemoryUse;
	pTexture->m_Link.Remove();

 	// Unbind all the bindings.
 	for(uint32 i=0; i < pTexture->m_nBindings; i++)
 	{
 		if(pTexture->m_Bindings[i])
 			d3d_UnbindFromTexture(pTexture->m_Bindings[i]);
 	}

 	if(pTexture->m_Bindings)
 	{
 		dfree(pTexture->m_Bindings);
 	}

	if(pTexture->m_pIdent)
	{
		pTexture->m_pIdent->m_pUser = NULL;
		pTexture->m_pIdent->m_UserType = DFileIdent::USER_NONE;
	}

	GetProject()->GetDibMgr()->RemoveDib( pTexture->m_pDib );
	delete pTexture;
}


bool SaveTextureAsTga(ILTInStream& InFile, ILTOutStream& OutFile)
{
	CTextureData Texture;
	if(!LoadDDS(InFile, Texture))
		return false;

	if(!ConvertTexture(Texture, CTexPixelFormat::ARGB8888()))
		return false;

	uint32 nWidth, nHeight, nPitch;
	void* pData;
	if(!Texture.LockSurface(0, 0, nWidth, nHeight, nPitch, pData))
		return false;

	TGAHeader hdr;
	memset(&hdr, 0, sizeof(hdr));
	hdr.m_Width			= (uint16)nWidth;
	hdr.m_Height		= (uint16)nHeight;
	hdr.m_PixelDepth	= 32;
	hdr.m_ImageType		= 2;
	OutFile.Write(&hdr, sizeof(hdr));

	// The rows are stored from the bottom to the top
	for(uint32 nY = 0; nY < nHeight; nY++)
	{
		const uint8* pRow = (uint8*)pData + (nHeight - nY - 1) * nPitch;
		uint32 nRowSize = Texture.GetFormat().m_nBytesPerPixel * nWidth;
		OutFile.Write(pRow, nRowSize);
	}

	Texture.UnlockSurface(0, 0);
	return true;
}

void ChannelToMask(uint32 nChannel, uint32& nMask, uint32& nShift)
{
	switch(nChannel)
	{
		//red
	case 0:	nMask = 0x00FF0000;	nShift = 16; break;
		//green
	case 1:	nMask = 0x0000FF00;	nShift = 8; break;
		//blue
	case 2:	nMask = 0x000000FF;	nShift = 0; break;
		//alpha
	case 3:	nMask = 0xFF000000;	nShift = 24; break;
		//invalid channel, so just make it so the mask will always be 0
	default:
		nMask = 0; nShift = 0;
	}
}

uint32 WrapVal(uint32 nVal, int32 nInc, uint32 nMax)
{
	return (uint32)((nVal + nMax + nInc) % nMax);
}

bool SavePcxAsTexture(LoadedBitmap* pPcx, ILTOutConverter* pFile)
{
	CTexPixelFormat Format;
	CTextureData Texture;
	if(!Texture.Create2D(Format, pPcx->m_Width, pPcx->m_Height, 0))
		return false;

	uint32 nWidth, nHeight, nPitch;
	void* pData;
	if(!Texture.LockSurface(0, 0, nWidth, nHeight, nPitch, pData))
		return false;

	// Convert the data.
	CTexPixelFormat SrcFormat(	pPcx->m_Format.GetNumPixelBytes(), pPcx->m_Format.m_Masks[CP_RED], pPcx->m_Format.m_Masks[CP_GREEN],
								pPcx->m_Format.m_Masks[CP_BLUE], pPcx->m_Format.m_Masks[CP_ALPHA]);
	ConvertPixels(nWidth, nHeight, SrcFormat, pPcx->m_Data.GetArray(), pPcx->m_Pitch, Texture.GetFormat(), pData, nPitch);

	Texture.UnlockSurface(0, 0);

	// Generate mipmaps.
	if(!GenerateMipMaps(Texture))
		return false;

	return SaveDDS(Texture, *pFile);
}

bool SaveCubeMap(LoadedBitmap* pBitmaps, ILTOutConverter* pFile)
{
	CTextureData Texture;
	if(!Texture.CreateCubeMap(CTexPixelFormat::ARGB8888(), pBitmaps->m_Width, 0))
		return false;

	for(uint32 nFace = 0; nFace < 6; nFace++)
	{
		uint32 nWidth, nHeight, nPitch;
		void* pData;
		if(!Texture.LockSurface(nFace, 0, nWidth, nHeight, nPitch, pData))
			return false;

		LoadedBitmap* pCurr = &pBitmaps[nFace];

		CTexPixelFormat SrcFormat(	pCurr->m_Format.GetNumPixelBytes(), pCurr->m_Format.m_Masks[CP_RED], pCurr->m_Format.m_Masks[CP_GREEN],
									pCurr->m_Format.m_Masks[CP_BLUE], pCurr->m_Format.m_Masks[CP_ALPHA]);
		ConvertPixels(nWidth, nHeight, SrcFormat, pCurr->m_Data.GetArray(), pCurr->m_Pitch, Texture.GetFormat(), pData, nPitch);

		Texture.UnlockSurface(nFace, 0);
	}

	if(!GenerateMipMaps(Texture))
		return false;

	return SaveDDS(Texture, *pFile);
}

//given a mip map, it will take it and convert it into a bumpmap, possibly with luminance information
void ConvertToNormalMap(uint32 nWidth, uint32 nHeight, uint32 nPitch, uint8* pData, uint32 nHeightChannel, bool bAlpha, uint32 nAlphaChannel, float fHeightScale)
{
	//alright, first off, create our working buffer
	uint8* pHeights		= new uint8[nWidth * nHeight];
	uint8* pAlpha		= new uint8[nWidth * nHeight];

	//check it
	if(!pHeights || !pAlpha)
	{
		//clean up in case one worked and the other didn't
		delete [] pHeights;
		delete [] pAlpha;
		return;
	}

	//convert our channels into a mask
	uint32 nHeightMask, nHeightShift;
	ChannelToMask(nHeightChannel, nHeightMask, nHeightShift);
	
	uint32 nAlphaMask, nAlphaShift;
	ChannelToMask(nAlphaChannel, nAlphaMask, nAlphaShift);

	//extract out our height and luminance channels
	uint32 nX, nY;
	for(nY = 0; nY < nHeight; nY++)
	{
		uint32* pInRow		= (uint32*)(pData + nY * nPitch);
		uint8* pOutHeight	= pHeights + nY * nWidth;
		uint8* pOutAlpha	= pAlpha + nY * nWidth;

		for(nX = 0; nX < nWidth; nX++)
		{
			pOutHeight[nX]	= (pInRow[nX] & nHeightMask) >> nHeightShift;
			pOutAlpha[nX]	= (pInRow[nX] & nAlphaMask) >> nAlphaShift;
		}
	}

	int32 nXOff[8] =	{	-1, 0, 1, 1, 1, 0, -1, -1 };
	int32 nYOff[8] =	{	-1, -1, -1, 0, 1, 1, 1, 0 };

	int32 nDXFilter[8] =	{ -1, -2, -1, 0, 1, 2, 1, 0 };
	int32 nDYFilter[8] =	{ -1, 0, 1, 2, 1, 0, -1, -2 };

//	int32 nZOff[8];

	uint32 nCurrSample;

	for(nY = 0; nY < nHeight; nY++)
	{
		uint32* pOutRow = (uint32*)(pData + nY * nPitch);

		for(nX = 0; nX < nWidth; nX++)
		{
			float fCurrHgtScale = pHeights[nY * nWidth + nX] * fHeightScale;

			//now we can generate the normal
			LTVector vNormal(0, 0, 1.0f);

			static const uint32 knFilterSize = 1;

			for(int32 nKernel = 1; nKernel <= knFilterSize; nKernel++)
			{
				//build up all the heights for this 
				for(nCurrSample = 0; nCurrSample < 8; nCurrSample++)
				{
					float fHeight = pHeights[WrapVal(nY, nYOff[nCurrSample] * nKernel, nHeight) * nWidth + WrapVal(nX, nXOff[nCurrSample] * nKernel, nWidth)] * fHeightScale / 255.0f;
					vNormal.x -= nDXFilter[nCurrSample] * fHeight;
					vNormal.y -= nDYFilter[nCurrSample] * fHeight;
				}
			}

			//normalize this normal which will effectively average it out
			vNormal.Normalize();
			
			//we now need to write out this vector
			uint32 nR = (uint8)(vNormal.x * 127.0f + 128.0f);
			uint32 nG = (uint8)(vNormal.z * 127.0f + 128.0f);
			uint32 nB = (uint8)(vNormal.y * 127.0f + 128.0f);

			pOutRow[nX] = (nR << 16) | (nG << 8) | (nB << 0);
		}

		//add on the alpha if we need to
		if(bAlpha)
		{
			for(nX = 0; nX < nWidth; nX++)
			{
				pOutRow[nX] |= (uint32)(pAlpha[nY * nWidth + nX]) << 24;
			}
		}
	}

	//success, clean up
	delete [] pHeights;
	delete [] pAlpha;
}

bool SaveNormalMap(LoadedBitmap* pBitmap, ILTOutConverter* pFile, uint32 nHeightChannel, bool bAlpha, uint32 nAlphaChannel, float fHeightScale)
{
	CTextureData Texture;
	if(!Texture.Create2D(CTexPixelFormat::ARGB8888(), pBitmap->m_Width, pBitmap->m_Height, 0))
		return false;

	uint32 nWidth, nHeight, nPitch;
	void* pData;
	if(!Texture.LockSurface(0, 0, nWidth, nHeight, nPitch, pData))
		return false;

	CTexPixelFormat SrcFormat(	pBitmap->m_Format.GetNumPixelBytes(), pBitmap->m_Format.m_Masks[CP_RED], pBitmap->m_Format.m_Masks[CP_GREEN],
								pBitmap->m_Format.m_Masks[CP_BLUE], pBitmap->m_Format.m_Masks[CP_ALPHA]);
	ConvertPixels(nWidth, nHeight, SrcFormat, pBitmap->m_Data.GetArray(), pBitmap->m_Pitch, Texture.GetFormat(), pData, nPitch);

	// handle the conversion from color data to normal map data
	ConvertToNormalMap(nWidth, nHeight, nPitch, (uint8*)pData, nHeightChannel, bAlpha, nAlphaChannel, fHeightScale);

	Texture.UnlockSurface(0, 0);

	if(!GenerateMipMaps(Texture))
		return false;

	return SaveDDS(Texture, *pFile);
}
