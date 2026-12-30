//------------------------------------------------------------------------------
// TextureUtil.cpp
//
// Conversion of complete textures and creation of their mip maps
// (File name reconstructed.)
//------------------------------------------------------------------------------
#include "texturedata.h"
#include "ltmath.h"

bool ConvertTexture(CTextureData& Src, const CTexPixelFormat& Format, CTextureData& Dest)
{
	uint32 nWidth, nHeight, nSlices, nMipMaps;
	Src.GetDimensions(nWidth, nHeight, nSlices, nMipMaps);

	switch(Src.GetType())
	{
	case eTexture_2D:
		if(!Dest.Create2D(Format, nWidth, nHeight, nMipMaps))
			return false;
		break;
	case eTexture_CubeMap:
		if(!Dest.CreateCubeMap(Format, nWidth, nMipMaps))
			return false;
		break;
	case eTexture_Volume:
		if(!Dest.CreateVolume(Format, nWidth, nHeight, nSlices, nMipMaps))
			return false;
		break;
	default:
		return false;
	}

	//the new format can have another number of mip maps
	uint32 nSrcMips		= nSlices ? (Src.GetNumSurfaces() / nSlices) : 1;
	uint32 nDestMips	= nSlices ? (Dest.GetNumSurfaces() / nSlices) : 1;
	uint32 nMips		= LTMIN(nSrcMips, nDestMips);

	for(uint32 nSlice = 0; nSlice < nSlices; nSlice++)
	{
		for(uint32 nMip = 0; nMip < nMips; nMip++)
		{
			uint32 nSrcWidth, nSrcHeight, nSrcPitch;
			void* pSrc;
			if(!Src.LockSurface(nSlice * nSrcMips + nMip, nSrcWidth, nSrcHeight, nSrcPitch, pSrc))
				return false;

			uint32 nDestWidth, nDestHeight, nDestPitch;
			void* pDest;
			if(!Dest.LockSurface(nSlice * nDestMips + nMip, nDestWidth, nDestHeight, nDestPitch, pDest))
			{
				Src.UnlockSurface(nSlice * nSrcMips + nMip);
				return false;
			}

			bool bResult = ConvertPixels(nSrcWidth, nSrcHeight, Src.GetFormat(), pSrc, nSrcPitch, Dest.GetFormat(), pDest, nDestPitch);

			Src.UnlockSurface(nSlice * nSrcMips + nMip);
			Dest.UnlockSurface(nSlice * nDestMips + nMip);

			if(!bResult)
				return false;
		}
	}

	return true;
}

bool ConvertTexture(CTextureData& Texture, const CTexPixelFormat& Format)
{
	if(Format == Texture.GetFormat())
		return true;

	CTextureData Converted;
	if(!ConvertTexture(Texture, Format, Converted))
		return false;

	if(!Texture.Swap(Converted))
		return false;

	return true;
}

//builds a mip map from the one above it with a box filter
static bool GenerateMipMap(CTextureData& Texture, uint32 nSlice, uint32 nMipMap)
{
	if(nMipMap == 0)
		return false;

	uint32 nSrcWidth, nSrcHeight, nSrcPitch;
	uint8* pSrc;
	if(!Texture.LockSurface(nSlice, nMipMap - 1, nSrcWidth, nSrcHeight, nSrcPitch, (void*&)pSrc))
		return false;

	uint32 nDestWidth, nDestHeight, nDestPitch;
	uint8* pDest;
	if(!Texture.LockSurface(nSlice, nMipMap, nDestWidth, nDestHeight, nDestPitch, (void*&)pDest))
	{
		Texture.UnlockSurface(nSlice, nMipMap - 1);
		return false;
	}

	uint32 nSrcStep	= nSrcPitch * 2;
	uint8* pSrcPos	= pSrc;
	uint8* pDestPos	= pDest;

	if(nSrcWidth == 1)
	{
		for(uint32 nY = 0; nY < nDestHeight; nY++)
		{
			pDestPos[0] = (uint8)(((uint32)pSrcPos[0] + (uint32)pSrcPos[nSrcPitch + 0]) / 2);
			pDestPos[1] = (uint8)(((uint32)pSrcPos[1] + (uint32)pSrcPos[nSrcPitch + 1]) / 2);
			pDestPos[2] = (uint8)(((uint32)pSrcPos[2] + (uint32)pSrcPos[nSrcPitch + 2]) / 2);
			pDestPos[3] = (uint8)(((uint32)pSrcPos[3] + (uint32)pSrcPos[nSrcPitch + 3]) / 2);
			pDestPos += nDestPitch;
			pSrcPos += nSrcStep;
		}
	}
	else if(nSrcHeight == 1)
	{
		for(uint32 nX = 0; nX < nDestWidth; nX++)
		{
			pDestPos[0] = (uint8)(((uint32)pSrcPos[0] + (uint32)pSrcPos[4]) / 2);
			pDestPos[1] = (uint8)(((uint32)pSrcPos[1] + (uint32)pSrcPos[5]) / 2);
			pDestPos[2] = (uint8)(((uint32)pSrcPos[2] + (uint32)pSrcPos[6]) / 2);
			pDestPos[3] = (uint8)(((uint32)pSrcPos[3] + (uint32)pSrcPos[7]) / 2);
			pDestPos += 4;
			pSrcPos += 8;
		}
	}
	else
	{
		for(uint32 nY = 0; nY < nDestHeight; nY++)
		{
			pDestPos	= pDest + nY * nDestPitch;
			pSrcPos	= pSrc + nY * nSrcStep;
			for(uint32 nX = 0; nX < nDestWidth; nX++)
			{
				pDestPos[0] = (uint8)(((uint32)pSrcPos[0] + (uint32)pSrcPos[4] + (uint32)pSrcPos[nSrcPitch + 0] + (uint32)pSrcPos[nSrcPitch + 4]) / 4);
				pDestPos[1] = (uint8)(((uint32)pSrcPos[1] + (uint32)pSrcPos[5] + (uint32)pSrcPos[nSrcPitch + 1] + (uint32)pSrcPos[nSrcPitch + 5]) / 4);
				pDestPos[2] = (uint8)(((uint32)pSrcPos[2] + (uint32)pSrcPos[6] + (uint32)pSrcPos[nSrcPitch + 2] + (uint32)pSrcPos[nSrcPitch + 6]) / 4);
				pDestPos[3] = (uint8)(((uint32)pSrcPos[3] + (uint32)pSrcPos[7] + (uint32)pSrcPos[nSrcPitch + 3] + (uint32)pSrcPos[nSrcPitch + 7]) / 4);
				pDestPos += 4;
				pSrcPos += 8;
			}
		}
	}

	Texture.UnlockSurface(nSlice, nMipMap - 1);
	Texture.UnlockSurface(nSlice, nMipMap);
	return true;
}

//builds a layer of the mip map of a volume texture from two layers of the one above it
static bool GenerateVolumeMipMap(CTextureData& Texture, uint32 nMipMap, uint32 nSrcSlice1, uint32 nSrcSlice2, uint32 nDestSlice)
{
	if(nMipMap == 0)
		return false;

	uint32 nSrcWidth, nSrcHeight, nSrcPitch1, nSrcPitch2;
	uint8* pSrc1;
	uint8* pSrc2;
	if(!Texture.LockSurface(nSrcSlice1, nMipMap - 1, nSrcWidth, nSrcHeight, nSrcPitch1, (void*&)pSrc1))
		return false;

	uint32 nSrcWidth2, nSrcHeight2;
	if(!Texture.LockSurface(nSrcSlice2, nMipMap - 1, nSrcWidth2, nSrcHeight2, nSrcPitch2, (void*&)pSrc2))
	{
		Texture.UnlockSurface(nSrcSlice1, nMipMap - 1);
		return false;
	}

	uint32 nDestWidth, nDestHeight, nDestPitch;
	uint8* pDest;
	if(!Texture.LockSurface(nDestSlice, nMipMap, nDestWidth, nDestHeight, nDestPitch, (void*&)pDest))
	{
		Texture.UnlockSurface(nSrcSlice1, nMipMap - 1);
		Texture.UnlockSurface(nSrcSlice2, nMipMap - 1);
		return false;
	}

	uint8* pSrcPos1	= pSrc1;
	uint8* pSrcPos2	= pSrc2;
	uint8* pDestPos	= pDest;

	if(nSrcWidth == 1)
	{
		for(uint32 nY = 0; nY < nDestHeight; nY++)
		{
			pDestPos[0] = (uint8)(((uint32)pSrcPos1[0] + (uint32)pSrcPos2[0] + (uint32)pSrcPos1[nSrcPitch1 + 0] + (uint32)pSrcPos2[nSrcPitch2 + 0]) / 4);
			pDestPos[1] = (uint8)(((uint32)pSrcPos1[1] + (uint32)pSrcPos2[1] + (uint32)pSrcPos1[nSrcPitch1 + 1] + (uint32)pSrcPos2[nSrcPitch2 + 1]) / 4);
			pDestPos[2] = (uint8)(((uint32)pSrcPos1[2] + (uint32)pSrcPos2[2] + (uint32)pSrcPos1[nSrcPitch1 + 2] + (uint32)pSrcPos2[nSrcPitch2 + 2]) / 4);
			pDestPos[3] = (uint8)(((uint32)pSrcPos1[3] + (uint32)pSrcPos2[3] + (uint32)pSrcPos1[nSrcPitch1 + 3] + (uint32)pSrcPos2[nSrcPitch2 + 3]) / 4);
			pDestPos += nDestPitch;
			pSrcPos1 += nSrcPitch1 * 2;
			pSrcPos2 += nSrcPitch2 * 2;
		}
	}
	else if(nSrcHeight == 1)
	{
		for(uint32 nX = 0; nX < nDestWidth; nX++)
		{
			pDestPos[0] = (uint8)(((uint32)pSrcPos1[0] + (uint32)pSrcPos1[4] + (uint32)pSrcPos2[0] + (uint32)pSrcPos2[4]) / 4);
			pDestPos[1] = (uint8)(((uint32)pSrcPos1[1] + (uint32)pSrcPos1[5] + (uint32)pSrcPos2[1] + (uint32)pSrcPos2[5]) / 4);
			pDestPos[2] = (uint8)(((uint32)pSrcPos1[2] + (uint32)pSrcPos1[6] + (uint32)pSrcPos2[2] + (uint32)pSrcPos2[6]) / 4);
			pDestPos[3] = (uint8)(((uint32)pSrcPos1[3] + (uint32)pSrcPos1[7] + (uint32)pSrcPos2[3] + (uint32)pSrcPos2[7]) / 4);
			pDestPos += 4;
			pSrcPos1 += 8;
			pSrcPos2 += 8;
		}
	}
	else
	{
		for(uint32 nY = 0; nY < nDestHeight; nY++)
		{
			pDestPos	= pDest + nY * nDestPitch;
			pSrcPos1	= pSrc1 + nY * nSrcPitch1 * 2;
			pSrcPos2	= pSrc2 + nY * nSrcPitch2 * 2;
			for(uint32 nX = 0; nX < nDestWidth; nX++)
			{
				pDestPos[0] = (uint8)((	(uint32)pSrcPos1[0] + (uint32)pSrcPos1[4] + (uint32)pSrcPos1[nSrcPitch1 + 0] + (uint32)pSrcPos1[nSrcPitch1 + 4] +
										(uint32)pSrcPos2[0] + (uint32)pSrcPos2[4] + (uint32)pSrcPos2[nSrcPitch2 + 0] + (uint32)pSrcPos2[nSrcPitch2 + 4]) / 8);
				pDestPos[1] = (uint8)((	(uint32)pSrcPos1[1] + (uint32)pSrcPos1[5] + (uint32)pSrcPos1[nSrcPitch1 + 1] + (uint32)pSrcPos1[nSrcPitch1 + 5] +
										(uint32)pSrcPos2[1] + (uint32)pSrcPos2[5] + (uint32)pSrcPos2[nSrcPitch2 + 1] + (uint32)pSrcPos2[nSrcPitch2 + 5]) / 8);
				pDestPos[2] = (uint8)((	(uint32)pSrcPos1[2] + (uint32)pSrcPos1[6] + (uint32)pSrcPos1[nSrcPitch1 + 2] + (uint32)pSrcPos1[nSrcPitch1 + 6] +
										(uint32)pSrcPos2[2] + (uint32)pSrcPos2[6] + (uint32)pSrcPos2[nSrcPitch2 + 2] + (uint32)pSrcPos2[nSrcPitch2 + 6]) / 8);
				pDestPos[3] = (uint8)((	(uint32)pSrcPos1[3] + (uint32)pSrcPos1[7] + (uint32)pSrcPos1[nSrcPitch1 + 3] + (uint32)pSrcPos1[nSrcPitch1 + 7] +
										(uint32)pSrcPos2[3] + (uint32)pSrcPos2[7] + (uint32)pSrcPos2[nSrcPitch2 + 3] + (uint32)pSrcPos2[nSrcPitch2 + 7]) / 8);
				pDestPos += 4;
				pSrcPos1 += 8;
				pSrcPos2 += 8;
			}
		}
	}

	return true;
}

bool GenerateMipMaps(CTextureData& Texture)
{
	if(Texture.GetNumLocks() > 0)
		return false;

	//the filter works on 32 bit colors
	CTexPixelFormat OriginalFormat = Texture.GetFormat();
	if(!ConvertTexture(Texture, CTexPixelFormat::ARGB8888()))
		return false;

	uint32 nWidth, nHeight, nSlices, nMipMaps;
	Texture.GetDimensions(nWidth, nHeight, nSlices, nMipMaps);

	switch(Texture.GetType())
	{
	case eTexture_2D:
	case eTexture_CubeMap:
		{
			for(uint32 nSlice = 0; nSlice < nSlices; nSlice++)
			{
				for(uint32 nMipMap = 1; nMipMap < nMipMaps; nMipMap++)
				{
					if(!GenerateMipMap(Texture, nSlice, nMipMap))
						return false;
				}
			}
		}
		break;
	case eTexture_Volume:
		{
			uint32 nSrcSlices = nSlices;
			for(uint32 nMipMap = 1; nMipMap < nMipMaps; nMipMap++)
			{
				if(nSrcSlices == 1)
				{
					GenerateMipMap(Texture, 0, nMipMap);
				}
				else
				{
					for(uint32 nSlice = 0; nSlice < nSrcSlices; nSlice += 2)
						GenerateVolumeMipMap(Texture, nMipMap, nSlice, nSlice + 1, nSlice / 2);
				}

				nSrcSlices = LTMAX(1, nSrcSlices >> 1);
			}
		}
		break;
	}

	return ConvertTexture(Texture, OriginalFormat);
}
