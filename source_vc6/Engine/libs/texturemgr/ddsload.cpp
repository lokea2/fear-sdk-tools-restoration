//------------------------------------------------------------------------------
// DDSLoad.cpp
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

static bool CreateFromDDSHeader(CTextureData& Texture, const DDSURFACEDESC2& Header);

static bool DDSToPixelFormat(const DDPIXELFORMAT& DDSFormat, CTexPixelFormat& Format);

static bool GetDDSMipMaps(const DDSURFACEDESC2& Header, uint32& nMipMaps);

static bool GetDDSType(const DDSURFACEDESC2& Header, ETextureType& eType);

bool LoadDDS(ILTStream* pFile, CTextureData& Texture)
{
	uint32 nMagic;
	pFile->Read(&nMagic, sizeof(nMagic));
	if(nMagic != DDS_MAGIC)
		return false;

	DDSURFACEDESC2 Header;
	pFile->Read(&Header, sizeof(Header));
	if(!CreateFromDDSHeader(Texture, Header))
		return false;

	void* pData;
	uint32 nDataSize;
	if(!Texture.LockData(pData, nDataSize))
		return false;

	bool bResult = (pFile->Read(pData, nDataSize) == LT_OK);
	Texture.UnlockData();
	return bResult;
}

static bool CreateFromDDSHeader(CTextureData& Texture, const DDSURFACEDESC2& Header)
{
	if(Header.dwSize != sizeof(Header))
		return false;

	const DDPIXELFORMAT& DDSFormat = Header.ddpfPixelFormat;
	if(	((Header.dwFlags & DDSD_REQUIRED) != DDSD_REQUIRED) ||
		!(Header.ddsCaps.dwCaps & DDSCAPS_TEXTURE) ||
		(DDSFormat.dwSize != sizeof(DDSFormat)))
	{
		return false;
	}

	CTexPixelFormat Format;
	if(!DDSToPixelFormat(DDSFormat, Format))
		return false;

	uint32 nMipMaps = 1;
	if(!GetDDSMipMaps(Header, nMipMaps))
		return false;

	ETextureType eType;
	if(!GetDDSType(Header, eType))
		return false;

	if(eType == eTexture_Volume)
	{
		uint32 nDepth = 1;
		if(Header.dwFlags & DDSD_DEPTH)
			nDepth = LTMAX(1, Header.dwDepth);

		if(!Texture.CreateVolume(Format, Header.dwWidth, Header.dwHeight, nDepth, nMipMaps))
			return false;
	}
	else if(eType == eTexture_CubeMap)
	{
		if(!Texture.CreateCubeMap(Format, Header.dwWidth, nMipMaps))
			return false;
	}
	else if(eType == eTexture_2D)
	{
		if(!Texture.Create2D(Format, Header.dwWidth, Header.dwHeight, nMipMaps))
			return false;
	}
	else
	{
		return false;
	}

	return true;
}

static bool DDSToPixelFormat(const DDPIXELFORMAT& DDSFormat, CTexPixelFormat& Format)
{
	if(DDSFormat.dwFlags & DDPF_FOURCC)
	{
		if(DDSFormat.dwFourCC == FOURCC_DXT1)
		{
			Format = CTexPixelFormat(eTexPixel_DXT1);
			return true;
		}
		else if(DDSFormat.dwFourCC == FOURCC_DXT3)
		{
			Format = CTexPixelFormat(eTexPixel_DXT3);
			return true;
		}
		else if(DDSFormat.dwFourCC == FOURCC_DXT5)
		{
			Format = CTexPixelFormat(eTexPixel_DXT5);
			return true;
		}
	}
	else if(DDSFormat.dwFlags & DDPF_RGB)
	{
		Format = CTexPixelFormat(	DDSFormat.dwRGBBitCount / 8,
									DDSFormat.dwRBitMask, DDSFormat.dwGBitMask, DDSFormat.dwBBitMask,
									(DDSFormat.dwFlags & DDPF_ALPHAPIXELS) ? DDSFormat.dwRGBAlphaBitMask : 0);
		return true;
	}

	return false;
}

static bool GetDDSMipMaps(const DDSURFACEDESC2& Header, uint32& nMipMaps)
{
	if((Header.dwFlags & DDSD_MIPMAPCOUNT) && (Header.ddsCaps.dwCaps & DDSCAPS_MIPMAP) && (Header.ddsCaps.dwCaps & DDSCAPS_COMPLEX))
	{
		nMipMaps = LTMAX(1, Header.dwMipMapCount);
		return true;
	}

	nMipMaps = 1;
	return true;
}

static bool GetDDSType(const DDSURFACEDESC2& Header, ETextureType& eType)
{
	eType = eTexture_None;

	if(Header.ddsCaps.dwCaps2 & DDSCAPS2_VOLUME)
	{
		eType = eTexture_Volume;
		return true;
	}
	else if(Header.ddsCaps.dwCaps2 & DDSCAPS2_CUBEMAP)
	{
		//we need to have all of the faces
		if((Header.ddsCaps.dwCaps2 & DDSCAPS2_CUBEMAP_ALLFACES) != DDSCAPS2_CUBEMAP_ALLFACES)
			return false;

		eType = eTexture_CubeMap;
		return true;
	}

	eType = eTexture_2D;
	return true;
}
