//------------------------------------------------------------------
//
//	FILE	  : BspGen.cpp
//
//	PURPOSE	  : Implements the CBspGen class.
//
//	CREATED	  : 2nd May 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------



// Includes....
#include "bdefs.h"
#include "bspgen.h"
#include "threads.h"
#include "pregeometry.h"
#include "splitpoly.h"
#include "processing.h"
#include "preworld.h"


#define POLYTYPE_SKY       0
#define POLYTYPE_NORMAL    1
#define NUM_POLYTYPES      2


// FEAR's surface flag bits for the two BSP polygon classes.
// Both flags are in the low byte on x86.
static const uint32 BSP_SURF_SKY = 0x02;
static const uint32 BSP_SURF_NORMAL = 0x08;

typedef std::vector<CPrePoly*> TSplitPolyList;

static uint32 GetPolyType(CPrePoly *pPoly)
{
	if (pPoly->GetSurfaceFlags() & BSP_SURF_SKY)
		return POLYTYPE_SKY;
	else if (pPoly->GetSurfaceFlags() & BSP_SURF_NORMAL)
		return POLYTYPE_NORMAL;
	else
		return NUM_POLYTYPES;
}

class CPolyList
{
	public:

		void		AddTail(CPrePoly *pPoly)
		{
			uint32 type = GetPolyType(pPoly);
			if (type >= NUM_POLYTYPES)
				return;

			m_PolyLists[type].push_back(pPoly);
		}

		uint32		GetSize()
		{
			uint32 i, total;

			total=0;
			for(i=0; i < NUM_POLYTYPES; i++)
			{
				total += m_PolyLists[i].size();
			}
			return total;
		}

		TSplitPolyList*	GetFirstList()
		{
			uint32 i;

			for(i=0; i < NUM_POLYTYPES; i++)
			{
				if(m_PolyLists[i].size() != 0)
					return &m_PolyLists[i];
			}
			
			return NULL;
		}

		TSplitPolyList	m_PolyLists[NUM_POLYTYPES];
};




















// Compare only a prefix of large polygon lists.
#define BSP_BALANCE_SKIP 13
#define BSP_BALANCE_MAXSEARCH (BSP_BALANCE_SKIP * BSP_BALANCE_SKIP)

typedef struct
{
	int		m_nAxisAligned;
	int		m_nAddedPolies;
	int		m_MaxSide, m_SideDiff;
	PReal	m_Weight; 
	DWORD	m_Index;
	CPrePoly *m_pPoly;
} SplitSelector;

static void UpdatePolyReplacements(CNode *pRoot)
{
	while (IsValidNode(pRoot))
	{
		if (pRoot->m_pPoly->m_pReplacement)
			pRoot->m_pPoly = pRoot->m_pPoly->m_pReplacement;

		UpdatePolyReplacements(pRoot->m_Sides[BackSide]);
		pRoot = pRoot->m_Sides[FrontSide];
	}
}

static PReal CountNodes(CNode *pRoot)
{
	if (!IsValidNode(pRoot))
		return 0.0f;

	return (PReal)(1.0) + CountNodes(pRoot->m_Sides[0]) + CountNodes(pRoot->m_Sides[1]);
}


static inline PReal GetSelectorWeight(SplitSelector *pSplit, uint32 nLevel)
{
	PReal fBalance = (PReal)pow(0.9, (double)nLevel);

	PReal addedPolyFactor, diffFactor;

	addedPolyFactor = (PReal)pSplit->m_nAddedPolies * (1.0f - fBalance);
	diffFactor = (PReal)pSplit->m_SideDiff * fBalance;

	return diffFactor + addedPolyFactor;
}

static PReal CalcBalance(CNode *pRoot)
{
	if (!IsValidNode(pRoot))
		return (PReal)1.0;

	// Get the count on either side
	PReal fLeft = CountNodes(pRoot->m_Sides[0]);
	PReal fRight = CountNodes(pRoot->m_Sides[1]);

	// This is definately a balanced node
	if ((fLeft + fRight) <= 1.0f)
		return 1.0f;

	// Get a number [0.5..1] describing the balancing of the number of nodes
	PReal fBalance = 1.0f - ((PReal)fabs(fRight - fLeft) / ((fLeft + fRight + (PReal)1.0f) * (PReal)2.0));

	// Get the balance of the children
	PReal fLeftBalance = CalcBalance(pRoot->m_Sides[0]);
	PReal fRightBalance = CalcBalance(pRoot->m_Sides[1]);

	// Return the node count balance * the average child balance
	return fBalance * (PReal)0.5 + (fLeftBalance + fRightBalance) * (PReal)0.25;
}














static CNode* AddNode(CNodeList &nodeList, CPrePoly *pPoly)
{
	CNode *pNode = new CNode;
	pNode->m_pPoly = pPoly;
	nodeList.AddTail(pNode);
	return pNode;
}

static inline int GetQuickSide(const LTPlane *pPlane, const CPrePoly *pPoly)
{
	// Handle an obviously front/back side polygon
	PReal centerDist = pPlane->DistTo(pPoly->GetCenter());
	if (centerDist > pPoly->GetRadius())
		return FrontSide;
	else if (centerDist < -pPoly->GetRadius())
		return BackSide;

	DWORD i;
	PReal dot;
	int nFront=0, nBack=0;
	
	for(i=0; i < pPoly->NumVerts(); i++)
	{
		dot = pPlane->m_Normal.Dot(pPoly->Pt(i)) - pPlane->m_Dist;
		if(dot > POINT_SIDE_EPSILON)
		{
			if(nBack)
				return Intersect;

			++nFront;
		}
		else if(dot < -POINT_SIDE_EPSILON)
		{
			if(nFront)
				return Intersect;

			++nBack;
		}
	}

	if(nBack == 0)
	{
		// Deal with co-planar polygons
		if (nFront == 0)
		{
			if (pPlane->m_Normal.Dot(pPoly->Normal()) >= 0.0f)
				return FrontSide;
			else
				return BackSide;
		}
		else
			return FrontSide;
	}
	else if(nFront == 0)
		return BackSide;
	else
		return Intersect;
}

static bool CalcSplitSelector(CPolyList &polies, CPrePoly *pPoly, SplitSelector &result, uint32 nLevel)
{
	result.m_nAddedPolies = result.m_nAxisAligned = 0;
	result.m_MaxSide = result.m_SideDiff = 0;
	result.m_pPoly = pPoly;
		
	TSplitPolyList *pList = polies.GetFirstList();
	if (!pList)
		return false;

	int nFrontSide = 0;
	int nBackSide = 0;

	// Don't search through the whole list...
	uint32 nSearchCount = (pList->size() > (BSP_BALANCE_SKIP * BSP_BALANCE_SKIP)) ? (pList->size()  / BSP_BALANCE_SKIP) : pList->size();
	nSearchCount = LTMIN(nSearchCount, BSP_BALANCE_MAXSEARCH);

	for(TSplitPolyList::iterator it = pList->begin(); nSearchCount && it != pList->end(); --nSearchCount, ++it)
	{
		CPrePoly *pComparePoly = *it;

		if(pPoly == pComparePoly)
			continue;
	
		LTPlane plane(pPoly->Normal(), pPoly->Dist());
		int side = GetQuickSide(&plane, pComparePoly);
		if( side == Intersect )
		{
			++result.m_nAddedPolies;
		}
		else
		{
			if( side == FrontSide )
				++nFrontSide;
			else if( side == BackSide )
				++nBackSide;
		}
	}

	// Figure out how bad the balancing was
	result.m_MaxSide = LTMAX(nFrontSide, nBackSide);
	result.m_SideDiff = abs(nFrontSide - nBackSide);

	// Figure out how good it is.
	result.m_Weight = GetSelectorWeight(&result, nLevel);

	return true;
}

											  
// Blank lines preserve the retail assertion line number.

































































































































static inline BOOL IsSplitBetter(SplitSelector *pTest, SplitSelector *pToBeat)
{
	return pTest->m_Weight < pToBeat->m_Weight;
}

CPrePoly* CBspGen::GetBestSplit(CPolyList &polies, uint32 nLevel)
{
	TSplitPolyList *pList = polies.GetFirstList();
	TSplitPolyList::iterator it = pList->begin();
	SplitSelector bestSplit;

	if (it != pList->end())
	{
		CalcSplitSelector(polies, *it, bestSplit, nLevel);
		++it;
	}

	for (DWORD curIteration = 0; it != pList->end(); ++it)
	{
		CPrePoly *pPoly = *it;
		SplitSelector testSplit;
		testSplit.m_Index = ++curIteration;
		if (CalcSplitSelector(polies, pPoly, testSplit, nLevel) &&
			IsSplitBetter(&testSplit, &bestSplit))
		{
			bestSplit = testSplit;
		}
	}

	ASSERT(bestSplit.m_pPoly);
	return bestSplit.m_pPoly;
}

// Blank lines preserve the retail assertion line number.












































static inline void ParentizeNode(CNode *pParent, NODEREF child, int childSide)
{
	pParent->m_Sides[childSide] = child;
}

void CBspGen::SplitPoly(LTPlane *pPlane, CPrePoly *pToSplit,
	CGLinkedList<CPrePoly*> &splitPolies, CPolyList *sideArrays[2])
{
	CPrePoly *sides[2];
	SplitStruct splitStruct;

	sides[0] = sides[1] = NULL;

	switch (GetPolySide(pPlane, pToSplit, &splitStruct))
	{
		case BackSide:
			sideArrays[BackSide]->AddTail(pToSplit);
			return;

		case FrontSide:
			sideArrays[FrontSide]->AddTail(pToSplit);
			return;
	}

	::SplitPoly(pPlane, pToSplit, sides, &splitStruct, m_pWorld->m_pMainWorld->m_vWorldOffset);

	uint32 i;
	for (i = 0; i < 2; i++)
	{

		ASSERT(sides[i]->NumVerts() >= 3);
		splitPolies.AddTail(sides[i]);





		sideArrays[i]->AddTail(sides[i]);
	}


	sides[BackSide]->FlushCenter();
	sides[FrontSide]->FlushCenter();
}

void CBspGen::SplitPolyArray(CPolyList &polies, CPrePoly *pSplitOn,
	CGLinkedList<CPrePoly*> &splitPolies, CPolyList *sideArrays[2])
{
	++m_nSplitPolyArrayCalls;
	if (m_nSplitPolyArrayCalls % 1000 == 0)
	{
		SetProgressBar((PReal)m_nSplitPolyArrayCalls /
			(PReal)(splitPolies.GetSize() + m_pWorld->m_Polies.GetSize()));
	}

	for (DWORD i = 0; i < NUM_POLYTYPES; ++i)
	{
		TSplitPolyList &polyList = polies.m_PolyLists[i];
		for (TSplitPolyList::iterator it = polyList.begin(); it != polyList.end(); ++it)
		{
			CPrePoly *pPoly = *it;
			if (pPoly != pSplitOn)
			{
				LTPlane plane(pSplitOn->Normal(), pSplitOn->Dist());
				SplitPoly(&plane, pPoly, splitPolies, sideArrays);
			}
		}
	}
}

void CBspGen::RecurseOnList(CPolyList &polies, NODEREF *pRootNode, uint32 nLevel,
	CGLinkedList<CPrePoly*> &splitPolies)
{
	CPolyList *frontList, *backList;
	CPolyList *sideArrays[2];
	CPrePoly *pSplitPoly;
	CNode *pSplitNode;



	frontList = new CPolyList;
	backList = new CPolyList;
	sideArrays[FrontSide] = frontList;
	sideArrays[BackSide] = backList;


	// Find the best polygon to split everything on.
	pSplitPoly = GetBestSplit(polies, nLevel);
	pSplitNode = *pRootNode = AddNode(m_pWorld->m_Nodes, pSplitPoly);

	// Split all the polygons.
	SplitPolyArray(polies, pSplitPoly, splitPolies, sideArrays);

	// Go into the back side.
	uint32 nBack = backList->GetSize();
	NODEREF *pBack = &pSplitNode->m_Sides[BackSide];
	if(nBack == 0)
		*pBack = NODE_OUT;
	else
		RecurseOnList(*backList, pBack, nLevel + 1, splitPolies);

	delete backList;

	// Go into the front side.
	if(frontList->GetSize() == 0)
		pSplitNode->m_Sides[FrontSide] = NODE_IN;
	else
		RecurseOnList(*frontList, &pSplitNode->m_Sides[FrontSide], nLevel + 1, splitPolies);

	delete frontList;
	ParentizeNode(pSplitNode, pSplitNode->m_Sides[FrontSide], FrontSide);
	ParentizeNode(pSplitNode, pSplitNode->m_Sides[BackSide], BackSide);
}













bool CBspGen::GenerateBspTree(CPreWorld *pWorld)
{
	m_pWorld = pWorld;
	CPolyList polyList;

	GPOS pos = pWorld->m_Polies.GetHeadPosition();
	if (pos)
	{
		do
		{
			CPrePoly *pPoly = pWorld->m_Polies.GetNext(pos);
			polyList.AddTail(pPoly);
		}
		while (pos);
	}

	if (!polyList.GetSize())
		return true;

	m_pWorld->RemoveAllNodes();
	m_nSplitPolyArrayCalls = 0;

	CGLinkedList<CPrePoly*> splitPolies;
	RecurseOnList(polyList, &m_pWorld->m_RootNode, 1, splitPolies);
	UpdatePolyReplacements(m_pWorld->m_RootNode);

	GPOS head = splitPolies.GetHeadPosition();
	pos = head;
	if (pos)
	{
		do
		{
			CPrePoly *pPoly = splitPolies.GetAt(pos);
			GPOS next = pos->m_pGNext;
			pos = next == head ? NULL : next;

			DeletePoly(pPoly);
			head = splitPolies.GetHeadPosition();
		}
		while (pos);
	}

	splitPolies.RemoveAll();

	m_pWorld->InitPolyVertexIndices();

	if (!g_pGlobs->m_bMakingWorldModel)
	{
		ReportMessage("BSP tree %0.2f%% balanced.", CalcBalance(m_pWorld->m_RootNode) * 100.0f);
	}

	return true;
}











