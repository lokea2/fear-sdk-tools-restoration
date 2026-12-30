#include "bdefs.h"
#include "VertexFormatMgr.h"
#include <math.h>
#include <windows.h>

static SVertexDeclElement g_EndVertexElement = { 0xFF, 0, 17, 0, 0, 0 };

typedef void (*TExpandFn)(const void* pSrc, float* pDst);
typedef void (*TCompressFn)(const float* pSrc, void* pDst);

class CVertexConverter
{
public:
	CVertexConverter(const SVertexDeclElement* pSrcDecl, const SVertexDeclElement* pDstDecl);
	~CVertexConverter();
	void ConvertVertex(const void* pSrc, void* pDst);
private:
	void BuildConversionTable();
	static void Expand_NULL(const void* pSrc, float* pDst);
	static void Compress_NULL(const float* pSrc, void* pDst);
	static void Expand_Float1(const void* pSrc, float* pDst);
	static void Expand_Float2(const void* pSrc, float* pDst);
	static void Expand_Float3(const void* pSrc, float* pDst);
	static void Expand_Float4(const void* pSrc, float* pDst);
	static void Expand_Color(const void* pSrc, float* pDst);
	static void Expand_UByte4(const void* pSrc, float* pDst);
	static void Compress_Float1(const float* pSrc, void* pDst);
	static void Compress_Float2(const float* pSrc, void* pDst);
	static void Compress_Float3(const float* pSrc, void* pDst);
	static void Compress_Float4(const float* pSrc, void* pDst);
	static void Compress_Color(const float* pSrc, void* pDst);
	static void Compress_UByte4(const float* pSrc, void* pDst);
	static TExpandFn GetExpandFn(uint32 nType);
	static TCompressFn GetCompressFn(uint32 nType);
	const SVertexDeclElement*	m_pSrcDecl;
	const SVertexDeclElement*	m_pDstDecl;
	std::vector<uint32>			m_aElementMap;
};

void CVertexConverter::Expand_NULL(const void* pSrc, float* pDst)
{
	ASSERT(!"Invalid vertex data expansion found");
}






void CVertexConverter::Compress_NULL(const float* pSrc, void* pDst)
{
	ASSERT(!"Invalid vertex data compression found");
}

void CVertexConverter::Expand_Float1(const void* pSrc, float* pDst)
{
	const float* pSrcF = (const float*)pSrc;
	pDst[0] = pSrcF[0];
	pDst[1] = 0.0f;
	pDst[2] = 0.0f;
	pDst[3] = 1.0f;
}

void CVertexConverter::Expand_Float2(const void* pSrc, float* pDst)
{
	const float* pSrcF = (const float*)pSrc;
	pDst[0] = pSrcF[0];
	pDst[1] = pSrcF[1];
	pDst[2] = 0.0f;
	pDst[3] = 1.0f;
}

void CVertexConverter::Expand_Float3(const void* pSrc, float* pDst)
{
	const float* pSrcF = (const float*)pSrc;
	pDst[0] = pSrcF[0];
	pDst[1] = pSrcF[1];
	pDst[2] = pSrcF[2];
	pDst[3] = 1.0f;
}

void CVertexConverter::Expand_Float4(const void* pSrc, float* pDst)
{
	const float* pSrcF = (const float*)pSrc;
	pDst[0] = pSrcF[0];
	pDst[1] = pSrcF[1];
	pDst[2] = pSrcF[2];
	pDst[3] = pSrcF[3];
}

void CVertexConverter::Expand_Color(const void* pSrc, float* pDst)
{
	const uint8* pSrcB = (const uint8*)pSrc;
	const float fInv255 = 1.0f / 255.0f;
	pDst[0] = pSrcB[0] * fInv255;
	pDst[1] = pSrcB[1] * fInv255;
	pDst[2] = pSrcB[2] * fInv255;
	pDst[3] = pSrcB[3] * fInv255;
}

void CVertexConverter::Expand_UByte4(const void* pSrc, float* pDst)
{
	const uint8* pSrcB = (const uint8*)pSrc;
	pDst[0] = (float)pSrcB[0];
	pDst[1] = (float)pSrcB[1];
	pDst[2] = (float)pSrcB[2];
	pDst[3] = (float)pSrcB[3];
}

void CVertexConverter::Compress_Float1(const float* pSrc, void* pDst)
{
	float* pDstF = (float*)pDst;
	pDstF[0] = pSrc[0];
}

void CVertexConverter::Compress_Float2(const float* pSrc, void* pDst)
{
	float* pDstF = (float*)pDst;
	pDstF[0] = pSrc[0];
	pDstF[1] = pSrc[1];
}

void CVertexConverter::Compress_Float3(const float* pSrc, void* pDst)
{
	float* pDstF = (float*)pDst;
	pDstF[0] = pSrc[0];
	pDstF[1] = pSrc[1];
	pDstF[2] = pSrc[2];
}

void CVertexConverter::Compress_Float4(const float* pSrc, void* pDst)
{
	float* pDstF = (float*)pDst;
	pDstF[0] = pSrc[0];
	pDstF[1] = pSrc[1];
	pDstF[2] = pSrc[2];
	pDstF[3] = pSrc[3];
}

void CVertexConverter::Compress_Color(const float* pSrc, void* pDst)
{
	uint8* pDstB = (uint8*)pDst;
	pDstB[0] = (uint8)(pSrc[0] * 255.0f);
	pDstB[1] = (uint8)(pSrc[1] * 255.0f);
	pDstB[2] = (uint8)(pSrc[2] * 255.0f);
	pDstB[3] = (uint8)(pSrc[3] * 255.0f);
}

void CVertexConverter::Compress_UByte4(const float* pSrc, void* pDst)
{
	uint8* pDstB = (uint8*)pDst;
	pDstB[0] = (uint8)pSrc[0];
	pDstB[1] = (uint8)pSrc[1];
	pDstB[2] = (uint8)pSrc[2];
	pDstB[3] = (uint8)pSrc[3];
}

inline TExpandFn CVertexConverter::GetExpandFn(uint32 nType)
{
	static TExpandFn s_aExpandFns[] =
	{
		Expand_Float1,
		Expand_Float2,
		Expand_Float3,
		Expand_Float4,
		Expand_Color,
		Expand_UByte4,
	};

	if( nType > LTARRAYSIZE(s_aExpandFns) )
		return Expand_NULL;
	return s_aExpandFns[nType];
}

inline TCompressFn CVertexConverter::GetCompressFn(uint32 nType)
{
	static TCompressFn s_aCompressFns[] =
	{
		Compress_Float1,
		Compress_Float2,
		Compress_Float3,
		Compress_Float4,
		Compress_Color,
		Compress_UByte4,
	};

	if( nType > LTARRAYSIZE(s_aCompressFns) )
		return Compress_NULL;
	return s_aCompressFns[nType];
}

CVertexConverter::CVertexConverter(const SVertexDeclElement* pSrcDecl, const SVertexDeclElement* pDstDecl) :
	m_pSrcDecl(pSrcDecl),
	m_pDstDecl(pDstDecl)
{
	BuildConversionTable();
}

CVertexConverter::~CVertexConverter()
{
}

void CVertexConverter::BuildConversionTable()
{
	uint32 nDstElements = 0;
	CVertexFormatMgr::ValidateVertexDecl(m_pDstDecl, &nDstElements);
	m_aElementMap.resize(nDstElements - 1, 0);

	const SVertexDeclElement* pDstElem = m_pDstDecl;
	for( std::vector<uint32>::iterator it = m_aElementMap.begin(); it != m_aElementMap.end(); ++it, ++pDstElem )
	{
		uint32 nBestIndex = (uint32)-1;
		float fBestScore = 0.0f;
		uint32 nSrcIndex = 0;
		for( const SVertexDeclElement* pSrcElem = m_pSrcDecl;
			 memcmp(pSrcElem, &g_EndVertexElement, sizeof(SVertexDeclElement)) != 0;
			 ++pSrcElem, ++nSrcIndex )
		{
			float fScore = 0.0f;
			if( pSrcElem->m_nUsage == pDstElem->m_nUsage )
			{
				fScore = (15.0f - (float)fabs((float)pSrcElem->m_nUsageIndex - (float)pDstElem->m_nUsageIndex)) + 100.0f;
			}

			if( fScore > fBestScore )
			{
				fBestScore = fScore;
				nBestIndex = nSrcIndex;
			}
		}

		*it = nBestIndex;
	}
}

void CVertexConverter::ConvertVertex(const void* pSrc, void* pDst)
{
	const SVertexDeclElement* pDstElem = m_pDstDecl;
	for( std::vector<uint32>::iterator it = m_aElementMap.begin(); it != m_aElementMap.end(); ++it, ++pDstElem )
	{
		if( *it == (uint32)-1 )
		{
			float aDefault[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
			GetCompressFn(pDstElem->m_nType)(aDefault, pDst);
		}
		else
		{
			float aTemp[4];
			const SVertexDeclElement* pSrcElem = &m_pSrcDecl[*it];
			GetExpandFn(pSrcElem->m_nType)((const uint8*)pSrc + pSrcElem->m_nOffset, aTemp);
			GetCompressFn(pDstElem->m_nType)(aTemp, (uint8*)pDst + pDstElem->m_nOffset);
		}
	}
}

bool CVertexFormatMgr::ValidateVertexElement(const SVertexDeclElement* pElement)
{
	if( pElement->m_nStream > g_EndVertexElement.m_nStream )
		return false;
	if( pElement->m_nType > 17 )
		return false;
	if( pElement->m_nMethod > 6 )
		return false;
	if( pElement->m_nUsage > 13 )
		return false;
	if( pElement->m_nUsageIndex > 15 )
		return false;
	if( (pElement->m_nUsage == 5) && (pElement->m_nUsageIndex > 8) )
		return false;
	if( (pElement->m_nStream != 0) && (memcmp(pElement, &g_EndVertexElement, sizeof(SVertexDeclElement)) != 0) )
		return false;
	return true;
}

bool CVertexFormatMgr::ValidateVertexDecl(const SVertexDeclElement* pDecl, uint32* pNumElements)
{
	if( !pDecl )
		return false;

	uint32 nCount = 0;
	const SVertexDeclElement* pCur = pDecl;
	while( memcmp(pCur, &g_EndVertexElement, sizeof(SVertexDeclElement)) != 0 )
	{
		if( IsBadReadPtr(pCur, sizeof(SVertexDeclElement)) )
			return false;
		if( !ValidateVertexElement(pCur) )
			return false;
		++pCur;
		++nCount;
	}

	if( pNumElements )
		*pNumElements = nCount + 1;

	return true;
}

uint32 CVertexFormatMgr::GetNumVertexElements(const SVertexDeclElement* pDecl)
{
	uint32 nNumElements = 0;
	ValidateVertexDecl(pDecl, &nNumElements);
	return nNumElements;
}

bool CVertexFormatMgr::CompareVertexDecls(const SVertexDeclElement* pDecl1, const SVertexDeclElement* pDecl2)
{
	uint32 nNumElements1 = 0;
	if( !ValidateVertexDecl(pDecl1, &nNumElements1) )
		return false;

	uint32 nNumElements2 = 0;
	if( !ValidateVertexDecl(pDecl2, &nNumElements2) )
		return false;

	if( nNumElements1 != nNumElements2 )
		return false;

	if( memcmp(pDecl1, pDecl2, sizeof(SVertexDeclElement) * nNumElements1) != 0 )
		return false;

	return true;
}






















































uint32 CVertexFormatMgr::GetMinVertexStride(const SVertexDeclElement* pDecl)
{
	if( !ValidateVertexDecl(pDecl, NULL) )
	{
		ASSERT(!"Invalid vertex format encountered");
		return 0;
	}

	uint32 nMinStride = 0;
	const SVertexDeclElement* pCur = pDecl;
	while( memcmp(pCur, &g_EndVertexElement, sizeof(SVertexDeclElement)) != 0 )
	{
		uint32 nElemSize;
		switch( pCur->m_nType )
		{
		case 0:
		case 4:
		case 5:
		case 6:
		case 8:
		case 9:
		case 11:
		case 13:
		case 14:
		case 15:
			nElemSize = 4;
			break;
		case 1:
		case 7:
		case 10:
		case 12:
		case 16:
			nElemSize = 8;
			break;
		case 2:
			nElemSize = 12;
			break;
		case 3:
			nElemSize = 16;
			break;
		default:
			nElemSize = 0;
			break;
		}

		uint32 nEndOffset = pCur->m_nOffset + nElemSize;
		if( nMinStride < nEndOffset )
			nMinStride = nEndOffset;

		++pCur;
	}

	return nMinStride;
}
bool CVertexFormatMgr::ConvertVertices(
	uint32 nNumVerts,
	const SVertexDeclElement* pSrcDecl,
	const void* pSrcData,
	uint32 nSrcStride,
	const SVertexDeclElement* pDstDecl,
	void* pDstData,
	uint32 nDstStride)
{
	if( !nNumVerts ||
		!ValidateVertexDecl(pSrcDecl, NULL) ||
		!ValidateVertexDecl(pDstDecl, NULL) ||
		(nSrcStride < GetMinVertexStride(pSrcDecl)) ||
		(nDstStride < GetMinVertexStride(pDstDecl)) ||
		IsBadReadPtr(pSrcData, nNumVerts * nSrcStride) ||
		IsBadWritePtr(pDstData, nNumVerts * nDstStride) )
	{
		ASSERT(!"Invalid vertex conversion request encountered");
		return false;
	}

	CVertexConverter cConverter(pSrcDecl, pDstDecl);
	const uint8* pCurSrc = (const uint8*)pSrcData;
	uint8* pCurDst = (uint8*)pDstData;
	do
	{
		cConverter.ConvertVertex(pCurSrc, pCurDst);
		pCurDst += nDstStride;
		pCurSrc += nSrcStride;
	}
	while( --nNumVerts );

	return true;
}
