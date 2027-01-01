//------------------------------------------------------------------------------
// TexPixelFormat.h
//
// Describes the format of the pixels of a texture: either one of the compressed
// DXT formats or an uncompressed format that is described by its bit masks
// (File and class name reconstructed.)
//------------------------------------------------------------------------------
#ifndef __TEXPIXELFORMAT_H__
#define __TEXPIXELFORMAT_H__

#ifndef __LTBASETYPES_H__
#include <assert.h>
#include "ltbasetypes.h"
#endif

//the types of pixels
enum ETexPixelType
{
	eTexPixel_DXT1,
	eTexPixel_DXT3,
	eTexPixel_DXT5,
	eTexPixel_RGB
};

//the channels of a pixel
enum ETexChannel
{
	eTexChannel_Red,
	eTexChannel_Green,
	eTexChannel_Blue,
	eTexChannel_Alpha,

	NUM_TEXCHANNELS
};

class CTexPixelFormat
{
public:

	CTexPixelFormat();
	explicit CTexPixelFormat(ETexPixelType eType);
	CTexPixelFormat(uint32 nBytesPerPixel, uint32 nRedMask, uint32 nGreenMask, uint32 nBlueMask, uint32 nAlphaMask);

	bool	operator==(const CTexPixelFormat& rhs) const;

	//whether or not this is one of the compressed formats
	bool	IsCompressed() const								{ return m_eType != eTexPixel_RGB; }

	//the size of a 4x4 block of a compressed format, zero for the others
	uint32	GetBlockSize() const;

	//the number of bytes in a row (of pixels or of blocks) and in a complete image
	uint32	CalcPitch(uint32 nWidth) const;
	uint32	CalcImageSize(uint32 nWidth, uint32 nHeight) const;

	//the address of a 4x4 block of a compressed format. The name is ours; that an inlined member with four
	//parameters stands here follows from the order in which VC6 numbers the symbols of DecompressDXT.
	const uint8*	GetBlock(const uint8* pData, uint32 nBlockX, uint32 nFirstBlock, uint32 nBytesPerBlock) const
														{ return pData + (nBlockX * nBytesPerBlock) + (nFirstBlock * nBytesPerBlock); }

	uint32	GetMask(uint32 nChannel) const						{ return m_nMask[nChannel]; }
	uint32	GetBitsPerPixel() const								{ return m_nBytesPerPixel * 8; }
	uint32	GetShift(uint32 nChannel) const						{ return m_nShift[nChannel]; }
	uint32	GetMaxValue(ETexChannel nChannel) const					{ return m_nMask[nChannel] >> m_nShift[nChannel]; }
	uint32	GetValue(uint32 nChannel, uint32 nColor) const		{ return (m_nMask[nChannel] & nColor) >> m_nShift[nChannel]; }

	//converts one channel, or the whole color, from the provided format to this format
	uint32	ConvertChannel(ETexChannel nChannel, CTexPixelFormat SrcFormat, uint32 nColor) const;
	uint32	ConvertColor(CTexPixelFormat SrcFormat, uint32 nColor) const;

	ETexPixelType	m_eType;
	uint32			m_nBytesPerPixel;
	uint32			m_nMask[NUM_TEXCHANNELS];
	uint32			m_nShift[NUM_TEXCHANNELS];
	uint32			m_nBitCount[NUM_TEXCHANNELS];

private:

	void	Init(uint32 nBytesPerPixel, uint32 nRedMask, uint32 nGreenMask, uint32 nBlueMask, uint32 nAlphaMask);
};

inline uint32 CTexPixelFormat::ConvertChannel(ETexChannel nChannel, CTexPixelFormat SrcFormat, uint32 nColor) const
{
	if(SrcFormat.m_nMask[nChannel] == 0)
		return 0;

	uint32 nShift = m_nShift[nChannel];

	return ((((SrcFormat.m_nMask[nChannel] & nColor) >> SrcFormat.m_nShift[nChannel]) * GetMaxValue(nChannel)) / SrcFormat.GetMaxValue(nChannel)) << nShift;
}

inline uint32 CTexPixelFormat::ConvertColor(CTexPixelFormat SrcFormat, uint32 nColor) const
{
	uint32 nRed		= ConvertChannel(eTexChannel_Red, SrcFormat, nColor);
	uint32 nGreen	= ConvertChannel(eTexChannel_Green, SrcFormat, nColor);
	uint32 nBlue	= ConvertChannel(eTexChannel_Blue, SrcFormat, nColor);
	uint32 nAlpha	= ConvertChannel(eTexChannel_Alpha, SrcFormat, nColor);

	return nRed | nGreen | nBlue | nAlpha;
}

//converts an image between any two formats
bool ConvertPixels(	uint32 nWidth, uint32 nHeight,
					const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
					const CTexPixelFormat& DestFormat, void* pDest, uint32 nDestPitch);

#endif
