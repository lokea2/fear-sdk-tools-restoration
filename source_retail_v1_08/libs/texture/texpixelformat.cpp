//------------------------------------------------------------------------------
// TexPixelFormat.cpp
//
// (File and class name reconstructed.)
//------------------------------------------------------------------------------
#include "texpixelformat.h"
#include "texturedata.h"
#include "texpixelconvert.h"
#include <string.h>

//the number of 4x4 blocks that are needed for the given number of pixels
static uint32 GetNumBlocks(uint32 nPixels)
{
	return (nPixels + 3) / 4;
}

CTexPixelFormat::CTexPixelFormat() :
	m_eType(eTexPixel_RGB)
{
	*this = ARGB8888();
}

uint32 CTexPixelFormat::GetBlockSize() const
{
	switch(m_eType)
	{
	case eTexPixel_DXT1:
		return 8;
	case eTexPixel_DXT3:
		return 16;
	case eTexPixel_DXT5:
		return 16;
	}

	return 0;
}

void CTexPixelFormat::Init(uint32 nBytesPerPixel, uint32 nRedMask, uint32 nGreenMask, uint32 nBlueMask, uint32 nAlphaMask)
{
	m_nBytesPerPixel				= nBytesPerPixel;
	m_nMask[eTexChannel_Red]		= nRedMask;
	m_nMask[eTexChannel_Green]		= nGreenMask;
	m_nMask[eTexChannel_Blue]		= nBlueMask;
	m_nMask[eTexChannel_Alpha]		= nAlphaMask;

	//every bit belongs to one channel only
	uint32 nUsedBits = 0;

	for(uint32 nChannel = 0; nChannel < NUM_TEXCHANNELS; nChannel++)
	{
		uint32 nMask = m_nMask[nChannel] & ~nUsedBits;
		nUsedBits |= nMask;

		m_nBitCount[nChannel]	= 0;
		m_nShift[nChannel]		= 0;

		for(uint32 nBit = 0; nBit < 32; nBit++)
		{
			if(nMask & (1 << nBit))
			{
				if(m_nBitCount[nChannel] == 0)
					m_nShift[nChannel] = nBit;

				m_nBitCount[nChannel]++;
			}
		}
	}
}

CTexPixelFormat::CTexPixelFormat(uint32 nBytesPerPixel, uint32 nRedMask, uint32 nGreenMask, uint32 nBlueMask, uint32 nAlphaMask) :
	m_eType(eTexPixel_RGB)
{
	Init(nBytesPerPixel, nRedMask, nGreenMask, nBlueMask, nAlphaMask);
}

CTexPixelFormat::CTexPixelFormat(ETexPixelType eType) :
	m_eType(eType)
{
	Init(0, 0, 0, 0, 0);
}

bool CTexPixelFormat::operator==(const CTexPixelFormat& rhs) const
{
	if(m_eType != eTexPixel_RGB)
		return m_eType == rhs.m_eType;

	return	(m_nBytesPerPixel == rhs.m_nBytesPerPixel) &&
			(m_nMask[eTexChannel_Red] == rhs.m_nMask[eTexChannel_Red]) &&
			(m_nMask[eTexChannel_Green] == rhs.m_nMask[eTexChannel_Green]) &&
			(m_nMask[eTexChannel_Blue] == rhs.m_nMask[eTexChannel_Blue]) &&
			(m_nMask[eTexChannel_Alpha] == rhs.m_nMask[eTexChannel_Alpha]);
}

uint32 CTexPixelFormat::CalcPitch(uint32 nWidth) const
{
	if(m_eType != eTexPixel_RGB)
		return GetNumBlocks(nWidth) * GetBlockSize();

	return ((m_nBytesPerPixel * nWidth + 3) / 4) * 4;
}

uint32 CTexPixelFormat::CalcImageSize(uint32 nWidth, uint32 nHeight) const
{
	if(m_eType != eTexPixel_RGB)
		return CalcPitch(nWidth) * GetNumBlocks(nHeight);

	return CalcPitch(nWidth) * nHeight;
}

bool ConvertPixels(	uint32 nWidth, uint32 nHeight,
					const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
					const CTexPixelFormat& DestFormat, void* pDest, uint32 nDestPitch)
{
	if((SrcFormat.m_eType == eTexPixel_RGB) && (DestFormat.m_eType != eTexPixel_RGB))
	{
		//compressing, this can only be done from a single format
		if(SrcFormat == GetDXTPixelFormat())
			return ConvertDXTPixels(nWidth, nHeight, SrcFormat, pSrc, nSrcPitch, DestFormat, pDest, nDestPitch);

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
