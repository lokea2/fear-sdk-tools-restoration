#include "bdefs.h"
#include "BrushHull.h"
#include "editbrush.h"
#include "editpoly.h"
#include "iltoutconverter.h"

void CBrushHull::Write(ILTOutConverter* pOut)
{
	*pOut << m_fHeight;
	*pOut << m_nHullVerts;
	LTVector vPoint;
	for (uint32 i = 0; i < m_nHullVerts; ++i)
	{
		vPoint = m_Verts[m_anHullVerts[i]];
		vPoint.y = m_Bounds.m_Max.y;
		*pOut << vPoint;
	}
}

bool CBrushHull::FindSharedEdge(CEditPoly* pFirst, CEditPoly* pSecond,
	uint32& nStart, uint32& nEnd)
{
	const uint32 nFirstVerts = pFirst->NumVerts();
	const uint32 nSecondVerts = pSecond->NumVerts();

	for (uint32 i = 0; i < nFirstVerts; ++i)
	{
		for (uint32 j = 0; j < nSecondVerts; ++j)
		{
			if (pFirst->Index(i) == pSecond->Index(j))
			{
				for (uint32 k = 0; k < nSecondVerts; ++k)
				{
					if (pFirst->Index((i + 1) % nFirstVerts) == pSecond->Index(k))
					{
						nStart = pFirst->Index(i);
						nEnd = pFirst->Index((i + 1) % nFirstVerts);
						return true;
					}
				}
				break;
			}
		}
	}

	return false;
}

void CBrushHull::Copy(const CBrushHull& other)
{
	m_Verts.CopyArray(other.m_Verts);
	m_fHeight = other.m_fHeight;
	m_nHullVerts = other.m_nHullVerts;
	m_Bounds = other.m_Bounds;
	for (uint32 i = 0; i < 32; ++i)
		m_anHullVerts[i] = other.m_anHullVerts[i];
}

CBrushHull& CBrushHull::operator=(const CBrushHull& other)
{
	if (this != &other)
		Copy(other);
	return *this;
}

void CBrushHull::BuildHull(CEditBrush* pBrush)
{
	m_Verts.CopyArray(pBrush->m_Points);

	const int nPolys = pBrush->m_Polies.GetSize();
	if (nPolys >= 32)
	{
		m_fHeight = 0.0f;
		m_nHullVerts = 0;
		m_Verts.Term();
		return;
	}

	uint32 nTopPolys = 0;
	const LTVector vDown(0.0f, -1.0f, 0.0f);
	for (int i = 0; i < nPolys; ++i)
	{
		LTVector vNormal;
		vNormal = pBrush->m_Polies.Get(i)->Normal();
		if (!(vNormal.Dot(vDown) >= 0.0f))
			nTopPolys |= 1 << i;
	}

	struct SEdge
	{
		uint32 m_nStart;
		uint32 m_nEnd;
	};
	SEdge aEdges[32];
	uint32 nEdges = 0;
	for (int i = 0; i < nPolys; ++i)
	{
		if (nTopPolys & (1 << i))
		{
			CEditPoly* pTop = pBrush->m_Polies[i];
			for (int j = 0; j < nPolys; ++j)
			{
				if (!(nTopPolys & (1 << j)))
				{
					CEditPoly* pSide = pBrush->m_Polies[j];
					uint32 nStart, nEnd;
					if (FindSharedEdge(pTop, pSide, nStart, nEnd))
					{
						aEdges[nEdges].m_nStart = nStart;
						aEdges[nEdges].m_nEnd = nEnd;
						++nEdges;
					}
				}
			}
		}
	}

	if (nEdges < 3)
	{
		m_fHeight = 0.0f;
		m_nHullVerts = 0;
		m_Verts.Term();
		return;
	}

	m_Bounds = pBrush->CalcBoundingBox();
	m_fHeight = m_Bounds.Dims().y;
	m_nHullVerts = nEdges;
	m_anHullVerts[0] = aEdges[0].m_nStart;
	m_anHullVerts[1] = aEdges[0].m_nEnd;
	for (uint32 i = 2; i < m_nHullVerts; ++i)
	{
		uint32 j;
		for (j = 0; j < nEdges; ++j)
		{
			if (aEdges[j].m_nStart == m_anHullVerts[i - 1])
			{
				m_anHullVerts[i] = aEdges[j].m_nEnd;
				break;
			}
		}
		if (j == nEdges)
		{
			m_fHeight = 0.0f;
			m_nHullVerts = 0;
			m_Verts.Term();
			return;
		}
	}

	const CEditVertArray& points = pBrush->m_Points;
	LTVector vPrevious = points[m_anHullVerts[0]];
	for (uint32 i = 1; i < m_nHullVerts; ++i)
	{
		uint32 nPoint = m_anHullVerts[i];
		if (points[nPoint].x == vPrevious.x && points[nPoint].z == vPrevious.z)
		{
			for (uint32 j = i; j < m_nHullVerts - 1; ++j)
				m_anHullVerts[j] = m_anHullVerts[j + 1];
			nPoint = m_anHullVerts[i];
			--m_nHullVerts;
		}
		vPrevious = points[nPoint];
	}

	const uint32 nFirst = m_anHullVerts[0];
	if (points[nFirst].x == vPrevious.x && points[nFirst].z == vPrevious.z)
		--m_nHullVerts;
}

CBrushHull::CBrushHull()
{
	m_fHeight = 0.0f;
	m_nHullVerts = 0;
	m_Verts.Term();
}

CBrushHull::CBrushHull(const CBrushHull& other)
{
	Copy(other);
}

CBrushHull::~CBrushHull()
{
	m_Verts.Term();
}

void CBrushHull::BuildFromBrush(CEditBrush* pBrush)
{
	m_fHeight = 0.0f;
	m_nHullVerts = 0;
	m_Verts.Term();
	BuildHull(pBrush);
}
