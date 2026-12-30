#ifndef __VERTEXFORMATMGR_H__
#define __VERTEXFORMATMGR_H__

#include "ltbasedefs.h"

struct SVertexDeclElement
{
	uint16	m_nStream;
	uint16	m_nOffset;
	uint8	m_nType;
	uint8	m_nMethod;
	uint8	m_nUsage;
	uint8	m_nUsageIndex;
};

class CVertexFormatMgr
{
public:
	static bool		ValidateVertexElement(const SVertexDeclElement* pElement);
	static bool		ValidateVertexDecl(const SVertexDeclElement* pDecl, uint32* pNumElements = NULL);
	static uint32	GetNumVertexElements(const SVertexDeclElement* pDecl);
	static bool		CompareVertexDecls(const SVertexDeclElement* pDecl1, const SVertexDeclElement* pDecl2);
	static uint32	GetMinVertexStride(const SVertexDeclElement* pDecl);
	static bool		ConvertVertices(
		uint32 nNumVerts,
		const SVertexDeclElement* pSrcDecl,
		const void* pSrcData,
		uint32 nSrcStride,
		const SVertexDeclElement* pDstDecl,
		void* pDstData,
		uint32 nDstStride);
};

#endif
