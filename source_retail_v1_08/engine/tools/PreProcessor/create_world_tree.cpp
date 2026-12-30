
#include "bdefs.h"
#include "prepoly.h"
#include "create_world_tree.h"
#include "geomroutines.h"
#include <algorithm>

// Subdivision size for areas with normal world polies.
PReal GetWorldNodeSize(const char *pInfoString)
{
	ConParse	parse;
	PReal		ret;

	parse.Init(pInfoString);
	if(parse.ParseFind("WorldNodeSize", FALSE, 1))
	{
		ret = (PReal)atof(parse.m_Args[1]);
		return LTMIN(ret, (PReal)1.0);
	}
	else
	{
		return (PReal)1000.0;
	}
}

inline bool ClipPoly(const LTPlane& Plane, const std::vector<LTVector>& InVerts, std::vector<LTVector>& OutVerts)
{
	OutVerts.resize(0);

	uint32 nNumVerts = InVerts.size();
	for(uint32 i = 0; i < nNumVerts; i++)
	{
		const LTVector& v1 = InVerts[i];
		const LTVector& v2 = InVerts[(i + 1) % nNumVerts];

		float fDist1 = Plane.DistTo(v1);
		float fDist2 = Plane.DistTo(v2);

		bool bIn1 = (fDist1 > 0.0f);
		bool bIn2 = (fDist2 > 0.0f);

		if(bIn1 && bIn2)
		{
			OutVerts.push_back(v1);
		}
		else if(bIn1)
		{
			OutVerts.push_back(v1);
			OutVerts.push_back(v1 + (v2 - v1) * fDist1 / (fDist1 - fDist2));
		}
		else if(bIn2)
		{
			OutVerts.push_back(v1 + (v2 - v1) * fDist1 / (fDist1 - fDist2));
		}
	}

	return OutVerts.size() > 3;
}

inline bool base_IsPtInBox(const LTVector *pPt, const LTVector *pBoxMin, const LTVector *pBoxMax)
{
	return (pPt->x >= pBoxMin->x) && (pPt->y >= pBoxMin->y) && (pPt->z >= pBoxMin->z) &&
		(pPt->x <= pBoxMax->x) && (pPt->y <= pBoxMax->y) && (pPt->z <= pBoxMax->z);
}

static bool DoesPolyIntersectNode(CPrePoly *pPoly, WorldTreeNode *pNode)
{
	uint32			i, j;
	bool			bOutside;

	// Trivial reject if all points are outside any of the planes..
	for(i=0; i < NUM_WTPLANES; i++)
	{
		LTPlane thePlane = pNode->SetupPlane(i);

		bOutside = true;
		for(j=0; j < pPoly->NumVerts(); j++)
		{
			if(thePlane.DistTo(pPoly->Pt(j)) > 0.0f)
			{
				bOutside = false;
				break;
			}
		}

		if(bOutside)
			return false;
	}

	// Trivial accept..
	for(i=0; i < pPoly->NumVerts(); i++)
	{
		if(base_IsPtInBox(&pPoly->Pt(i), &pNode->m_BBoxMin, &pNode->m_BBoxMax))
		{
			return true;
		}
	}
	static std::vector<LTVector> vVerts[2];
	vVerts[0].resize(0);
	vVerts[1].resize(0);
	uint32 nSrc = 0;
	uint32 nDst = 1;
	vVerts[nSrc].resize(pPoly->NumVerts());
	for(i=0; i < pPoly->NumVerts(); i++)
	{
		vVerts[nSrc][i] = pPoly->Pt(i);
	}
	for(i=0; i < NUM_WTPLANES; i++)
	{
		LTPlane thePlane = pNode->SetupPlane(i);
		if(!ClipPoly(thePlane, vVerts[nSrc], vVerts[nDst]))
			return false;
		std::swap(nSrc, nDst);
	}
	return true;
}
static bool CWTCallback(WorldTree *pWorldTree,
	WorldTreeNode *pNode,
	CMoArray<CPrePoly*> *pPolies,
	CMoArray<CPrePoly*> *pInsidePolies,
	PReal fWorldNodeSize)
{
	bool bMainWorld = false;
	for(uint32 i=0; i < pPolies->GetSize(); i++)
	{
		if(DoesPolyIntersectNode(pPolies->Get(i), pNode))
		{
			pInsidePolies->Append(pPolies->Get(i));
			bMainWorld = true;
		}
	}
	if(bMainWorld)
	{
		return pNode->m_MinSize > fWorldNodeSize;
	}
	else
	{
		return false;
	}
}
bool CreateNodes_R(	WorldTree *pWorldTree, WorldTreeNode *pNode,
					PVector *pMin, PVector *pMax, uint32 depth, CMoArray<CPrePoly*> *pPolies,
					PReal fWorldNodeSize)
{
	WorldTreeNode			*pChild;
	uint32					i;
	pNode->TermChildren();
	++pWorldTree->m_nNodes;
	if(depth > pWorldTree->m_nDepth)
	{
		pWorldTree->m_nDepth = depth;
	}
	pNode->SetBBox(*pMin, *pMax);
	ASSERT(depth < MAX_NODE_LEVEL);

	CMoArray<CPrePoly*>	insidePolies;

	// Subdivide?
	insidePolies.SetCacheSize(pPolies->GetSize() / 2); // For speed...
	if(depth < MAX_NODE_LEVEL &&
		CWTCallback(pWorldTree, pNode, pPolies, &insidePolies, fWorldNodeSize))
	{
		if(!pNode->Subdivide())
			return false;

		// Recurse
		for(i=0; i < MAX_WTNODE_CHILDREN; i++)
		{
			pChild = pNode->m_ChildrenA[i];

			if(!CreateNodes_R(pWorldTree, pChild,
				&pChild->m_BBoxMin, &pChild->m_BBoxMax, depth+1, &insidePolies, fWorldNodeSize))
			{
				pNode->Term();
				return false;
			}
		}
	}

	return true;
}


bool CreateWorldTree(WorldTree *pWorldTree, CPreWorld *pWorld, const char *pInfoString)
{
	// Figure out node sizes.
	PReal fWorldNodeSize = GetWorldNodeSize(pInfoString);

	pWorldTree->Term();

	CMoArray<CPrePoly*> rootPolies;

	bool bFirstVert = true;
	PVector minBox(0.0f, 0.0f, 0.0f);
	PVector maxBox(0.0f, 0.0f, 0.0f);

	rootPolies.SetCacheSize(4096);

	for(GPOS pos = pWorld->m_Polies; pos; )
	{
		CPrePoly *pPoly = pWorld->m_Polies.GetNext(pos);

		uint32 nFlags = pPoly->GetSurfaceFlags();
		if((nFlags & 0x18) && !(nFlags & 0x02))
		{
			rootPolies.Append(pPoly);
		}

		for(uint32 i = 0; i < pPoly->NumVerts(); i++)
		{
			const PVector& vPt = pPoly->Pt(i);
			if(bFirstVert)
			{
				minBox = vPt;
				maxBox = vPt;
				bFirstVert = false;
			}
			else
			{
				minBox.Min(vPt);
				maxBox.Max(vPt);
			}
		}
	}

	return CreateNodes_R(pWorldTree, &pWorldTree->m_RootNode,
		&minBox, &maxBox, 0, &rootPolies, fWorldNodeSize);
}
