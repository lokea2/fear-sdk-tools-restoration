//------------------------------------------------------------------------------
// ConvertPixels.cpp
//
// (File name reconstructed.)
//------------------------------------------------------------------------------
#include "texpixelformat.h"
#include "texturedata.h"
#include "texpixelconvert.h"
#include <string.h>

bool ConvertPixels(	uint32 nWidth, uint32 nHeight,
					const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
					const CTexPixelFormat& DestFormat, void* pDest, uint32 nDestPitch)
{
	if((SrcFormat.m_eType == eTexPixel_RGB) && (DestFormat.m_eType != eTexPixel_RGB))
	{
		//compressing, this can only be done from a single format
		if(!(SrcFormat == GetDXTPixelFormat()))
		{
			CTextureData Temp;
			if(!Temp.Create2D(GetDXTPixelFormat(), nWidth, nHeight, 1))
				return false;

			uint32 nTempWidth, nTempHeight, nTempPitch;
			void* pTemp;
			if(!Temp.LockSurface(0, 0, nTempWidth, nTempHeight, nTempPitch, pTemp))
				return false;

			if(!ConvertRGBPixels(nWidth, nHeight, SrcFormat, pSrc, nSrcPitch, Temp.GetFormat(), pTemp, nTempPitch))
			{
				Temp.UnlockSurface(0, 0);
				return false;
			}

			bool bResult = ConvertDXTPixels(nWidth, nHeight, Temp.GetFormat(), pTemp, nTempPitch, DestFormat, pDest, nDestPitch);
			Temp.UnlockSurface(0, 0);
			return bResult;
		}

		return ConvertDXTPixels(nWidth, nHeight, SrcFormat, pSrc, nSrcPitch, DestFormat, pDest, nDestPitch);
	}
	else if((SrcFormat.m_eType != eTexPixel_RGB) && (DestFormat.m_eType == eTexPixel_RGB))
	{
		//decompressing, this can only be done to a single format
		if(DestFormat == GetDXTPixelFormat())
			return ConvertDXTPixels(nWidth, nHeight, SrcFormat, pSrc, nSrcPitch, DestFormat, pDest, nDestPitch);

		CTextureData Temp;
		if(!Temp.Create2D(GetDXTPixelFormat(), nWidth, nHeight, 1))
			return false;

		uint32 nTempWidth, nTempHeight, nTempPitch;
		void* pTemp;
		if(!Temp.LockSurface(0, 0, nTempWidth, nTempHeight, nTempPitch, pTemp))
			return false;

		if(!ConvertDXTPixels(nWidth, nHeight, SrcFormat, pSrc, nSrcPitch, Temp.GetFormat(), pTemp, nTempPitch))
		{
			Temp.UnlockSurface(0, 0);
			return false;
		}

		bool bResult = ConvertRGBPixels(nWidth, nHeight, Temp.GetFormat(), pTemp, nTempPitch, DestFormat, pDest, nDestPitch);
		Temp.UnlockSurface(0, 0);
		return bResult;
	}
	else if((SrcFormat.m_eType != eTexPixel_RGB) && (DestFormat.m_eType != eTexPixel_RGB))
	{
		//between two compressed formats
		if(SrcFormat == DestFormat)
		{
			memcpy(pDest, pSrc, SrcFormat.CalcImageSize(nWidth, nHeight));
			return true;
		}

		CTextureData Temp;
		if(!Temp.Create2D(GetDXTPixelFormat(), nWidth, nHeight, 1))
			return false;

		uint32 nTempWidth, nTempHeight, nTempPitch;
		void* pTemp;
		if(!Temp.LockSurface(0, 0, nTempWidth, nTempHeight, nTempPitch, pTemp))
			return false;

		if(!ConvertDXTPixels(nWidth, nHeight, SrcFormat, pSrc, nSrcPitch, Temp.GetFormat(), pTemp, nTempPitch))
		{
			Temp.UnlockSurface(0, 0);
			return false;
		}

		bool bResult = ConvertDXTPixels(nWidth, nHeight, Temp.GetFormat(), pTemp, nTempPitch, DestFormat, pDest, nDestPitch);
		Temp.UnlockSurface(0, 0);
		return bResult;
	}
	else
	{
		//between two uncompressed formats
		return ConvertRGBPixels(nWidth, nHeight, SrcFormat, pSrc, nSrcPitch, DestFormat, pDest, nDestPitch);
	}
}
