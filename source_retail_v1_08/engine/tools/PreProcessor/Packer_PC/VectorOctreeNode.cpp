//////////////////////////////////////////////////////////////////////////////
// Vector octree implementation

#include "bdefs.h"

#include "vectoroctreenode.h"

void CVectorOctreeNode::AddVector(const SVectorRange &sNodeRange, const LTVector &vPos, uint32 nIndex)
{
	// If we're full, split
	if (m_nNumVerts == k_nVerticesPerLeaf)
		Split(sNodeRange);

	// If we're not a leaf node, add it to the containing child
	if (m_pChildren)
	{
		SVectorRange sChildRange;
		for (uint32 nChild = 0; nChild < 8; ++nChild)
		{
			GetChildRange(nChild, sNodeRange, &sChildRange);
			if (sChildRange.Contains(vPos))
			{
				m_pChildren[nChild].AddVector(sChildRange, vPos, nIndex);
				return;
			}
		}
	}
	else
	{
		// Allocate our vertex array if we need to
		if (!m_pVertices)
			m_pVertices = new SVertex[k_nVerticesPerLeaf];
		// Add the vector to the list
		m_pVertices[m_nNumVerts].m_vPos = vPos;
		m_pVertices[m_nNumVerts].m_nIndex = nIndex;
		++m_nNumVerts;
	}
}

bool CVectorOctreeNode::FindClosestVector_I(const SVectorRange &sNodeRange, const LTVector &vPos, SVectorRange *pPosRange, float *pMaxDistSqr, LTVector *pResult)
{
	bool bResult = false;

	// If we're a non-leaf node, hand this call off to our children
	if (m_pChildren)
	{
		SVectorRange sChildRange;
		for (uint32 nChild = 0; nChild < 8; ++nChild)
		{
			GetChildRange(nChild, sNodeRange, &sChildRange);
			if (sChildRange.Overlaps(*pPosRange))
			{
				bResult |= m_pChildren[nChild].FindClosestVector_I(sChildRange, vPos, pPosRange, pMaxDistSqr, pResult);
			}
		}
	}
	// Find the closest vertex
	else if (m_pVertices)
	{
		for (uint32 nCurVert = 0; nCurVert < m_nNumVerts; ++nCurVert)
		{
			float fDistSqr = vPos.DistSqr(m_pVertices[nCurVert].m_vPos);
			if (fDistSqr < *pMaxDistSqr)
			{
				*pMaxDistSqr = fDistSqr;
				*pResult = m_pVertices[nCurVert].m_vPos;
				bResult = true;
			}
		}

		if (bResult)
		{
			float fMaxDist = LTSqrt(*pMaxDistSqr);
			*pPosRange = SVectorRange(vPos - LTVector(fMaxDist, fMaxDist, fMaxDist), vPos + LTVector(fMaxDist, fMaxDist, fMaxDist));
		}
	}

	return bResult;
}

void CVectorOctreeNode::Split(const SVectorRange &sNodeRange)
{
	if (m_pChildren)
	{









































		ASSERT(!"Split called on non-leaf octree node!");
		return;
	}

	if (!m_pVertices)
	{
		ASSERT(!"Split called on empty octree node!");
		return;
	}

	// Allocate the children
	m_pChildren = new CVectorOctreeNode[8];

	// Pre-calculate the ranges of the children
	SVectorRange aChildRanges[8];

	for (uint32 nChild = 0; nChild < 8; ++nChild)
	{
		GetChildRange(nChild, sNodeRange, &aChildRanges[nChild]);
	}

	// Filter our vertices into the children
	for (uint32 nCurVert = 0; nCurVert < m_nNumVerts; ++nCurVert)
	{
		for (uint32 nChild = 0; nChild < 8; ++nChild)
		{
			if (aChildRanges[nChild].Contains(m_pVertices[nCurVert].m_vPos))
			{
				m_pChildren[nChild].AddVector(aChildRanges[nChild], m_pVertices[nCurVert].m_vPos, m_pVertices[nCurVert].m_nIndex);
				break;
			}
		}

		ASSERT((nChild < 8) && "Vector could not be filtered into children");
	}

	// Get rid of our vertices
	delete[] m_pVertices;
	m_pVertices = 0;
	m_nNumVerts = 0;
}

void CVectorOctreeNode::GetChildRange(uint32 nChildIndex, const SVectorRange &sParent, SVectorRange *pChild)
{
	LTVector vCenter = (sParent.m_vMin + sParent.m_vMax) * 0.5f;
	switch (nChildIndex)
	{
		case 0 :
			*pChild = SVectorRange(sParent.m_vMin, vCenter);
			break;
		case 1 :
			*pChild = SVectorRange(LTVector(vCenter.x, sParent.m_vMin.y, sParent.m_vMin.z), LTVector(sParent.m_vMax.x, vCenter.y, vCenter.z));
			break;
		case 2 :
			*pChild = SVectorRange(LTVector(sParent.m_vMin.x, sParent.m_vMin.y, vCenter.z), LTVector(vCenter.x, vCenter.y, sParent.m_vMax.z));
			break;
		case 3 :
			*pChild = SVectorRange(LTVector(vCenter.x, sParent.m_vMin.y, vCenter.z), LTVector(sParent.m_vMax.x, vCenter.y, sParent.m_vMax.z));
			break;
		case 4 :
			*pChild = SVectorRange(LTVector(sParent.m_vMin.x, vCenter.y, sParent.m_vMin.z), LTVector(vCenter.x, sParent.m_vMax.y, vCenter.z));
			break;
		case 5 :
			*pChild = SVectorRange(LTVector(vCenter.x, vCenter.y, sParent.m_vMin.z), LTVector(sParent.m_vMax.x, sParent.m_vMax.y, vCenter.z));
			break;
		case 6 :
			*pChild = SVectorRange(LTVector(sParent.m_vMin.x, vCenter.y, vCenter.z), LTVector(vCenter.x, sParent.m_vMax.y, sParent.m_vMax.z));
			break;
		case 7 :
			*pChild = SVectorRange(vCenter, sParent.m_vMax);
			break;
		default :
			ASSERT(!"Invalid octree child range requested");
			break;
	}
}

bool CVectorOctreeNode::FindVectorsInRange(const SVectorRange &sNodeRange, const SVectorRange &sFindRange, TVertexList *pResults)
{
	bool bResult = false;

	// If we're a non-leaf node, hand this call off to our children
	if (m_pChildren)
	{
		SVectorRange sChildRange;
		for (uint32 nChild = 0; nChild < 8; ++nChild)
		{
			GetChildRange(nChild, sNodeRange, &sChildRange);
			if (sChildRange.Overlaps(sFindRange))
			{
				bResult |= m_pChildren[nChild].FindVectorsInRange(sChildRange, sFindRange, pResults);
			}
		}
	}
	// Add the vertices that are in the range
	else if (m_pVertices)
	{
		for (uint32 nCurVert = 0; nCurVert < m_nNumVerts; ++nCurVert)
		{
			if (sFindRange.Contains(m_pVertices[nCurVert].m_vPos))
			{
				pResults->push_back(m_pVertices[nCurVert]);
				bResult = true;
			}
		}
	}

	return bResult;
}
