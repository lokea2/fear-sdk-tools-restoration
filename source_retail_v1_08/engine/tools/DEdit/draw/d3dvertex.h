//------------------------------------------------------------------
// d3dvertex.h
//
// The vertices that the renderer passes to Direct3D
// (File and class names reconstructed.)
//------------------------------------------------------------------
#ifndef __D3DVERTEX_H__
#define __D3DVERTEX_H__

#include "ltbasedefs.h"

//the specular color of all the vertices, the alpha is the amount of the fog
#define D3DVERTEX_SPECULAR		0xC0000000

//puts a color together (the name is ours)
inline uint32 MakeColor(uint8 nR, uint8 nG, uint8 nB, uint8 nA)
{
	return ((uint32)nA << 24) | ((uint32)nR << 16) | ((uint32)nG << 8) | (uint32)nB;
}

//a vertex of a line
#define LINEVERTEX_FORMAT		(D3DFVF_XYZ | D3DFVF_DIFFUSE)

class CLineVertex
{
public:
	CLineVertex()		{}

	LTVector	m_vPos;
	uint32		m_nColor;
};

//a vertex without a texture
#define FLATVERTEX_FORMAT		(D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_SPECULAR)

class CFlatVertex
{
public:
	CFlatVertex()		{}

	LTVector	m_vPos;
	LTVector	m_vNormal;
	uint32		m_nColor;
	uint32		m_nSpecular;
};

//a vertex with a texture
#define TEXTUREDVERTEX_FORMAT	(D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1)

class CTexturedVertex
{
public:
	CTexturedVertex()	{}

	LTVector	m_vPos;
	LTVector	m_vNormal;
	uint32		m_nColor;
	uint32		m_nSpecular;
	float		m_fU, m_fV;
};

#endif
