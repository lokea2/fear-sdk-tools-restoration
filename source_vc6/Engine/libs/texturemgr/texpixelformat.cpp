//------------------------------------------------------------------------------
// TexPixelFormat.cpp
//
// (File name reconstructed.)
//------------------------------------------------------------------------------
#include "texpixelformat.h"

//the number of 4x4 blocks that are needed for the given number of pixels
static uint32 GetNumBlocks(uint32 nPixels);

CTexPixelFormat::CTexPixelFormat() :
	m_eType(eTexPixel_RGB)
{
	Init(4, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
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

uint32 CTexPixelFormat::CalcPitch(uint32 nWidth) const
{
	if(m_eType != eTexPixel_RGB)
		return GetNumBlocks(nWidth) * GetBlockSize();

	return ((m_nBytesPerPixel * nWidth + 3) / 4) * 4;
}

static uint32 GetNumBlocks(uint32 nPixels)
{
	return (nPixels + 3) / 4;
}

uint32 CTexPixelFormat::CalcImageSize(uint32 nWidth, uint32 nHeight) const
{
	if(m_eType != eTexPixel_RGB)
		return CalcPitch(nWidth) * GetNumBlocks(nHeight);

	return CalcPitch(nWidth) * nHeight;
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
