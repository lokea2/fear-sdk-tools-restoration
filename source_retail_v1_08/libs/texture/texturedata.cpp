//------------------------------------------------------------------------------
// TextureData.cpp
//
// (File name reconstructed.)
//------------------------------------------------------------------------------
#include "texturedata.h"
#include "ltmath.h"
#include <string.h>

template<class T>
void SwapValues(T& A, T& B)
{
	T Temp = A;
	A = B;
	B = Temp;
}

uint32 CTextureData::GetNumLocks() const
{
	if(m_bDataLocked)
		return m_nNumSurfaces;

	return m_nNumLocks;
}

uint32 CTextureData::GetNumSurfaces() const
{
	return m_nNumSurfaces;
}

bool CTextureData::LockSurface(SSurface* pSurface, uint32& nWidth, uint32& nHeight, uint32& nPitch, void*& pData)
{
	if(!pSurface || pSurface->m_bLocked || m_bDataLocked)
		return false;

	nWidth	= pSurface->m_nWidth;
	nHeight	= pSurface->m_nHeight;
	nPitch	= pSurface->m_nPitch;
	pData	= m_pData + pSurface->m_nOffset;

	pSurface->m_bLocked = true;
	m_nNumLocks++;
	return true;
}

bool CTextureData::UnlockSurface(SSurface* pSurface)
{
	if(!pSurface)
		return false;

	if(!pSurface->m_bLocked)
		return false;

	pSurface->m_bLocked = false;
	m_nNumLocks--;
	return true;
}

bool CTextureData::LockData(void*& pData, uint32& nDataSize)
{
	if((GetNumLocks() > 0) || m_bDataLocked)
		return false;

	m_bDataLocked = true;
	pData		= m_pData;
	nDataSize	= m_nDataSize;
	return true;
}

bool CTextureData::UnlockData()
{
	if(!m_bDataLocked)
		return false;

	m_bDataLocked = false;
	return true;
}

ETextureType CTextureData::GetType() const
{
	return m_eType;
}

const CTexPixelFormat& CTextureData::GetFormat() const
{
	return m_Format;
}

uint32 CTextureData::CalcMemorySize(uint32 nFirstMipMap, const CTexPixelFormat* pFormat) const
{
	if(!pFormat)
		pFormat = &m_Format;

	uint32 nSize = 0;
	for(uint32 nSurface = 0; nSurface < m_nNumSurfaces; nSurface++)
	{
		if(m_pSurfaces[nSurface].m_nMipMap >= nFirstMipMap)
			nSize += pFormat->CalcImageSize(m_pSurfaces[nSurface].m_nWidth, m_pSurfaces[nSurface].m_nHeight);
	}

	return nSize;
}

void CTextureData::Init()
{
	m_eType			= eTexture_None;
	m_nNumLocks		= 0;
	m_pSurfaces		= NULL;
	m_nNumSurfaces	= 0;
	m_pData			= NULL;
	m_nDataSize		= 0;
	m_bDataLocked	= false;
}

void CTextureData::Term()
{
	m_eType = eTexture_None;

	delete [] m_pSurfaces;
	m_pSurfaces		= NULL;
	m_nNumSurfaces	= 0;

	delete [] m_pData;
	m_pData			= NULL;
	m_nDataSize		= 0;
}

void CTextureData::Free()
{
	if(GetNumLocks() == 0)
	{
		m_eType = eTexture_None;

		if(m_pSurfaces)
			delete [] m_pSurfaces;
		m_pSurfaces		= NULL;
		m_nNumSurfaces	= 0;

		if(m_pData)
			delete [] m_pData;
		m_pData			= NULL;
		m_nDataSize		= 0;
	}
}

CTextureData::SSurface* CTextureData::FindSurface(uint32 nSlice, uint32 nMipMap)
{
	for(uint32 nSurface = 0; nSurface < m_nNumSurfaces; nSurface++)
	{
		if((m_pSurfaces[nSurface].m_nSlice == nSlice) && (m_pSurfaces[nSurface].m_nMipMap == nMipMap))
			return &m_pSurfaces[nSurface];
	}

	return NULL;
}

void CTextureData::SSurface::Init(uint32 nSlice, uint32 nMipMap, uint32 nWidth, uint32 nHeight, uint32 nPitch, uint32 nOffset)
{
	m_nSlice	= nSlice;
	m_nMipMap	= nMipMap;
	m_nWidth	= nWidth;
	m_nHeight	= nHeight;
	m_nPitch	= nPitch;
	m_nOffset	= nOffset;
	m_bLocked	= false;
}

CTextureData::CTextureData()
{
	Init();
}

CTextureData::~CTextureData()
{
	Term();
}

bool CTextureData::Copy(const CTextureData& rhs)
{
	if(GetNumLocks() > 0)
		return false;

	Term();

	m_pData = new uint8 [rhs.m_nDataSize];
	if(!m_pData)
	{
		Term();
		return false;
	}
	memcpy(m_pData, rhs.m_pData, rhs.m_nDataSize);
	m_nDataSize = rhs.m_nDataSize;

	m_pSurfaces = new SSurface [rhs.m_nNumSurfaces];
	if(!m_pSurfaces)
	{
		Term();
		return false;
	}
	memcpy(m_pSurfaces, rhs.m_pSurfaces, rhs.m_nNumSurfaces * sizeof(SSurface));
	m_nNumSurfaces = rhs.m_nNumSurfaces;

	m_Format	= rhs.m_Format;
	m_eType		= rhs.m_eType;
	return true;
}

bool CTextureData::Swap(CTextureData& rhs)
{
	if((GetNumLocks() > 0) || (rhs.GetNumLocks() > 0))
		return false;

	SwapValues(m_Format, rhs.m_Format);
	SwapValues(m_eType, rhs.m_eType);
	SwapValues(m_nNumSurfaces, rhs.m_nNumSurfaces);
	SwapValues(m_pSurfaces, rhs.m_pSurfaces);
	SwapValues(m_nDataSize, rhs.m_nDataSize);
	SwapValues(m_pData, rhs.m_pData);
	return true;
}

bool CTextureData::LockSurface(uint32 nSlice, uint32 nMipMap, uint32& nWidth, uint32& nHeight, uint32& nPitch, void*& pData)
{
	return LockSurface(FindSurface(nSlice, nMipMap), nWidth, nHeight, nPitch, pData);
}

bool CTextureData::UnlockSurface(uint32 nSlice, uint32 nMipMap)
{
	return UnlockSurface(FindSurface(nSlice, nMipMap));
}

bool CTextureData::LockSurface(uint32 nSurface, uint32& nWidth, uint32& nHeight, uint32& nPitch, void*& pData)
{
	if(nSurface >= m_nNumSurfaces)
		return false;

	return LockSurface(&m_pSurfaces[nSurface], nWidth, nHeight, nPitch, pData);
}

bool CTextureData::UnlockSurface(uint32 nSurface)
{
	if(nSurface >= m_nNumSurfaces)
		return false;

	return UnlockSurface(&m_pSurfaces[nSurface]);
}

//determines how many mip maps a surface of the given size can have
static uint32 CalcMaxMipMaps(const CTexPixelFormat& Format, uint32 nWidth, uint32 nHeight)
{
	if((nWidth == 0) || (nHeight == 0))
		return 0;

	uint32 nMipMaps = 1;

	if(Format.m_eType == eTexPixel_RGB)
	{
		while((nWidth > 1) || (nHeight > 1))
		{
			nWidth	= LTMAX(1, nWidth >> 1);
			nHeight	= LTMAX(1, nHeight >> 1);
			nMipMaps++;
		}
	}
	else
	{
		//the compressed formats stop at the size of a block
		while((nWidth > 4) && (nHeight > 4))
		{
			nWidth	>>= 1;
			nHeight	>>= 1;
			nMipMaps++;
		}
	}

	return nMipMaps;
}

CTextureData::CTextureData(const CTextureData& rhs)
{
	Init();
	Copy(rhs);
}

CTextureData& CTextureData::operator=(const CTextureData& rhs)
{
	Copy(rhs);
	return *this;
}

bool CTextureData::Create2D(const CTexPixelFormat& Format, uint32 nWidth, uint32 nHeight, uint32 nMipMaps)
{
	Term();

	m_Format	= Format;
	m_eType		= eTexture_2D;

	if(nMipMaps == 0)
		nMipMaps = CalcMaxMipMaps(Format, nWidth, nHeight);
	nMipMaps = LTMIN(nMipMaps, CalcMaxMipMaps(Format, nWidth, nHeight));

	m_pSurfaces = new SSurface [nMipMaps];
	if(!m_pSurfaces)
	{
		Term();
		return false;
	}
	m_nNumSurfaces = nMipMaps;

	uint32 nMipWidth	= nWidth;
	uint32 nMipHeight	= nHeight;
	uint32 nOffset		= 0;
	for(uint32 nMipMap = 0; nMipMap < m_nNumSurfaces; nMipMap++)
	{
		m_pSurfaces[nMipMap].Init(0, nMipMap, nMipWidth, nMipHeight, m_Format.CalcPitch(nMipWidth), nOffset);
		nOffset += m_Format.CalcImageSize(nMipWidth, nMipHeight);

		nMipWidth	= LTMAX(1, nMipWidth >> 1);
		nMipHeight	= LTMAX(1, nMipHeight >> 1);
	}

	m_pData = new uint8 [nOffset];
	if(!m_pData)
	{
		Term();
		return false;
	}
	m_nDataSize = nOffset;
	return true;
}

bool CTextureData::CreateCubeMap(const CTexPixelFormat& Format, uint32 nSize, uint32 nMipMaps)
{
	Term();

	m_Format	= Format;
	m_eType		= eTexture_CubeMap;

	if(nMipMaps == 0)
		nMipMaps = CalcMaxMipMaps(Format, nSize, nSize);
	nMipMaps = LTMIN(nMipMaps, CalcMaxMipMaps(Format, nSize, nSize));

	uint32 nNumSurfaces = nMipMaps * 6;
	m_pSurfaces = new SSurface [nNumSurfaces];
	if(!m_pSurfaces)
	{
		Term();
		return false;
	}
	m_nNumSurfaces = nNumSurfaces;

	uint32 nOffset = 0;
	for(uint32 nFace = 0; nFace < 6; nFace++)
	{
		uint32 nMipSize = nSize;
		for(uint32 nMipMap = 0; nMipMap < nMipMaps; nMipMap++)
		{
			m_pSurfaces[nFace * nMipMaps + nMipMap].Init(nFace, nMipMap, nMipSize, nMipSize, m_Format.CalcPitch(nMipSize), nOffset);
			nOffset += m_Format.CalcImageSize(nMipSize, nMipSize);

			nMipSize = LTMAX(1, nMipSize >> 1);
		}
	}

	m_pData = new uint8 [nOffset];
	if(!m_pData)
	{
		Term();
		return false;
	}
	m_nDataSize = nOffset;
	return true;
}

bool CTextureData::CreateVolume(const CTexPixelFormat& Format, uint32 nWidth, uint32 nHeight, uint32 nDepth, uint32 nMipMaps)
{
	Term();

	m_Format	= Format;
	m_eType		= eTexture_Volume;

	//count the layers of all mip maps
	uint32 nNumSurfaces	= 0;
	uint32 nDepthMips	= 0;
	uint32 nCountDepth	= nDepth;
	while(((nMipMaps == 0) || (nDepthMips < nMipMaps)) && (nCountDepth > 0))
	{
		nNumSurfaces += nCountDepth;
		nCountDepth >>= 1;
		nDepthMips++;
	}

	uint32 nMaxMips = CalcMaxMipMaps(Format, nWidth, nHeight);
	if(nMipMaps == 0)
		nMipMaps = LTMAX(nDepthMips, nMaxMips);
	nMaxMips = LTMAX(nDepthMips, nMaxMips);
	uint32 nNumMips = LTMIN(nMipMaps, nMaxMips);

	//the depth can reach one layer before the other dimensions do
	if(nNumMips > nDepthMips)
		nNumSurfaces += nNumMips - nDepthMips;

	m_pSurfaces = new SSurface [nNumSurfaces];
	if(!m_pSurfaces)
	{
		Term();
		return false;
	}
	m_nNumSurfaces = nNumSurfaces;

	uint32 nMipDepth	= nDepth;
	uint32 nMipWidth	= nWidth;
	uint32 nMipHeight	= nHeight;
	uint32 nSurface		= 0;
	uint32 nOffset		= 0;
	for(uint32 nMipMap = 0; nMipMap < nNumMips; nMipMap++)
	{
		for(uint32 nSlice = 0; nSlice < nMipDepth; nSlice++)
		{
			m_pSurfaces[nSurface].Init(nSlice, nMipMap, nMipWidth, nMipHeight, m_Format.CalcPitch(nMipWidth), nOffset);
			nOffset += m_Format.CalcImageSize(nMipWidth, nMipHeight);
			nSurface++;
		}

		nMipWidth	= LTMAX(1, nMipWidth >> 1);
		nMipHeight	= LTMAX(1, nMipHeight >> 1);
		nMipDepth	= LTMAX(1, nMipDepth >> 1);
	}

	m_pData = new uint8 [nOffset];
	if(!m_pData)
	{
		Term();
		return false;
	}
	m_nDataSize = nOffset;
	return true;
}

void CTextureData::GetDimensions(uint32& nWidth, uint32& nHeight, uint32& nSlices, uint32& nMipMaps) const
{
	nWidth		= 0;
	nHeight		= 0;
	nSlices		= 0;
	nMipMaps	= 0;

	for(uint32 nSurface = 0; nSurface < m_nNumSurfaces; nSurface++)
	{
		nWidth		= LTMAX(nWidth, m_pSurfaces[nSurface].m_nWidth);
		nHeight		= LTMAX(nHeight, m_pSurfaces[nSurface].m_nHeight);
		nSlices		= LTMAX(nSlices, m_pSurfaces[nSurface].m_nSlice + 1);
		nMipMaps	= LTMAX(nMipMaps, m_pSurfaces[nSurface].m_nMipMap + 1);
	}
}

void CTextureData::GetMipDimensions(uint32 nMipMap, uint32& nWidth, uint32& nHeight, uint32& nSlices) const
{
	nWidth		= 0;
	nHeight		= 0;
	nSlices		= 0;

	for(uint32 nSurface = 0; nSurface < m_nNumSurfaces; nSurface++)
	{
		if(m_pSurfaces[nSurface].m_nMipMap == nMipMap)
		{
			nWidth		= LTMAX(nWidth, m_pSurfaces[nSurface].m_nWidth);
			nHeight		= LTMAX(nHeight, m_pSurfaces[nSurface].m_nHeight);
			nSlices		= LTMAX(nSlices, m_pSurfaces[nSurface].m_nSlice + 1);
		}
	}
}
