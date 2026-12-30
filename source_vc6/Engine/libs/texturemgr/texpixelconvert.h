//------------------------------------------------------------------------------
// TexPixelConvert.h
//
// The conversions ConvertPixels is made of
// (File name reconstructed.)
//------------------------------------------------------------------------------
#ifndef __TEXPIXELCONVERT_H__
#define __TEXPIXELCONVERT_H__

#ifndef __TEXPIXELFORMAT_H__
#include "texpixelformat.h"
#endif

//the only uncompressed format that ConvertDXTPixels supports
const CTexPixelFormat& GetDXTPixelFormat();

//compresses or decompresses an image, the uncompressed side must be in the format above
bool ConvertDXTPixels(	uint32 nWidth, uint32 nHeight,
						const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
						const CTexPixelFormat& DestFormat, void* pDest, uint32 nDestPitch);

//converts between two uncompressed formats
bool ConvertRGBPixels(	uint32 nWidth, uint32 nHeight,
						const CTexPixelFormat& SrcFormat, const void* pSrc, uint32 nSrcPitch,
						const CTexPixelFormat& DestFormat, void* pDest, uint32 nDestPitch);

#endif
