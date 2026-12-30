//------------------------------------------------------------------------------
// DDSSave.cpp
//
// (File name reconstructed.)
//------------------------------------------------------------------------------
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>
#include "ltbasedefs.h"
#include "iltstream.h"
#include "texturedata.h"
#include "ddsfile.h"
#include <string.h>

//the identifier at the start of a file
#define DDS_MAGIC				MAKEFOURCC('D', 'D', 'S', ' ')

//the flags that every file must have
#define DDSD_REQUIRED			(DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT)

static bool SetupDDSHeader(const CTextureData& Texture, DDSURFACEDESC2& Header);

bool SaveDDS(CTextureData& Texture, ILTStream* pFile)
{
	DDSURFACEDESC2 Header;
	if(!SetupDDSHeader(Texture, Header))
		return false;

	uint32 nMagic = DDS_MAGIC;
	pFile->Write(&nMagic, sizeof(nMagic));
	pFile->Write(&Header, sizeof(Header));

	void* pData;
	uint32 nDataSize;
	if(!Texture.LockData(pData, nDataSize))
		return false;

	pFile->Write(pData, nDataSize);
	Texture.UnlockData();
	return true;
}

static bool SetupDDSHeader(const CTextureData& Texture, DDSURFACEDESC2& Header)
{
	memset(&Header, 0, sizeof(Header));
	DDSCAPS2& Caps = Header.ddsCaps;
	Header.dwSize	= sizeof(Header);
	Header.dwFlags	|= DDSD_REQUIRED;
	Caps.dwCaps	|= DDSCAPS_TEXTURE;

	uint32 nWidth, nHeight, nSlices, nMipMaps;
	Texture.GetDimensions(nWidth, nHeight, nSlices, nMipMaps);

	Header.dwWidth		= nWidth;
	Header.dwHeight	= nHeight;

	if(nMipMaps > 1)
	{
		Header.dwFlags			|= DDSD_MIPMAPCOUNT;
		Header.dwMipMapCount	= nMipMaps;
		Caps.dwCaps			|= DDSCAPS_MIPMAP | DDSCAPS_COMPLEX;
	}

	const CTexPixelFormat& Format = Texture.GetFormat();
	DDPIXELFORMAT& DDSFormat = Header.ddpfPixelFormat;
	DDSFormat.dwSize = sizeof(DDSFormat);

	if(Format.m_eType != eTexPixel_RGB)
	{
		DDSFormat.dwFlags |= DDPF_FOURCC;

		if(Format.m_eType == eTexPixel_DXT1)
			DDSFormat.dwFourCC = FOURCC_DXT1;
		else if(Format.m_eType == eTexPixel_DXT3)
			DDSFormat.dwFourCC = FOURCC_DXT3;
		else if(Format.m_eType == eTexPixel_DXT5)
			DDSFormat.dwFourCC = FOURCC_DXT5;
		else
			return false;

		Header.dwFlags		|= DDSD_LINEARSIZE;
		Header.dwLinearSize	= Format.CalcImageSize(nWidth, nHeight);
	}
	else
	{
		DDSFormat.dwFlags		|= DDPF_RGB;
		DDSFormat.dwRGBBitCount	= Format.GetBitsPerPixel();
		DDSFormat.dwRBitMask	= Format.GetMask(eTexChannel_Red);
		DDSFormat.dwGBitMask	= Format.GetMask(eTexChannel_Green);
		DDSFormat.dwBBitMask	= Format.GetMask(eTexChannel_Blue);

		if(Format.m_nBitCount[eTexChannel_Alpha] > 0)
		{
			DDSFormat.dwFlags			|= DDPF_ALPHAPIXELS;
			DDSFormat.dwRGBAlphaBitMask	= Format.GetMask(eTexChannel_Alpha);
		}

		Header.dwFlags	|= DDSD_PITCH;
		Header.lPitch	= Format.CalcPitch(nWidth);
	}

	if(Texture.GetType() == eTexture_2D)
	{
	}
	else if(Texture.GetType() == eTexture_CubeMap)
	{
		Caps.dwCaps |= DDSCAPS_COMPLEX;
		Caps.dwCaps2 |= DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_ALLFACES;
	}
	else if(Texture.GetType() == eTexture_Volume)
	{
		Caps.dwCaps |= DDSCAPS_COMPLEX;
		Caps.dwCaps2 |= DDSCAPS2_VOLUME;
		Header.dwFlags |= DDSD_DEPTH;
		Header.dwDepth	= nSlices;
	}
	else
	{
		return false;
	}

	return true;
}
