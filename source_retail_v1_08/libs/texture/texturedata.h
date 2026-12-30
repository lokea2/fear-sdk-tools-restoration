//------------------------------------------------------------------------------
// TextureData.h
//
// Holds the data of a texture in system memory: a 2D texture, a cube map or a
// volume texture, with all of its mip maps in a single block of memory
// (File name reconstructed, the class is named in ILTTextureMgr.h of the SDK.)
//------------------------------------------------------------------------------
#ifndef __TEXTUREDATA_H__
#define __TEXTUREDATA_H__

#ifndef __TEXPIXELFORMAT_H__
#include "texpixelformat.h"
#endif

//the types of textures
enum ETextureType
{
	eTexture_None,
	eTexture_2D,
	eTexture_CubeMap,
	eTexture_Volume
};

class CTextureData
{
public:

	CTextureData();
	CTextureData(const CTextureData& rhs);
	~CTextureData();

	CTextureData&	operator=(const CTextureData& rhs);

	//creates a texture. Specifying zero for the number of mip maps creates all of them
	bool	Create2D(const CTexPixelFormat& Format, uint32 nWidth, uint32 nHeight, uint32 nMipMaps);
	bool	CreateCubeMap(const CTexPixelFormat& Format, uint32 nSize, uint32 nMipMaps);
	bool	CreateVolume(const CTexPixelFormat& Format, uint32 nWidth, uint32 nHeight, uint32 nDepth, uint32 nMipMaps);

	//frees the data, unless something is locked
	void	Free();

	//copies or exchanges the content, neither can be done while something is locked
	bool	Copy(const CTextureData& rhs);
	bool	Swap(CTextureData& rhs);

	uint32					GetNumLocks() const;
	uint32					GetNumSurfaces() const;
	ETextureType			GetType() const;
	const CTexPixelFormat&	GetFormat() const;

	//the size of the texture. A slice is a face of a cube map or a layer of a volume texture
	void	GetDimensions(uint32& nWidth, uint32& nHeight, uint32& nSlices, uint32& nMipMaps) const;
	void	GetMipDimensions(uint32 nMipMap, uint32& nWidth, uint32& nHeight, uint32& nSlices) const;

	//the memory needed for the texture from the given mip map on, in the given format (or its own)
	uint32	CalcMemorySize(uint32 nFirstMipMap, const CTexPixelFormat* pFormat) const;

	//access to a single surface
	bool	LockSurface(uint32 nSlice, uint32 nMipMap, uint32& nWidth, uint32& nHeight, uint32& nPitch, void*& pData);
	bool	UnlockSurface(uint32 nSlice, uint32 nMipMap);
	bool	LockSurface(uint32 nSurface, uint32& nWidth, uint32& nHeight, uint32& nPitch, void*& pData);
	bool	UnlockSurface(uint32 nSurface);

	//access to the memory of all surfaces
	bool	LockData(void*& pData, uint32& nDataSize);
	bool	UnlockData();

private:

	struct SSurface
	{
		void	Init(uint32 nSlice, uint32 nMipMap, uint32 nWidth, uint32 nHeight, uint32 nPitch, uint32 nOffset);

		uint32	m_nSlice;
		uint32	m_nMipMap;
		uint32	m_nWidth;
		uint32	m_nHeight;
		uint32	m_nPitch;
		bool	m_bLocked;
		uint32	m_nOffset;
	};

	void		Init();
	void		Term();

	SSurface*	FindSurface(uint32 nSlice, uint32 nMipMap);
	bool		LockSurface(SSurface* pSurface, uint32& nWidth, uint32& nHeight, uint32& nPitch, void*& pData);
	bool		UnlockSurface(SSurface* pSurface);

	CTexPixelFormat	m_Format;
	ETextureType	m_eType;
	uint32			m_nNumLocks;
	SSurface*		m_pSurfaces;
	uint32			m_nNumSurfaces;
	uint8*			m_pData;
	uint32			m_nDataSize;
	bool			m_bDataLocked;
};

//converts the texture into another format
bool ConvertTexture(CTextureData& Src, const CTexPixelFormat& Format, CTextureData& Dest);
bool ConvertTexture(CTextureData& Texture, const CTexPixelFormat& Format);

//builds all mip maps from the top level
bool GenerateMipMaps(CTextureData& Texture);

#endif
