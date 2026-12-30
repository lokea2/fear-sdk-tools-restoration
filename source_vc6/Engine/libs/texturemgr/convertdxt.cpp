//------------------------------------------------------------------------------
// ConvertDXT.cpp
//
// (File name reconstructed. The decompression comes from ConvertDXTGeneric and
// the compression from S3TC_Compressor::CompressUsingLibrary of LithTech Jupiter.)
//------------------------------------------------------------------------------
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>
#include "texpixelconvert.h"
#include <string.h>

extern "C"
{
	#include "s3tc.h"
};

#define DECODE_LINE(shift)\
	pDestPos[0] = Colors[(nBlockData >> ((shift) + 0)) & 3];\
	pDestPos[1] = Colors[(nBlockData >> ((shift) + 2)) & 3];\
	pDestPos[2] = Colors[(nBlockData >> ((shift) + 4)) & 3];\
	pDestPos[3] = Colors[(nBlockData >> ((shift) + 6)) & 3];\
	pDestPos = (uint32*)((uint8*)pDestPos + nDestPitch);

#define READROW_NORMAL(alphaIndex, shift)\
	pDestPos[0] |= nAlpha[(nAlphaData[alphaIndex] >> ((shift) + 0)) & 7];\
	pDestPos[1] |= nAlpha[(nAlphaData[alphaIndex] >> ((shift) + 3)) & 7];\
	pDestPos[2] |= nAlpha[(nAlphaData[alphaIndex] >> ((shift) + 6)) & 7];\
	pDestPos[3] |= nAlpha[(nAlphaData[alphaIndex] >> ((shift) + 9)) & 7];\
	pDestPos = (uint32*)((uint8*)pDestPos + nDestPitch);

#define GETCOLOR(c, r, g, b)	{ r = ((c) >> 16) & 0xFF; g = ((c) >> 8) & 0xFF; b = (c) & 0xFF; }

static inline uint32 SetColor(uint32 a, uint32 r, uint32 g, uint32 b)
{
	return (((((a << 8) | r) << 8) | g) << 8) | b;
}

const CTexPixelFormat& GetDXTPixelFormat()
{
	static CTexPixelFormat s_Format(4, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
	return s_Format;
}

static bool DecompressDXT(	uint32 nWidth, uint32 nHeight, const CTexPixelFormat& SrcFormat, const uint8* pSrc,
							const CTexPixelFormat& DestFormat, uint8* pDest, uint32 nDestPitch);

static bool CompressDXT(	uint32 nWidth, uint32 nHeight, const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
							const CTexPixelFormat& DestFormat, void* pDest);

bool ConvertDXTPixels(	uint32 nWidth, uint32 nHeight,
						const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
						const CTexPixelFormat& DestFormat, void* pDest, uint32 nDestPitch)
{
	if((SrcFormat.m_eType != eTexPixel_RGB) && (DestFormat == GetDXTPixelFormat()))
		return DecompressDXT(nWidth, nHeight, SrcFormat, (const uint8*)pSrc, DestFormat, (uint8*)pDest, nDestPitch);

	if((DestFormat.m_eType != eTexPixel_RGB) && (SrcFormat == GetDXTPixelFormat()))
		return CompressDXT(nWidth, nHeight, SrcFormat, pSrc, nSrcPitch, DestFormat, pDest);

	return false;
}

static bool DecompressDXT(	uint32 nWidth, uint32 nHeight, const CTexPixelFormat& SrcFormat, const uint8* pSrc,
							const CTexPixelFormat& DestFormat, uint8* pDest, uint32 nDestPitch)
{
	uint32 nDefaultAlpha		= 0xFF;
	bool bAlpha					= false;
	bool bInterpolatedAlpha		= false;

	if(SrcFormat.m_eType == eTexPixel_DXT3)
	{
		bAlpha			= true;
		nDefaultAlpha	= 0;
	}
	else if(SrcFormat.m_eType == eTexPixel_DXT5)
	{
		bAlpha				= true;
		bInterpolatedAlpha	= true;
		nDefaultAlpha		= 0;
	}

	uint32 nBytesPerBlock, nAlphaExtra;
	if(bAlpha)
	{
		nBytesPerBlock	= 16;
		nAlphaExtra		= 8;	// 8 bytes of alpha data.
	}
	else
	{
		nBytesPerBlock	= 8;
		nAlphaExtra		= 0;
	}

	uint32 nBlocksX = nWidth >> 2;
	uint32 nBlocksY = nHeight >> 2;

	static CTexPixelFormat s_RGB565(2, 0xF800, 0x07E0, 0x001F, 0);

	// For each block...
	for(uint32 nBlockY = 0; nBlockY < nBlocksY; nBlockY++)
	{
		for(uint32 nBlockX = 0; nBlockX < nBlocksX; nBlockX++)
		{
			const uint8* pSrcPos8 = pSrc + (nBlockX * nBytesPerBlock) + (nBlockY * nBlocksX * nBytesPerBlock);
			pSrcPos8 += nAlphaExtra;
			const uint16 nColor0 = *(const uint16*)pSrcPos8;
			const uint16 nColor1 = *(const uint16*)(pSrcPos8 + 2);

			// Convert the 16-bit 565 values.
			uint32 Colors[4];
			Colors[0] = DestFormat.ConvertColor(s_RGB565, nColor0);
			Colors[1] = DestFormat.ConvertColor(s_RGB565, nColor1);

			Colors[0] |= nDefaultAlpha << 24;
			Colors[1] |= nDefaultAlpha << 24;

			// Get the components.
			uint32 nComponents[2][3];
			GETCOLOR(Colors[0], nComponents[0][0], nComponents[0][1], nComponents[0][2]);
			GETCOLOR(Colors[1], nComponents[1][0], nComponents[1][1], nComponents[1][2]);

			if(nColor0 > nColor1)
			{
				// 4-color block, alpha is opaque.
				Colors[2] = SetColor(nDefaultAlpha, (nComponents[0][0] * 2 + nComponents[1][0]) / 3, (nComponents[0][1] * 2 + nComponents[1][1]) / 3, (nComponents[0][2] * 2 + nComponents[1][2]) / 3);
				Colors[3] = SetColor(nDefaultAlpha, (nComponents[0][0] + nComponents[1][0] * 2) / 3, (nComponents[0][1] + nComponents[1][1] * 2) / 3, (nComponents[0][2] + nComponents[1][2] * 2) / 3);
			}
			else
			{
				// 3-color block, last color is translucent alpha.
				Colors[2] = SetColor(nDefaultAlpha, (nComponents[0][0] + nComponents[1][0]) >> 1, (nComponents[0][1] + nComponents[1][1]) >> 1, (nComponents[0][2] + nComponents[1][2]) >> 1);
				Colors[3] = 0;
			}

			// The next 4 bytes are the pixel data.
			uint32 nBlockData = *((const uint32*)(pSrcPos8 + 4));
			uint32* pDestPos = (uint32*)pDest + nBlockX * DestFormat.m_nBytesPerPixel + nBlockY * nDestPitch;

			DECODE_LINE(0);
			DECODE_LINE(8);
			DECODE_LINE(16);
			DECODE_LINE(24);

			// Read in the alpha block?
			if(bAlpha)
			{
				pDestPos = (uint32*)pDest + nBlockX * DestFormat.m_nBytesPerPixel + nBlockY * nDestPitch;
				pSrcPos8 = pSrc + (nBlockX * nBytesPerBlock) + (nBlockY * nBlocksX * nBytesPerBlock);

				if(bInterpolatedAlpha)
				{
					// 2 bytes for the alpha values.
					uint32 nAlpha[8];
					nAlpha[0] = pSrcPos8[0];
					nAlpha[1] = pSrcPos8[1];

					if(nAlpha[0] > nAlpha[1])
					{
						// 8 values going between these alpha values.
						nAlpha[2] = (nAlpha[0] * 6 + nAlpha[1] * 1) / 7;
						nAlpha[3] = (nAlpha[0] * 5 + nAlpha[1] * 2) / 7;
						nAlpha[4] = (nAlpha[0] * 4 + nAlpha[1] * 3) / 7;
						nAlpha[5] = (nAlpha[0] * 3 + nAlpha[1] * 4) / 7;
						nAlpha[6] = (nAlpha[0] * 2 + nAlpha[1] * 5) / 7;
						nAlpha[7] = (nAlpha[0] * 1 + nAlpha[1] * 6) / 7;
					}
					else
					{
						// 6 values going between these alpha values.  The others are 0 and 0xFF.
						nAlpha[2] = (nAlpha[0] * 4 + nAlpha[1] * 1) / 5;
						nAlpha[3] = (nAlpha[0] * 3 + nAlpha[1] * 2) / 5;
						nAlpha[4] = (nAlpha[0] * 2 + nAlpha[1] * 3) / 5;
						nAlpha[5] = (nAlpha[0] * 1 + nAlpha[1] * 4) / 5;
						nAlpha[6] = 0;
						nAlpha[7] = 0xFF;
					}

					// Put them in the dest format.

					// 6 bytes for the pixels (3 bits per pixel, 16 pixels, 3*16=48 bits=6 bytes).
					for(uint32 nAlphaLoop = 0; nAlphaLoop < 8; ++nAlphaLoop)
						nAlpha[nAlphaLoop] <<= 24;

					uint32 nAlphaData[2];
					nAlphaData[0] = *((const uint32*)(pSrcPos8 + 2));
					nAlphaData[1] = *((const uint16*)(pSrcPos8 + 6));


					// Row 1.
					READROW_NORMAL(0, 0);

					// Row 2.
					READROW_NORMAL(0, 12);

					// Row 3.
					pDestPos[0] |= nAlpha[(nAlphaData[0] >> 24) & 0x7];
					pDestPos[1] |= nAlpha[(nAlphaData[0] >> 27) & 0x7];

					// As luck would have it, one of the pixels spans the border.
					pDestPos[2] |= nAlpha[((nAlphaData[0] >> 30) - (nAlphaData[1] << 2)) & 0x7];

					pDestPos[3] |= nAlpha[(nAlphaData[1] >> 1) & 0x7];
					pDestPos = (uint32*)((uint8*)pDestPos + nDestPitch);

					// Row 4.
					READROW_NORMAL(1, 4);
				}
				else
				{
					const uint16* pAlphaRow = (const uint16*)pSrcPos8;
					for(uint32 nRow = 0; nRow < 4; nRow++)
					{
						uint32 nAlphaRow = pAlphaRow[nRow];
						for(uint32 nX = 0; nX < 4; nX++)
							pDestPos[nX] |= ((((nAlphaRow >> (nX * 4)) & 0xF) * 255) / 15) << 24;
						pDestPos = (uint32*)((uint8*)pDestPos + nDestPitch);
					}
				}
			}
		}
	}

	return true;
}

static bool CompressDXT(	uint32 nWidth, uint32 nHeight, const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
							const CTexPixelFormat& DestFormat, void* pDest)
{
	float fWeight[3];
	fWeight[0] = 0.3086f;
	fWeight[1] = 0.6094f;
	fWeight[2] = 0.0820f;

	// Size must be a multiple of 4.
	if((nWidth & 3) || (nHeight & 3))
		return true;

	// Setup a DDraw surface with the input data.
	DDSURFACEDESC ddsdInput;
	memset(&ddsdInput, 0, sizeof(ddsdInput));
	ddsdInput.dwSize = sizeof(ddsdInput);
	ddsdInput.dwWidth = nWidth;
	ddsdInput.dwHeight = nHeight;
	ddsdInput.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_LPSURFACE | DDSD_PITCH;
	ddsdInput.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;

	ddsdInput.ddpfPixelFormat.dwFlags = DDPF_RGB;
	if(SrcFormat.m_nBitCount[eTexChannel_Alpha] > 0)
		ddsdInput.ddpfPixelFormat.dwFlags |= DDPF_ALPHAPIXELS;

	ddsdInput.ddpfPixelFormat.dwSize = sizeof(ddsdInput.ddpfPixelFormat);
	ddsdInput.ddpfPixelFormat.dwRGBBitCount = SrcFormat.GetBitsPerPixel();
	ddsdInput.ddpfPixelFormat.dwRGBAlphaBitMask = SrcFormat.GetMask(eTexChannel_Alpha);
	ddsdInput.ddpfPixelFormat.dwRBitMask = SrcFormat.GetMask(eTexChannel_Red);
	ddsdInput.ddpfPixelFormat.dwGBitMask = SrcFormat.GetMask(eTexChannel_Green);
	ddsdInput.ddpfPixelFormat.dwBBitMask = SrcFormat.GetMask(eTexChannel_Blue);

	ddsdInput.lpSurface = (void*)pSrc;
	ddsdInput.lPitch = nSrcPitch;

	uint32 nEncodeType;
	if(DestFormat.m_eType == eTexPixel_DXT1)
		nEncodeType = S3TC_ENCODE_RGB_FULL;
	else if(DestFormat.m_eType == eTexPixel_DXT3)
		nEncodeType = S3TC_ENCODE_RGB_FULL | S3TC_ENCODE_ALPHA_EXPLICIT;
	else if(DestFormat.m_eType == eTexPixel_DXT5)
		nEncodeType = S3TC_ENCODE_RGB_FULL | S3TC_ENCODE_ALPHA_INTERPOLATED;
	else
		return false;

	DDSURFACEDESC ddsdOutput;
	memset(&ddsdOutput, 0, sizeof(ddsdOutput));
	ddsdOutput.dwSize = sizeof(ddsdOutput);

	S3TCencode(&ddsdInput, NULL, &ddsdOutput, pDest, nEncodeType, fWeight);
	return true;
}
