//------------------------------------------------------------------------------
// DDSFile.cpp
//
// (File name reconstructed.)
//------------------------------------------------------------------------------
#include <windows.h>
#include <ddraw.h>
#include "ddsfile.h"
#include "ltbasedefs.h"
#include "ltstrutils.h"
#include "iltinstream.h"
#include "iltoutconverter.h"
#include "ltmath.h"
#include <string.h>

//the identifier at the start of a file
#define DDS_MAGIC				MAKEFOURCC('D', 'D', 'S', ' ')

//the flags that every file must have
#define DDSD_REQUIRED			(DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT)

struct SD3DFormatMapping
{
	SD3DFormatMapping(D3DFORMAT eD3DFormat, const CTexPixelFormat& Format)
	{
		m_eD3DFormat	= eD3DFormat;
		m_Format		= Format;
	}

	D3DFORMAT		m_eD3DFormat;
	CTexPixelFormat	m_Format;
};

static const SD3DFormatMapping s_FormatTable[] =
{
	SD3DFormatMapping(D3DFMT_DXT1,			CTexPixelFormat::DXT1()),
	SD3DFormatMapping(D3DFMT_DXT3,			CTexPixelFormat::DXT3()),
	SD3DFormatMapping(D3DFMT_DXT5,			CTexPixelFormat::DXT5()),
	SD3DFormatMapping(D3DFMT_A8R8G8B8,		CTexPixelFormat::ARGB8888()),
	SD3DFormatMapping(D3DFMT_X8R8G8B8,		CTexPixelFormat::XRGB8888()),
	SD3DFormatMapping(D3DFMT_A2B10G10R10,	CTexPixelFormat(4, 0x000003FF, 0x000FFC00, 0x3FF00000, 0xC0000000)),
	SD3DFormatMapping(D3DFMT_A2R10G10B10,	CTexPixelFormat(4, 0x3FF00000, 0x000FFC00, 0x000003FF, 0xC0000000)),
	SD3DFormatMapping(D3DFMT_A8B8G8R8,		CTexPixelFormat(4, 0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000)),
	SD3DFormatMapping(D3DFMT_X8B8G8R8,		CTexPixelFormat(4, 0x000000FF, 0x0000FF00, 0x00FF0000, 0)),
	SD3DFormatMapping(D3DFMT_G16R16,		CTexPixelFormat(4, 0x0000FFFF, 0xFFFF0000, 0, 0)),
	SD3DFormatMapping(D3DFMT_R8G8B8,		CTexPixelFormat::RGB888()),
	SD3DFormatMapping(D3DFMT_R5G6B5,		CTexPixelFormat::RGB565()),
	SD3DFormatMapping(D3DFMT_X1R5G5B5,		CTexPixelFormat::RGB555()),
	SD3DFormatMapping(D3DFMT_A1R5G5B5,		CTexPixelFormat::ARGB1555()),
	SD3DFormatMapping(D3DFMT_A8R3G3B2,		CTexPixelFormat(2, 0x00E0, 0x001C, 0x0003, 0xFF00)),
	SD3DFormatMapping(D3DFMT_A4R4G4B4,		CTexPixelFormat(2, 0x0F00, 0x00F0, 0x000F, 0xF000)),
	SD3DFormatMapping(D3DFMT_X4R4G4B4,		CTexPixelFormat(2, 0x0F00, 0x00F0, 0x000F, 0)),
	SD3DFormatMapping(D3DFMT_R3G3B2,		CTexPixelFormat(1, 0xE0, 0x1C, 0x03, 0)),
	SD3DFormatMapping(D3DFMT_A8,			CTexPixelFormat(1, 0, 0, 0, 0xFF))
};

#define NUM_FORMATS		(sizeof(s_FormatTable) / sizeof(s_FormatTable[0]))

bool PixelFormatToD3DFormat(const CTexPixelFormat& Format, D3DFORMAT& eD3DFormat)
{
	for(uint32 nFormat = 0; nFormat < NUM_FORMATS; nFormat++)
	{
		if(Format == s_FormatTable[nFormat].m_Format)
		{
			eD3DFormat = s_FormatTable[nFormat].m_eD3DFormat;
			return true;
		}
	}

	return false;
}

bool D3DFormatToPixelFormat(D3DFORMAT eD3DFormat, CTexPixelFormat& Format)
{
	for(uint32 nFormat = 0; nFormat < NUM_FORMATS; nFormat++)
	{
		if(eD3DFormat == s_FormatTable[nFormat].m_eD3DFormat)
		{
			Format = s_FormatTable[nFormat].m_Format;
			return true;
		}
	}

	return false;
}

bool DDSToPixelFormat(const DDPIXELFORMAT& DDSFormat, CTexPixelFormat& Format)
{
	if(DDSFormat.dwFlags & DDPF_FOURCC)
	{
		if(DDSFormat.dwFourCC == D3DFMT_DXT1)
		{
			Format = CTexPixelFormat::DXT1();
			return true;
		}
		else if(DDSFormat.dwFourCC == D3DFMT_DXT3)
		{
			Format = CTexPixelFormat::DXT3();
			return true;
		}
		else if(DDSFormat.dwFourCC == D3DFMT_DXT5)
		{
			Format = CTexPixelFormat::DXT5();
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

bool PixelFormatToDDS(const CTexPixelFormat& Format, DDPIXELFORMAT& DDSFormat)
{
	memset(&DDSFormat, 0, sizeof(DDSFormat));
	DDSFormat.dwSize = sizeof(DDSFormat);

	if(Format.m_eType != eTexPixel_RGB)
	{
		DDSFormat.dwFlags |= DDPF_FOURCC;

		if(Format == CTexPixelFormat::DXT1())
		{
			DDSFormat.dwFourCC = D3DFMT_DXT1;
			return true;
		}
		else if(Format == CTexPixelFormat::DXT3())
		{
			DDSFormat.dwFourCC = D3DFMT_DXT3;
			return true;
		}
		else if(Format == CTexPixelFormat::DXT5())
		{
			DDSFormat.dwFourCC = D3DFMT_DXT5;
			return true;
		}

		return false;
	}

	DDSFormat.dwFlags		|= DDPF_RGB;
	DDSFormat.dwRGBBitCount = Format.GetBitsPerPixel();
	DDSFormat.dwRBitMask	= Format.GetMask(eTexChannel_Red);
	DDSFormat.dwGBitMask	= Format.GetMask(eTexChannel_Green);
	DDSFormat.dwBBitMask	= Format.GetMask(eTexChannel_Blue);

	if(Format.m_nBitCount[eTexChannel_Alpha] > 0)
	{
		DDSFormat.dwFlags		|= DDPF_ALPHAPIXELS;
		DDSFormat.dwRGBAlphaBitMask	= Format.GetMask(eTexChannel_Alpha);
	}

	return true;
}

static bool GetDDSWidth(const DDSURFACEDESC2& Header, uint32& nWidth)
{
	if(Header.dwFlags & DDSD_WIDTH)
	{
		nWidth = Header.dwWidth;
		return true;
	}

	return false;
}

static bool GetDDSHeight(const DDSURFACEDESC2& Header, uint32& nHeight)
{
	if(Header.dwFlags & DDSD_HEIGHT)
	{
		nHeight = Header.dwHeight;
		return true;
	}

	return false;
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
	if(!PixelFormatToDDS(Format, Header.ddpfPixelFormat))
		return false;

	if(Format.m_eType != eTexPixel_RGB)
	{
		Header.dwFlags				|= DDSD_LINEARSIZE;
		Header.dwLinearSize	= Format.CalcImageSize(nWidth, nHeight);
	}
	else
	{
		Header.dwFlags				|= DDSD_PITCH;
		Header.lPitch	= Format.CalcPitch(nWidth);
	}

	if(Texture.GetType() == eTexture_2D)
	{
		return true;
	}
	else if(Texture.GetType() == eTexture_CubeMap)
	{
		Caps.dwCaps |= DDSCAPS_COMPLEX;
		Caps.dwCaps2 |= DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_ALLFACES;
		return true;
	}
	else if(Texture.GetType() == eTexture_Volume)
	{
		Caps.dwCaps |= DDSCAPS_COMPLEX;
		Caps.dwCaps2 |= DDSCAPS2_VOLUME;
		Header.dwFlags |= DDSD_DEPTH;
		Header.dwDepth	= nSlices;
		return true;
	}

	return false;
}

bool SaveDDS(CTextureData& Texture, ILTOutConverter& File)
{
	DDSURFACEDESC2 Header;
	if(!SetupDDSHeader(Texture, Header))
		return false;

	uint32 nMagic = DDS_MAGIC;
	File.WriteDataRaw(&nMagic, sizeof(nMagic));
	File.WriteDataRaw(&Header, sizeof(Header));

	void* pData;
	uint32 nDataSize;
	if(!Texture.LockData(pData, nDataSize))
		return false;

	File.WriteDataRaw(pData, nDataSize);
	Texture.UnlockData();
	return true;
}

//skips data of the file, not every stream can seek
static void SkipData(ILTInStream& File, uint32 nBytes)
{
	uint8 Buffer[256];

	while(nBytes > 0)
	{
		uint32 nRead = LTMIN(nBytes, sizeof(Buffer));
		File.Read(Buffer, nRead);
		nBytes -= nRead;
	}
}

static bool GetDDSMipMaps(const DDSURFACEDESC2& Header, uint32& nMipMaps)
{
	if((Header.dwFlags & DDSD_MIPMAPCOUNT) && (Header.ddsCaps.dwCaps & DDSCAPS_MIPMAP) && (Header.ddsCaps.dwCaps & DDSCAPS_COMPLEX))
		nMipMaps = LTMAX(1, (int)Header.dwMipMapCount);
	else
		nMipMaps = 1;

	return true;
}

static bool GetDDSNumFaces(const DDSURFACEDESC2& Header, uint32& nNumFaces)
{
	if(!(Header.ddsCaps.dwCaps2 & DDSCAPS2_VOLUME))
		nNumFaces = (Header.ddsCaps.dwCaps2 & DDSCAPS2_CUBEMAP) ? 6 : 1;

	return true;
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

bool LoadDDS(ILTInStream& File, CTextureData& Texture)
{
	uint32 nMagic;
	File.Read(&nMagic, sizeof(nMagic));
	if(nMagic != DDS_MAGIC)
		return false;

	DDSURFACEDESC2 Header;
	File.Read(&Header, sizeof(Header));
	if(!CreateFromDDSHeader(Texture, Header))
		return false;

	uint32 nWidth, nHeight, nSlices, nMipMaps;
	Texture.GetDimensions(nWidth, nHeight, nSlices, nMipMaps);

	uint32 nFileMipMaps;
	bool bResult = GetDDSMipMaps(Header, nFileMipMaps);

	if(nFileMipMaps == nMipMaps)
	{
		//the file has the layout that we have in memory
		void* pData;
		uint32 nDataSize;
		if(!Texture.LockData(pData, nDataSize))
			return false;

		bResult = (File.Read(pData, nDataSize) == LT_OK);
		Texture.UnlockData();
	}
	else
	{
		for(uint32 nSlice = 0; bResult && (nSlice < nSlices); nSlice++)
		{
			uint32 nMipWidth	= nWidth;
			uint32 nMipHeight	= nHeight;

			for(uint32 nMipMap = 0; nMipMap < nFileMipMaps; nMipMap++)
			{
				uint32 nSurfaceWidth, nSurfaceHeight, nPitch;
				void* pData;
				if(Texture.LockSurface(nSlice, nMipMap, nSurfaceWidth, nSurfaceHeight, nPitch, pData))
				{
					uint32 nImageSize = Texture.GetFormat().CalcImageSize(nSurfaceWidth, nSurfaceHeight);
					bResult = (File.Read(pData, nImageSize) == LT_OK);
					Texture.UnlockSurface(nSlice, nMipMap);
					if(!bResult)
						break;
				}
				else
				{
					//a mip map that we don't use
					SkipData(File, Texture.GetFormat().CalcImageSize(nMipWidth, nMipHeight));
				}

				nMipWidth	>>= 1;
				nMipHeight	>>= 1;
			}
		}
	}

	return bResult;
}

bool ReadDDSInfo(	ILTInStream* pFile, uint32* pWidth, uint32* pHeight, uint32* pNumFaces, uint32* pMipMaps,
					CTexPixelFormat* pFormat, ETextureType* pType)
{
	if(!pFile)
		return false;

	uint32 nMagic;
	pFile->Read(&nMagic, sizeof(nMagic));
	if(nMagic != DDS_MAGIC)
		return false;

	DDSURFACEDESC2 Header;
	pFile->Read(&Header, sizeof(Header));

	if(pWidth && !GetDDSWidth(Header, *pWidth))
		return false;

	if(pHeight && !GetDDSHeight(Header, *pHeight))
		return false;

	if(pNumFaces && !GetDDSNumFaces(Header, *pNumFaces))
		return false;

	if(pMipMaps && !GetDDSMipMaps(Header, *pMipMaps))
		return false;

	if(pFormat && !DDSToPixelFormat(Header.ddpfPixelFormat, *pFormat))
		return false;

	if(pType && !GetDDSType(Header, *pType))
		return false;

	return true;
}
