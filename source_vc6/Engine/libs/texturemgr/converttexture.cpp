//------------------------------------------------------------------------------
// ConvertTexture.cpp
//
// (File name reconstructed.)
//------------------------------------------------------------------------------
#include "texturedata.h"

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

	for(uint32 nSurface = 0; nSurface < Src.GetNumSurfaces(); nSurface++)
	{
		uint32 nSrcWidth, nSrcHeight, nSrcPitch;
		void* pSrc;
		if(!Src.LockSurface(nSurface, nSrcWidth, nSrcHeight, nSrcPitch, pSrc))
			return false;

		uint32 nDestWidth, nDestHeight, nDestPitch;
		void* pDest;
		if(!Dest.LockSurface(nSurface, nDestWidth, nDestHeight, nDestPitch, pDest))
		{
			Src.UnlockSurface(nSurface);
			return false;
		}

		bool bResult = ConvertPixels(	nSrcWidth, nSrcHeight,
										Src.GetFormat(), pSrc, nSrcPitch,
										Dest.GetFormat(), pDest, nDestPitch);

		Src.UnlockSurface(nSurface);
		Dest.UnlockSurface(nSurface);

		if(!bResult)
			return false;
	}

	return true;
}
