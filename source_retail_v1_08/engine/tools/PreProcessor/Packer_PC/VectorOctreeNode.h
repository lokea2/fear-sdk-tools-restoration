//////////////////////////////////////////////////////////////////////////////
// Vector octree, used by the T-junction fixing in the PC render tree

#ifndef __VECTOROCTREENODE_H__
#define __VECTOROCTREENODE_H__

#include <vector>
#include <float.h>

// 3-D range class (aka YAAABB) for the vector octree
struct SVectorRange
{
	SVectorRange() : m_vMin(FLT_MAX, FLT_MAX, FLT_MAX), m_vMax(-FLT_MAX, -FLT_MAX, -FLT_MAX) {}
	SVectorRange(const SVectorRange &sOther) : m_vMin(sOther.m_vMin), m_vMax(sOther.m_vMax) {}
	SVectorRange(const LTVector &vMin, const LTVector &vMax) : m_vMin(vMin), m_vMax(vMax) {}
	SVectorRange &operator=(const SVectorRange &sOther) {
		m_vMin = sOther.m_vMin;
		m_vMax = sOther.m_vMax;
		return *this;
	}

	bool Overlaps(const SVectorRange &sOther) const 
	{
		return (m_vMin.x <= sOther.m_vMax.x) && (m_vMin.y <= sOther.m_vMax.y) && (m_vMin.z <= sOther.m_vMax.z) &&
			(m_vMax.x >= sOther.m_vMin.x) && (m_vMax.y >= sOther.m_vMin.y) && (m_vMax.z >= sOther.m_vMin.z);
	}
	bool Contains(const LTVector &vPos) const 
	{
		return (m_vMin.x <= vPos.x) && (m_vMin.y <= vPos.y) && (m_vMin.z <= vPos.z) && 
			(m_vMax.x >= vPos.x) && (m_vMax.y >= vPos.y) && (m_vMax.z >= vPos.z);
	}
	void Expand(const SVectorRange &sOther)
	{
		m_vMin.Min(sOther.m_vMin);
		m_vMax.Max(sOther.m_vMax);
	}
	void Expand(const LTVector &vPos)
	{
		m_vMin.Min(vPos);
		m_vMax.Max(vPos);
	}
	void Expand(float fValue)
	{
		m_vMin.x -= fValue;
		m_vMin.y -= fValue;
		m_vMin.z -= fValue;
		m_vMax.x += fValue;
		m_vMax.y += fValue;
		m_vMax.z += fValue;
	}
	SVectorRange Intersection(const SVectorRange &sOther) const {
		SVectorRange sResult;
		sResult.m_vMin = m_vMin.GetMax(sOther.m_vMin);
		sResult.m_vMax = m_vMax.GetMin(sOther.m_vMax);
		return sResult;
	}
public:
	LTVector m_vMin, m_vMax;
};

// Octree node for spatially sorting vectors.  Used by the T-Junction fixing for reducing the order of the searches
class CVectorOctreeNode
{
public:
	// A vector stored in the tree, along with an index supplied by the caller
	struct SVertex
	{
		LTVector m_vPos;
		uint32 m_nIndex;
	};

	CVectorOctreeNode() : 
		m_pChildren(0),
		m_pVertices(0),
		m_nNumVerts(0)
	{
	}
	~CVectorOctreeNode() {
		delete[] m_pChildren;
		delete[] m_pVertices;
	}

	// Add a vector to the node, or its children
	void AddVector(const SVectorRange &sNodeRange, const LTVector &vPos, uint32 nIndex);
	// Find the vector closest to a position, within a maximum distance
	bool FindClosestVector(const SVectorRange &sNodeRange, const LTVector &vPos, float fMaxDist, LTVector *pResult)
	{
		// Pre-calculate the range of the position
		SVectorRange sPosRange(vPos - LTVector(fMaxDist, fMaxDist, fMaxDist), vPos + LTVector(fMaxDist, fMaxDist, fMaxDist));
		// Pre-calculate the distance squared
		float fMaxDistSqr = fMaxDist * fMaxDist;
		// Do the work
		return FindClosestVector_I(sNodeRange, vPos, &sPosRange, &fMaxDistSqr, pResult);
	}

	typedef std::vector<SVertex> TVertexList;
	bool FindVectorsInRange(const SVectorRange &sNodeRange, const SVectorRange &sFindRange, TVertexList *pResults);

private:
	// This node's vertices are full.  Split this node into children.
	void Split(const SVectorRange &sNodeRange);
	// Internal adaptor function for FindClosestVector to avoid re-calculating things per-node
	bool FindClosestVector_I(const SVectorRange &sNodeRange, const LTVector &vPos, SVectorRange *pPosRange, float *pMaxDistSqr, LTVector *pResult);
	// Get the range for a child
	void GetChildRange(uint32 nChildIndex, const SVectorRange &sParent, SVectorRange *pChild);

	// This node's children (exclusive with m_pVertices)
	CVectorOctreeNode *m_pChildren;
	// This node's vertices (exclusive with m_pChildren)
	SVertex *m_pVertices;
	enum { k_nVerticesPerLeaf = 256 };
	// Current number of vertices in the node
	uint32 m_nNumVerts;
};

#endif // __VECTOROCTREENODE_H__
