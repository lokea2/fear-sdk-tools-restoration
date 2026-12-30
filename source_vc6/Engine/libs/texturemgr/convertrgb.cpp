//------------------------------------------------------------------------------
// ConvertRGB.cpp
//
// (File name reconstructed.)
//------------------------------------------------------------------------------
#include "texpixelconvert.h"
#include <string.h>

bool ConvertRGBPixels(	uint32 nWidth, uint32 nHeight,
						const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
						const CTexPixelFormat& DestFormat, void* pDest, uint32 nDestPitch)
{
	if((SrcFormat.m_eType != eTexPixel_RGB) || (DestFormat.m_eType != eTexPixel_RGB))
		return false;

	if(SrcFormat == DestFormat)
	{
		for(uint32 nY = 0; nY < nHeight; nY++)
		{
			memcpy((uint8*)pDest + nY * nDestPitch, (const uint8*)pSrc + nY * nSrcPitch, nWidth * SrcFormat.m_nBytesPerPixel);
		}
		return true;
	}

	uint32 nSrcBytes	= SrcFormat.m_nBytesPerPixel;
	uint32 nDestBytes	= DestFormat.m_nBytesPerPixel;
	uint32 nSrcRowSize	= nWidth * nSrcBytes;

	//determine the values that are needed to convert each channel
	uint32 nSrcMask[NUM_TEXCHANNELS];
	uint32 nSrcShift[NUM_TEXCHANNELS];
	uint32 nDestShift[NUM_TEXCHANNELS];
	uint32 nSrcMax[NUM_TEXCHANNELS];
	uint32 nDestMax[NUM_TEXCHANNELS];

	for(uint32 nChannel = 0; nChannel < NUM_TEXCHANNELS; nChannel++)
	{
		nSrcMask[nChannel]		= SrcFormat.m_nMask[nChannel];
		nSrcShift[nChannel]		= SrcFormat.m_nShift[nChannel];
		nDestShift[nChannel]	= DestFormat.m_nShift[nChannel];
		nSrcMax[nChannel]		= SrcFormat.m_nMask[nChannel] >> SrcFormat.m_nShift[nChannel];
		nDestMax[nChannel]		= DestFormat.m_nMask[nChannel] >> DestFormat.m_nShift[nChannel];

		if((nSrcMask[nChannel] == 0) || (nSrcShift[nChannel] >= 32) || (nDestShift[nChannel] >= 32))
		{
			nSrcMask[nChannel]		= 0;
			nSrcShift[nChannel]		= 0;
			nDestShift[nChannel]	= 0;
			nSrcMax[nChannel]		= 0;
			nDestMax[nChannel]		= 0;
		}

		if(nSrcMax[nChannel] == 0)
		{
			nSrcMax[nChannel]		= 1;
			nDestMax[nChannel]		= 0;
		}
	}

	uint32 nSrcSkip		= nSrcPitch - nSrcRowSize;
	uint32 nDestSkip	= nDestPitch - nWidth * nDestBytes;

	const uint8* pSrcPos	= (const uint8*)pSrc;
	uint8* pDestPos			= (uint8*)pDest;

	for(uint32 nY = 0; nY < nHeight; nY++)
	{
		const uint8* pSrcEnd = pSrcPos + nSrcRowSize;
		while(pSrcPos < pSrcEnd)
		{
			uint32 nColor = 0;
			uint32 nResult = 0;
			memcpy(&nColor, pSrcPos, nSrcBytes);

			for(uint32 nChannel = 0; nChannel < NUM_TEXCHANNELS; nChannel++)
			{
				nResult |= ((((nColor & nSrcMask[nChannel]) >> nSrcShift[nChannel]) * nDestMax[nChannel]) / nSrcMax[nChannel]) << nDestShift[nChannel];
			}

			memcpy(pDestPos, &nResult, nDestBytes);

			pSrcPos		+= nSrcBytes;
			pDestPos	+= nDestBytes;
		}

		pSrcPos		+= nSrcSkip;
		pDestPos	+= nDestSkip;
	}

	return true;
}
