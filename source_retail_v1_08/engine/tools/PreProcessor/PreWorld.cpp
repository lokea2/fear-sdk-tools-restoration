//------------------------------------------------------------------
//
//	FILE	  : PreWorld.cpp
//
//	PURPOSE	  : Implements the CPreWorld class.
//
//	CREATED	  : 2nd May 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

#include "bdefs.h"

// ------------------------------------------------------------------------- //
// STL include notes:  The STL headers (without modification) cannot
// coexist with MFC.  So this file cannot use MFC.  Specifically,
// BDEFS_MFC, STDLITH_MFC, and _AFXDLL can't be defined.  In addition,
// it must include windows.h because CWorldNodes have HTREEITEMs 
// in DEdit.
//
// To include windows.h, we must define BDEFS_WINDOWS_H since stdlith.h
// has to be included after windows.h (cuz windows.h doesn't like 
// it if someone has already defined DWORD, WORD, etc..).
//
// Also, for some reason this file can NOT use the intel compiler.  It
// doesn't like STL either!
//
// It actually used to be worse when all the libs Lithtech used had
// directives to include their libs because I couldn't have a specific file
// not use the stdlith version of MFC because it would then include an
// EXTRA lib!
// ------------------------------------------------------------------------- // 

#include "list"
#include "queue"
#include "ltstrutils.h"
#include "FindWorldModel.h"
using namespace std;

//------------------------------------------------------------------

//this is neede by DEdit
 
//work around an issue where windows is masking the DrawStatusText function for
//localization purposes
#undef DrawStatusText
#include "streamingregion.h"
#include "PreBasePoly.h"
#include "preworld.h"
#include "prepoly.h"
#include "pregeometry.h"
#include "lightmap_planes.h"
#include "processing.h"
#include "ltrect.h"
#include "ltaabbutils.h"
typedef LTRect2n LTRect;
#include "dtxmgr.h"
#include "lightmapdefs.h"
#include "filemarker.h"
#include "ltamgr.h"
#include "ltasaveutils.h"
#include "prelightmap.h"
#include "bspgen.h"
#include "SectorVisGeometry.h"
#include "PackMaterial.h"
#include "iltinstream.h"
#include "MaterialInfoMgr.h"
#define SURFACE_TEXTURE_VARIANCE	0.1f
// Used in CPreWorld::GenerateVertexNormals.
#define MAX_POLYADJACENCY_POLIES	16
class PolyAdjacency
{
public:

				PolyAdjacency()
				{
					m_nPolies = 0;
				}

	CPrePoly	*m_Polies[MAX_POLYADJACENCY_POLIES];
	uint32		m_nPolies;
};




















































































































void CPreMainWorld::RemoveAllUnusedGeometry()
{

	for(uint32 nCurrWorld = 0; nCurrWorld < m_WorldModels.GetSize(); nCurrWorld++)
	{
		CPreWorld* pModel = m_WorldModels[nCurrWorld];

		//sanity check
		ASSERT(pModel);

		//first off, remove all the unused geometry
		pModel->RemoveUnusedSurfaces();
		pModel->RemoveUnusedPoints();
		pModel->UpdateBoundingBox();
	}

	RemoveUnusedPlanes();
	CollectBlockerPolys();
	CollectParticleBlockerPolys();
}















































CPreWorld* CPreMainWorld::GetMainWorldBSP()
{
	for(uint32 i = 0; i < m_WorldModels.GetSize(); ++i)
	{
		CPreWorld *pWorld = m_WorldModels[i];
		if(pWorld->m_WorldInfoFlags & 1)
			return pWorld;
	}

	ASSERT(0);
	return NULL;
}

static bool ComparePlaneUse(const CPrePlane* pFirst, const CPrePlane* pSecond)
{
	return pFirst->m_nUses > pSecond->m_nUses;
}

void CPreMainWorld::RemoveUnusedPlanes()
{
	std::vector<CPrePlane*>::iterator it;
	for(it = m_PhysicalNormals.begin(); it != m_PhysicalNormals.end(); ++it)
		(*it)->m_nUses = 0;

	for(uint32 i = 0; i < m_WorldModels.GetSize(); ++i)
	{
		CPreWorld* pWorld = m_WorldModels[i];
		for(GPOS pos = pWorld->m_Surfaces; pos; )
			++pWorld->m_Surfaces.GetNext(pos)->m_pPlane->m_nUses;
	}

	std::sort(m_PhysicalNormals.begin(), m_PhysicalNormals.end(), ComparePlaneUse);
	for(it = m_PhysicalNormals.begin(); it != m_PhysicalNormals.end(); ++it)
	{
		if(!(*it)->m_nUses)
		{
			std::vector<CPrePlane*>::iterator firstUnused = it;
			do
			{
				delete *it;
				++it;
			} while(it != m_PhysicalNormals.end());
			m_PhysicalNormals.erase(firstUnused, m_PhysicalNormals.end());
			return;
		}
	}
}

void CPreMainWorld::SetPlaneIndices()
{
	for(uint32 i = 0; i < m_PhysicalNormals.size(); ++i)
		m_PhysicalNormals[i]->m_Index = i;
}

static bool CompareWorldModelNames(CWMToPreWorld* const& first, CWMToPreWorld* const& second);

void CPreMainWorld::SortWorldModelNames()
{
	std::sort(m_WorldModelNames.GetArray(),
		m_WorldModelNames.GetArray() + m_WorldModelNames.GetSize(), CompareWorldModelNames);
}

static bool CompareWorldModelNames(CWMToPreWorld* const& first, CWMToPreWorld* const& second)
{
	if(LTStrICmp(first->m_sName.c_str(), second->m_sName.c_str()) < 0)
		return true;
	return false;
}

bool IsPhysicsPoly(const CPrePoly* pPoly)
{
	return ((pPoly->GetSurfaceFlags() >> 3) & 1) != 0;
}

void BuildSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces, CPrePolyList &polies)
{
	GPOS pos;
	CPrePoly *pPoly;

	TermSurfacePolyLists(surfaces);

	for(pos=polies; pos; )
	{
		pPoly = polies.GetNext(pos);
		pPoly->GetSurface()->m_PolyList.AddTail(pPoly, &pPoly->m_PolyListNode);
	}
}

void TermSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces)
{
	GPOS pos;

	for(pos=surfaces; pos; )
		surfaces.GetNext(pos)->m_PolyList.RemoveAll();
}
int NodeToIndex(NODEREF node)
{
	if(node == NODE_IN)
		return -1;
	else if(node == NODE_OUT)
		return -2;
	else
		return node->m_Index;
}

void SetNodeIndices(CNodeList &theList)
{
	uint32 curIndex;
	CNode *pNode;
	GPOS pos;

	curIndex = 0;
	for(pos=theList; pos; )
	{
		pNode = theList.GetNext(pos);
		pNode->m_Index = curIndex;
		curIndex++;
	}
}
static uint32 RecurseAndGetTreeDepth(CPreWorld *pWorld, NODEREF node)
{
	if(!IsValidNode(node))
		return 0;

	uint32 backDepth = RecurseAndGetTreeDepth(pWorld, pWorld->GetNode(node)->m_Sides[0]);
	uint32 frontDepth = RecurseAndGetTreeDepth(pWorld, pWorld->GetNode(node)->m_Sides[1]);
	return (backDepth >= frontDepth ? backDepth : frontDepth) + 1;
}


class PointElement
{
	public:

				PointElement() {}
				PointElement(PVector *pVec, uint32 *pIndex)
				{
					m_pPoint = pVec;
					m_pIndex = pIndex;
					m_Mag = m_pPoint->Mag();
				}
		
		bool operator<(const PointElement &other) const
		{
			return m_Mag > other.m_Mag;
		}

		PReal m_Mag;
		PVector	*m_pPoint;
		uint32	*m_pIndex;

};


class PointStackEl
{
	public:

		void	AddToWorld(CPreWorld *pWorld);

		PReal m_Mag;

		PVector *m_pPoint;

		// All the WORD pointers that depend on this coordinate.
		list<uint32*> m_Attachments;

};

void PointStackEl::AddToWorld(CPreWorld *pWorld)
{
	list<uint32*>::iterator iAttachment;
	PVertex vert;

	vert.PVector::operator=(*m_pPoint);
	pWorld->m_Points.Append(vert);

	for(iAttachment=m_Attachments.begin(); 
		iAttachment != m_Attachments.end(); iAttachment++)
	{
		*(*iAttachment) = (uint32)pWorld->m_Points.LastI();
	}
}


				  
// ----------------------------------------------------------------------- //
// PreLightFrame.
// ----------------------------------------------------------------------- //

CPreLightFrame::~CPreLightFrame()
{
	DeleteAndClearArray(m_PolyMaps);
}



// ----------------------------------------------------------------------- //
// PreLightAnim.
// ----------------------------------------------------------------------- //

CPreLightAnim::CPreLightAnim()
{
	m_Name[0] = 0;
}


CPreLightAnim::~CPreLightAnim()
{
	DeleteAndClearArray(m_Frames);
}


uint32 CPreLightAnim::CalcFrameDataSize()
{
	uint32 iFrame, iMap, size;
	CPreLightFrame *pFrame;


	size = 0;
	for(iFrame=0; iFrame < m_Frames; iFrame++)
	{
		pFrame = m_Frames[iFrame];

		for(iMap=0; iMap < pFrame->m_PolyMaps; iMap++)
		{
			size += pFrame->m_PolyMaps[iMap]->m_Data.GetSize();
		}
	}

	return size;
}	

// ----------------------------------------------------------------------- //
// CPreLightGroup
// ----------------------------------------------------------------------- //

CPreLightGroup_PolyData::CPreLightGroup_PolyData() : 
	m_pLightmap(0) 
{
}

CPreLightGroup_PolyData::~CPreLightGroup_PolyData() 
{ 
	delete m_pLightmap; 
}

CPreLightGroup_PolyData::CPreLightGroup_PolyData(const CPreLightGroup_PolyData &cOther) : 
	m_hPoly(cOther.m_hPoly), 
	m_aVertexIntensities(cOther.m_aVertexIntensities) 
{
	if (cOther.m_pLightmap)
	{
		m_pLightmap = new CPreLightMap;
		*m_pLightmap = *cOther.m_pLightmap;
	}
	else
		m_pLightmap = 0;
}

CPreLightGroup_PolyData &CPreLightGroup_PolyData::operator=(const CPreLightGroup_PolyData &cOther) 
{
	if (&cOther == this)
		return *this;

	m_hPoly = cOther.m_hPoly;
	m_aVertexIntensities = cOther.m_aVertexIntensities;
	delete m_pLightmap;
	if (cOther.m_pLightmap)
	{
		m_pLightmap = new CPreLightMap;
		*m_pLightmap = *cOther.m_pLightmap;
	}
	else
		m_pLightmap = 0;

	return *this;
}

// ----------------------------------------------------------------------- //
// CPreMainWorld.
// ----------------------------------------------------------------------- //










































CPreMainWorld::CPreMainWorld()
{
	m_pSectorTree = NULL;
	m_pStreamingTree = NULL;
	m_vWorldOffset.Init();
}


CPreMainWorld::~CPreMainWorld()
{
	Term();
}


void CPreMainWorld::TermGeometry()
{
	DeleteAndClearArray(m_WorldModelNames);
	DeleteAndClearArray(m_WorldModels);

	DeleteAndClearArray(m_BlockerPolys);

	DeleteAndClearArray(m_ParticleBlockerPolys);

	for(std::vector<CPrePlane*>::iterator it = m_PhysicalNormals.begin();
		it != m_PhysicalNormals.end(); ++it)
		delete *it;
	m_PhysicalNormals.clear();
	m_WorldTree.Term();
}
void CPreMainWorld::Term()
{
	DeleteAndClearArray(m_Objects);
	for(std::vector<CPreBlindData*>::iterator it = m_BlindObjectData.begin();
		it != m_BlindObjectData.end(); ++it)
		delete *it;
	m_BlindObjectData.clear();

	TermGeometry();
	delete m_pSectorTree;
	m_pSectorTree = NULL;
	delete m_pStreamingTree;
	m_pStreamingTree = NULL;
}



 

//goes through all world models, and removes all unused geometry
//associated with the world model. This will also update the bounding
//boxes of the world models if bUpdateBoundingBoxes is true;


//updates the bounding box for the main world model. This assumes that all the 
//preworlds have up to date bounding boxes.
void CPreMainWorld::UpdateBoundingBox()
{
	//the count of how many main world model types we have encountered
	uint32 nNumMainWorldModels = 0;

	//initialize the extents to some outragous value
	m_PosMin.Init(100000.0f, 100000.0f, 100000.0f);
	m_PosMax.Init(-100000.0f, -100000.0f, -100000.0f);

	//run through the worlds and get the extents
	for(uint32 nCurrWorld = 0; nCurrWorld < m_WorldModels.GetSize(); nCurrWorld++)
	{
		CPreWorld* pModel = m_WorldModels[nCurrWorld];

		// Only include the main worlds in our bounding box.
		if(pModel->m_WorldInfoFlags & 1)
		{
			m_PosMin.Min(pModel->m_PosMin);
			m_PosMax.Max(pModel->m_PosMax);
			nNumMainWorldModels++;
		}
	}
	
	// Some worlds don't have main world brushes so dims have to be 0.
	if(nNumMainWorldModels == 0)
	{
		m_PosMin.Init();
		m_PosMax.Init();
	}
}







CPreWorld* CPreMainWorld::FindWorldModel(const char *pName)
{
	uint32 i;
	CPreWorld *pModel;

	for(i=0; i < m_WorldModels; i++)
	{
		pModel = m_WorldModels[i];

		if(stricmp(pModel->m_WorldName, pName) == 0)
			return pModel;
	}

	return NULL;
}

void CPreMainWorld::MinimizeSurfaceTCoords()
{
	uint32 i;

	for(i=0; i < m_WorldModels.GetSize(); i++)
	{
		m_WorldModels[i]->MinimizeSurfaceTCoords();
	}
}











CPreWorld* CPreMainWorld::GetPhysicsBSP()
{
	return GetMainWorldBSP();
}

const CPreWorld* CPreMainWorld::GetPhysicsBSP() const
{
	return const_cast<CPreMainWorld*>(this)->GetMainWorldBSP();
}

uint32 CPreMainWorld::GetWorldIndex(const CPreWorld *pWorld) const
{
	for (uint32 nWorldLoop = 0; nWorldLoop < m_WorldModels.GetSize(); ++nWorldLoop)
	{
		if (pWorld == m_WorldModels[nWorldLoop])
			return nWorldLoop;
	}

	ASSERT(!"WorldModel not found in list");
	return m_WorldModels.GetSize();
}

uint32 CPreMainWorld::CollectBlockerPolys()
{
	// Move all the blocker polys into the blocker poly list
	for (uint32 nCurWorld = 0; nCurWorld < m_WorldModels.GetSize(); ++nCurWorld)
	{
		CPreWorld *pWorld = m_WorldModels[nCurWorld];
		GPOS pos = pWorld->m_Polies;

		uint32 nNumBlockersFound = 0;
		while (pos)
		{
			GPOS removePos = pos;
			CPrePoly *pPoly = pWorld->m_Polies.GetNext(pos);
			if ((pPoly->GetSurfaceFlags() & 0x100) == 0)
				continue;

			//we now need to convert this polygon to the a blocker polygon
			CPreBlockerPoly* pBlocker = CreatePoly(CPreBlockerPoly, pPoly->NumVerts(), true);

			//check the allocation
			if(pBlocker)
			{
				for(uint32 nCurrVert = 0; nCurrVert < pPoly->NumVerts(); nCurrVert++)
				{
					pBlocker->Vert(nCurrVert) = pPoly->Vert(nCurrVert);
				}
				LTPlane plane;
				plane.m_Dist = pPoly->Dist();
				plane.m_Normal = pPoly->Normal();
				pBlocker->GetPlane() = plane;
				m_BlockerPolys.Append(pBlocker);
			}

			//clean up the old polygon
			pWorld->m_Polies.RemoveAt(removePos);
			DeletePoly(pPoly);

			nNumBlockersFound++;
		}

		//we should only find blockers in the main world though, if it is under anything but the physics
		//BSP, it is a content error
		if(!(pWorld->m_WorldInfoFlags & 1) && (nNumBlockersFound > 0))
		{
			ReportError("Found %d physics blockers under world model %s. Blockers under world models will cause issues with the world model bounding box. Please remove these blockers.", nNumBlockersFound, pWorld->m_WorldName);
		}
	}

	return m_BlockerPolys.GetSize();
}

// build up the list of particle blocker polygons
uint32 CPreMainWorld::CollectParticleBlockerPolys( void )
{
	// move all the particle blocker polys into the particle blocker poly list
	for( uint32 nCurWorld = 0; nCurWorld < m_WorldModels.GetSize(); ++nCurWorld )
	{
		CPreWorld* pWorld = m_WorldModels[nCurWorld];
		GPOS pos = pWorld->m_Polies;
		while( pos )
		{
			GPOS removePos = pos;
			CPrePoly* pPoly = pWorld->m_Polies.GetNext( pos );
			if( !(pPoly->GetSurfaceFlags() & 0x80) )
				continue;

			CPreBlockerPoly* pBlocker = CreatePoly( CPreBlockerPoly, pPoly->NumVerts(), true );

			if( pBlocker )
			{
				for( uint32 nCurVert = 0; nCurVert < pPoly->NumVerts(); nCurVert++ )
				{
					pBlocker->Vert( nCurVert ) = pPoly->Vert( nCurVert );
				}
				LTPlane plane;
				plane.m_Dist = pPoly->Dist();
				plane.m_Normal = pPoly->Normal();
				pBlocker->GetPlane() = plane;
				m_ParticleBlockerPolys.Append( pBlocker );
			}

			// clean up the old polygon
			pWorld->m_Polies.RemoveAt( removePos );
			DeletePoly( pPoly );
		}
	}

	return m_ParticleBlockerPolys.GetSize();
}


// ----------------------------------------------------------------------- //
//      ROUTINE:        Constructor
//      PURPOSE:        
// ----------------------------------------------------------------------- //

CPreWorld::CPreWorld()
{
	Construct(NULL);
}


CPreWorld::CPreWorld(CPreMainWorld *pMainWorld)
{
	Construct(pMainWorld);
}


void CPreWorld::Construct(CPreMainWorld *pMainWorld)
{
	m_WorldName[0] = 0;
	m_pMainWorld = pMainWorld;
	m_RootNode = NODE_OUT;
	m_WorldTranslation.Init();
	m_PosMin.Init();
	m_PosMax.Init();
	m_WorldInfoFlags = 0;
}



// ----------------------------------------------------------------------- //
//      ROUTINE:        Destructor
//      PURPOSE:        
// ----------------------------------------------------------------------- //

CPreWorld::~CPreWorld()
{
	TermGeometry();
}



// ----------------------------------------------------------------------- //
//      ROUTINE:        CPreWorld::Term
//      PURPOSE:        Clears out any data in the model.
// ----------------------------------------------------------------------- //

void CPreWorld::Term()
{
	TermGeometry();

}


void CPreWorld::TermGeometry()
{
	m_WorldName[0] = 0;
	m_RootNode = NODE_OUT;
	GDeleteAndRemoveElements(m_Nodes);

	for(GPOS pos = m_Polies; pos; )
		DeletePoly(m_Polies.GetNext(pos));
	m_Polies.RemoveAll();

	GDeleteAndRemoveElements(m_Surfaces);
	m_Points.Term();
	m_WorldTranslation.Init();
}


PVertex& CPreWorld::PolyPt(CPrePoly *pPoly, uint32 i)
{
	return m_Points[pPoly->Index(i)];
}


void CPreWorld::InitPolyVertexIndices()
{
	priority_queue<PointElement> theQueue;
	GPOS pos;
	uint32 i, nPointsInQueue, nPointsProcessed;
	CPrePoly *pPoly;
	PointElement testElement;
	bool bAddToStack;
	PointStackEl *pNewStackEl, *pStackEl;

	list<PointStackEl*> theStack;
	list<PointStackEl*>::iterator iStack;
	PReal tolerance, diff, dist;



	tolerance = (PReal)0.0001;
	
	m_Points.Term();
	m_Points.SetCacheSize(1000);


	// Sort all the poly points into the queue.
	nPointsInQueue = 0;
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		for(i=0; i < pPoly->NumVerts(); i++)
		{
			uint32* pIndex = &pPoly->VertList()[i].m_Index;
			*pIndex = 0xFFFFFFFF;
			theQueue.push(PointElement(&pPoly->Pt(i), pIndex));
			++nPointsInQueue;
		}
	}

	// Go over the sorted list, adding necessary ones.
	nPointsProcessed = 0;
	while(!theQueue.empty())
	{
		testElement = theQueue.top();
		
		bAddToStack = true;
		for(iStack=theStack.begin(); iStack != theStack.end(); iStack++)
		{
			pStackEl = *iStack;

			diff = testElement.m_Mag - pStackEl->m_Mag;
			if(diff > tolerance)
			{
				// We've passed out of range of this stack element.. add it to the world.
				pStackEl->AddToWorld(this);
				iStack = theStack.erase(iStack);
				delete pStackEl;

				// Restart the loop.
				--iStack;
			}
			else
			{
				// Ok, they're close enough on X, see if their real distance is close enough.
				dist = (*testElement.m_pPoint - *pStackEl->m_pPoint).Mag();
				if(dist < tolerance)
				{
					// They are close enough, so add the testElement's index to the stackEl.
					pStackEl->m_Attachments.push_back(testElement.m_pIndex);
					bAddToStack = false;
					break;
				}
			}
		}

		if(bAddToStack)
		{
			pNewStackEl = new PointStackEl;
			pNewStackEl->m_Mag = testElement.m_Mag;
			pNewStackEl->m_pPoint = testElement.m_pPoint;
			pNewStackEl->m_Attachments.push_back(testElement.m_pIndex);
			theStack.push_back(pNewStackEl);
		}

		theQueue.pop();
		++nPointsProcessed;
	}


	// Add the dangling stack elements to the world.
	for(iStack=theStack.begin(); iStack != theStack.end(); iStack++)
	{
		(*iStack)->AddToWorld(this);
		delete (*iStack);
	}
}

void CPreWorld::RemoveUnusedGeometry()
{
	RemoveUnusedSurfaces();
	RemoveUnusedPlanes();
	RemoveUnusedPoints();
}


void CPreWorld::RemoveUnusedSurfaces()
{
	GPOS pos;
	CPreSurface *pSurface;

	BuildSurfacePolyLists(m_Surfaces, m_Polies);

	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);
		
		if(pSurface->m_PolyList.GetSize() == 0)
		{
			m_Surfaces.RemoveAt(pSurface);
			delete pSurface;
		}
	}

	TermSurfacePolyLists(m_Surfaces);
}


void CPreWorld::RemoveUnusedPlanes()
{
	m_pMainWorld->RemoveUnusedPlanes();
}


bool CPreWorld::RemoveUnusedPoints()
{
	GPOS pos;
	PVertexArray newPoints;
	newPoints.SetCacheSize(1024);
	CMoArray<uint32> indexRename;
	uint32 i, k, iVert;
	CPrePoly *pPoly;


	if(!indexRename.SetSize(m_Points.GetSize()))
		return false;

	for(i=0; i < indexRename; i++)
	{
		indexRename[i] = i;
	}

	// Mark which points are used.
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		for( k=0; k < pPoly->NumVerts(); k++ )
		{
			iVert = pPoly->Vert(k).m_Index;
			if(indexRename[iVert] == iVert)
			{
				// Ok, make a new output vert.
				newPoints.Append(m_Points[iVert]);
				indexRename[iVert] = newPoints.LastI();
			}
		}
	}

	// Replace the array and remap indices.
	m_Points.CopyArray(newPoints);
	
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		for( k=0; k < pPoly->NumVerts(); k++ )
		{
			pPoly->Vert(k).m_Index = indexRename[pPoly->Vert(k).m_Index];
		}
	}

	return true;
}

// ----------------------------------------------------------------------- //
// Tags the surfaces that are actually being used.
// Returns the number of surfaces being used.
// ----------------------------------------------------------------------- //

#if 0 // Jupiter-only: CPreSurface is 0xB4 bytes in FEAR retail (no m_bUsed/m_UseIndex)
uint32 CPreWorld::TagUsedSurfaces()
{
	GPOS		pos;
	uint32		nUsed;
	CPreSurface	*pSurface;

	for(pos=m_Surfaces.GetHeadPosition(); pos; )
		m_Surfaces.GetNext(pos)->m_bUsed = FALSE;

	for(pos=m_Polies; pos; )
		m_Polies.GetNext(pos)->GetSurface()->m_bUsed = TRUE;

	nUsed = 0;
	for(pos=m_Surfaces.GetHeadPosition(); pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);

		pSurface->m_UseIndex = nUsed;		
		nUsed += pSurface->m_bUsed;
	}

	return nUsed;
}
#endif



// ----------------------------------------------------------------------- //
//      ROUTINE:        CPreWorld::SetupIndexMap
//      PURPOSE:        Helps optimize the saving of BSP files by marking
//                      which points are used.
// ----------------------------------------------------------------------- //

void CPreWorld::SetupIndexMap( CMoByteArray &pointsUsed, CMoDWordArray &indexMap, uint32 &nPointsUsed )
{
	uint32 i, k, subtract;
	CPrePoly *pPoly;
	GPOS pos;

	
	// Init the structures.
	pointsUsed.SetSize( m_Points.GetSize() );
	indexMap.SetSize( m_Points.GetSize() );
	
	memset( pointsUsed.GetArray(), 0, m_Points.GetSize() );

	for( i=0; i < indexMap; i++ )
		indexMap[i] = i;


	// Mark which points are used.
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);
		if(!IsPhysicsPoly(pPoly))
			continue;

		for( k=0; k < pPoly->NumVerts(); k++ )
			pointsUsed[pPoly->Vert(k).m_Index] = TRUE;
	}

	
	// Decrement index map stuff.
	subtract = 0;
	nPointsUsed = 0;

	for( i=0; i < pointsUsed; i++ )
	{
		if( pointsUsed[i] )
			++nPointsUsed;
		else
			subtract++;

		indexMap[i] -= subtract;
	}
}

// ----------------------------------------------------------------------- //
//      ROUTINE:        CPreWorld::FindOrAddPlane
//      PURPOSE:        Looks for the plane and if it doesn't exist, adds it.
// ----------------------------------------------------------------------- //

CPrePlane* CPreWorld::FindOrAddPlane(PVector normal, PReal dist)
{
	const std::vector<CPrePlane*>& normals = m_pMainWorld->m_PhysicalNormals;
	for(uint32 i = 0; i < normals.size(); ++i)
	{
		if(normals[i]->m_Normal == normal)
			return normals[i];
	}
	return AddPlane(normal, dist);
}


CPrePlane* CPreWorld::AddPlane(PVector &normal, PReal)
{
	CPrePlane* pPlane = new CPrePlane;
	if(pPlane)
	{
		pPlane->m_Normal = normal;
		m_pMainWorld->m_PhysicalNormals.push_back(pPlane);
	}
	return pPlane;
}



uint32 CPreWorld::SetPolyIndices()
{
	uint32 i = 0;
	for(GPOS pos = m_Polies; pos; )
	{
		CPrePoly* pPoly = m_Polies.GetNext(pos);
		if(IsPhysicsPoly(pPoly))
			pPoly->m_nSaveIndex = i++;
	}
	return i;
}


void CPreWorld::SetPlaneIndices()
{
	m_pMainWorld->SetPlaneIndices();
}

#if 0 // Jupiter-only: CPreSurface is 0xB4 bytes in FEAR retail (no m_TextureProperties)
void CPreWorld::GetTextureNames( CMoArray<const char*> &texNames )
{
	uint32			i;
	bool			bFound;
	GPOS			pos;
	CPreSurface		*pSurf;


	// Make the list of texture names.
	texNames.SetSize(0);
	for( pos=m_Surfaces.GetHeadPosition(); pos; )
	{
		pSurf = m_Surfaces.GetNext( pos );

		for(uint32 nCurrTex = 0; nCurrTex < CPreSurface::NUM_TEXTURES; nCurrTex++)
		{
			bFound = false;
			for( i=0; i < texNames; i++ )
			{
				if( texNames[i] == pSurf->m_TextureProperties[nCurrTex].m_pTextureName )
				{
					bFound = true;
					break;
				}
			}

			if( !bFound )
				texNames.Append( pSurf->m_TextureProperties[nCurrTex].m_pTextureName );
		}
	}
}


WORD CPreWorld::FindTextureName( const char *pName, CMoArray<const char*> &texNames )
{
	if( !pName )
		return (WORD)-1;

	for( uint32 i=0; i < texNames; i++ )
		if( texNames[i] == pName )
			return (WORD)i;

	return (WORD)-1;
}


void SetupSurface(CPreSurface *pSurface)
{
	// Make sure TextureP and TextureQ are valid.
	// NOTE: this probably isn't necessary since geometry is never affected
	// by the texture plane.
	for(uint32 nCurrTex = 0; nCurrTex < CPreSurface::NUM_TEXTURES; nCurrTex++)
	{
		CPreTexture& Tex = pSurface->m_Texture[nCurrTex];

		if(Tex.m_TextureP.Mag() < 0.0001f || Tex.m_TextureP.Mag() > 100000.0f || 
			Tex.m_TextureQ.Mag() < 0.0001f || Tex.m_TextureQ.Mag() > 100000.0f)
		{
			GetPerpendicularVector(&pSurface->m_pPlane->m_Normal, NULL, &Tex.m_TextureP);
			Tex.m_TextureP.Normalize();
			Tex.m_TextureQ = Tex.m_TextureP.Cross(pSurface->m_pPlane->m_Normal);
		}
		
		// Setup the inverses..
		pSurface->m_TextureProperties[nCurrTex].m_InverseTextureP = Tex.m_TextureP / Tex.m_TextureP.MagSqr();
		pSurface->m_TextureProperties[nCurrTex].m_InverseTextureQ = Tex.m_TextureQ / Tex.m_TextureQ.MagSqr();
	}
}
#endif


// Adjusts pSurface->O so the texture coordinates on the specified poly have the
// smallest possible value.
static void MinimizeTCoordValues(CPreSurface *pSurface, const CPrePoly *pPoly)
{
	uint32 iUV, iPt;
	int nBlockPositions, iBlock, iBestBlock;
	PReal fMin, fMax, fCoord, fSum, fBestSum;
	const PVector *pTexVec;
	PVector vInvTexVec, vSurfaceO;


	for(uint32 nCurrTex = 0; nCurrTex < CPreSurface::NUM_TEXTURES; nCurrTex++)
	{
		// Minimize U and V separately.
		for(iUV=0; iUV < 2; iUV++)
		{
			if(iUV == 0)
			{
				pTexVec		= &pSurface->m_Texture[nCurrTex].m_TextureP;
			}
			else
			{
				pTexVec		= &pSurface->m_Texture[nCurrTex].m_TextureQ;
			}

			vInvTexVec = *pTexVec / pTexVec->MagSqr();

			// Calculate the min and max of the texture coordinate values.
			fMin = (PReal)MAX_CREAL;
			fMax = -(PReal)MAX_CREAL;
			for(iPt=0; iPt < pPoly->NumVerts(); iPt++)
			{
				const PVector& origin = pSurface->m_Texture[nCurrTex].m_TextureO;
				const PVector delta = pPoly->Pt(iPt) - origin;
				fCoord = ((double)(delta.x * pTexVec->x) + delta.y * pTexVec->y) + delta.z * pTexVec->z;
				fMin = DMIN(fMin, fCoord);
				fMax = DMAX(fMax, fCoord);
			}

			// Determine how many block positions we should test (using MAX_DTX_SIZE).
			nBlockPositions = (int)(uint32)((PReal)DMAX(fabs(fMax), fabs(fMin)) / MAX_DTX_SIZE + 0.5f);
			
			// Make sure it's not insane..
			nBlockPositions = DCLAMP(nBlockPositions, 0, 500);

			// Test all the blocks to see which is best.
			iBestBlock = 0;
			fBestSum = (PReal)MAX_CREAL;
			for(iBlock=-nBlockPositions; iBlock <= nBlockPositions; iBlock++)
			{
				vSurfaceO = pSurface->m_Texture[nCurrTex].m_TextureO + vInvTexVec * (PReal)(uint32)(iBlock * MAX_DTX_SIZE);

				// See how far away the numbers are.
				fSum = 0.0f;
				for(iPt=0; iPt < pPoly->NumVerts(); iPt++)
				{
					const PVector delta = pPoly->Pt(iPt) - vSurfaceO;
					fSum += (PReal)fabs((delta.x * pTexVec->x + delta.y * pTexVec->y) + delta.z * pTexVec->z);
				}

				if(iBlock == -nBlockPositions || fSum < fBestSum)
				{
					iBestBlock = iBlock;
					fBestSum = fSum;
				}
			}

			// Adjust by the specified amount.
			if(iBestBlock != 0)
			{
				pSurface->m_Texture[nCurrTex].m_TextureO += vInvTexVec * (PReal)(uint32)(iBestBlock * MAX_DTX_SIZE);
			}
		}
	}
}


// This function takes the surfaces, which should have their TextureP and TextureQ set,
// and sets up the P and Q (lightmap) coordinate system.  It also sets up the inverse
// texture vectors for everything.
#if 0 // Jupiter-only: no SetupSurface/SetupLMVectors in FEAR retail
void CPreWorld::SetupSurfaceTextureVectors()
{
	GPOS pos;
	CPreSurface *pSurface;


	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);
		
		SetupSurface(pSurface);
	}

	SetupSurfaceLMVectors();
}


void CPreWorld::SetupSurfaceLMVectors()
{
	GPOS pos;
	CPreSurface *pSurface;


	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);
		
		pSurface->SetupLMVectors();
	}
}
#endif


void CPreWorld::MinimizeSurfaceTCoords()
{
	GPOS pos;
	CPreSurface *pSurface;


	BuildSurfacePolyLists(m_Surfaces, m_Polies);

	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);
		
		// Certain hardware accelerators don't like large numbers so we seek to
		// minimize the texture coordinate values here.
		if(pSurface->m_PolyList.GetSize() > 0)
		{
			MinimizeTCoordValues(pSurface, pSurface->m_PolyList.GetHead());
		}
	}

	TermSurfacePolyLists(m_Surfaces);
}


uint32 CPreWorld::NumPhysicsPolies()
{
	uint32 count = 0;
	for(GPOS pos = m_Polies; pos; )
	{
		if(IsPhysicsPoly(m_Polies.GetNext(pos)))
			++count;
	}
	return count;
}

void CPreWorld::GetBoundingBox(PVector* pMin, PVector* pMax)
{
	pMin->Init((PReal)MAX_CREAL, (PReal)MAX_CREAL, (PReal)MAX_CREAL);
	pMax->Init((PReal)-MAX_CREAL, (PReal)-MAX_CREAL, (PReal)-MAX_CREAL);

	for(GPOS pos = m_Polies; pos; )
	{
		CPrePoly* pPoly = m_Polies.GetNext(pos);
		for(uint32 i = 0; i < pPoly->NumVerts(); ++i)
		{
			const PVector vec = pPoly->Pt(i);
			if(vec.x < pMin->x) pMin->x = vec.x;
			if(vec.y < pMin->y) pMin->y = vec.y;
			if(vec.z < pMin->z) pMin->z = vec.z;
			if(vec.x > pMax->x) pMax->x = vec.x;
			if(vec.y > pMax->y) pMax->y = vec.y;
			if(vec.z > pMax->z) pMax->z = vec.z;
		}
	}
}


void CPreWorld::UpdateBoundingBox()
{
	GetBoundingBox(&m_PosMin, &m_PosMax);
}


int CPreWorld::GetTreeDepth()
{
	return RecurseAndGetTreeDepth(this, m_RootNode);
}


void CPreWorld::RemoveAllNodes()
{
	GDeleteAndRemoveElements(m_Nodes);
}

// ----------------------------------------------------------------------- //
//      ROUTINE:        CEditBrush::JoinPolies
//      PURPOSE:        Joins as many polies in the current plane as possible.
// ----------------------------------------------------------------------- //

static void AddToConnectivity(CPrePoly *pPoly, 
	CMoArray<PrePolyArray> &pointConnectivity)
{
	uint32 i;

	for(i=0; i < pPoly->NumVerts(); i++)
	{
		pointConnectivity[pPoly->Index(i)].Append(pPoly);
	}
}


CPrePoly* FindPolyWithEdge2(CMoArray<CPrePoly*> &polies, 
	CPrePoly *pReject,
	CPreSurface *pSurface,
	uint32 iPt1,
	uint32 iPt2,
	WORD &pt1Index, 
	WORD &pt2Index)
{
	uint32 i, iPoly, nextI;
	CPrePoly *pPoly;


	for(iPoly=0; iPoly < polies; iPoly++)
	{
		pPoly = polies[iPoly];

		if(pPoly->GetPostRemove() || pPoly == pReject || pPoly->m_pSurface != pSurface)
			continue;

		for(i=0; i < pPoly->NumVerts(); i++)
		{
			nextI = (i+1) % pPoly->NumVerts();

			if( (pPoly->Index(i)==iPt2) && (pPoly->Index(nextI)==iPt1) )
			{
				pt1Index = (WORD)nextI;
				pt2Index = (WORD)i;
				return pPoly;
			}
			else if( (pPoly->Index(nextI)==iPt2) && (pPoly->Index(i)==iPt1) )
			{
				pt1Index = (WORD)i;
				pt2Index = (WORD)nextI;
				return pPoly;
			}
		}
	}

	return NULL;
}


void CPreWorld::JoinPolyList(CGLinkedList<CPrePoly*> &polies, PReal convexThreshold)
{
	uint32 edge, nRemoved;
	CPrePoly *pPoly, *pOther;
	CPrePoly *pJoined;
	CMoArray<PrePolyArray> pointConnectivity;
	bool bAnyJoined;
	WORD otherIndex1, otherIndex2;
	GPOS pos;

	
	nRemoved = 0;
	pointConnectivity.SetSize(m_Points.GetSize());


	// Mark them all as non-removed.
	// Add them to the point connectivity thing.
	for(pos=polies; pos; )
	{
		pPoly = polies.GetNext(pos);

		pPoly->SetPostRemove(FALSE);
		AddToConnectivity(pPoly, pointConnectivity);
	}
	

	do
	{
		bAnyJoined = false;

		for(pos=polies; pos; )
		{
			pPoly = polies.GetNext(pos);
			
			if(pPoly->GetPostRemove())
				continue;

			// For each edge, try to find the same edge on another polygon.
			for(edge=0; edge < pPoly->NumVerts(); edge++)
			{
				if(
					(pOther = FindPolyWithEdge2(pointConnectivity[pPoly->Index(edge)], pPoly, pPoly->m_pSurface, 
						pPoly->Index(edge), pPoly->NextIndex(edge), otherIndex1, otherIndex2)) ||
					
					(pOther = FindPolyWithEdge2(pointConnectivity[pPoly->NextIndex(edge)], pPoly, pPoly->m_pSurface, 
						pPoly->Index(edge), pPoly->NextIndex(edge), otherIndex1, otherIndex2))
				)
				{
					if((pPoly->NumVerts() + pOther->NumVerts() - 2) < MAX_WORLDPOLY_VERTS)
					{
						// Ok, join them.
						pJoined = JoinPolygons(pPoly, pOther, edge, otherIndex1, 
							(edge+1)%pPoly->NumVerts(), otherIndex2);

						if(pJoined)
						{
							if(pJoined->PostJoinFixup(convexThreshold))
							{
								ASSERT(!pPoly->GetPostRemove() && !pOther->GetPostRemove());
								
								pPoly->SetPostRemove(TRUE);
								pOther->SetPostRemove(TRUE);
								++nRemoved;
								polies.AddTail(pJoined);
								AddToConnectivity(pJoined, pointConnectivity);

								// Start the loops over.
								bAnyJoined = true;
								break;
							}
							else
							{
								DeletePoly(pJoined);
							}
						}
					}
				}
			}
		}
	} while(bAnyJoined);

	// Remove all the polies that got marked.
	for(pos=polies; pos; )
	{
		pPoly = polies.GetNext(pos);

		if(pPoly->GetPostRemove())
		{
			polies.RemoveAt(pPoly);
			DeletePoly(pPoly);
		}
	}
}




// ----------------------------------------------------------------------- //
//      ROUTINE:        CPreWorld::JoinPolygons
//      PURPOSE:        Joins the two polygons, leaving the originals intact.
// ----------------------------------------------------------------------- //

CPrePoly* CPreWorld::JoinPolygons(CPrePoly *pPoly1, CPrePoly *pPoly2, 
	WORD poly1v1, WORD poly2v1, WORD poly1v2, WORD poly2v2)
{
	CPrePoly *pNew;
	uint32 i, i1, i2, nNewPolyVerts, end;


	i1 = poly2v1;
	i2 = poly2v2;

	// Make sure they came in the right order.
//	ASSERT(i2 != ((i1+1)%pPoly2->NumVerts()));
	if(i2 == ((i1+1)%pPoly2->NumVerts()))
	{
		return NULL;
	}

	
	// Join the two.
	nNewPolyVerts = (pPoly1->NumVerts() + pPoly2->NumVerts()) - 2;
	pNew = CreatePoly(CPrePoly, nNewPolyVerts, false);
	
	pNew->m_pSurface = pPoly1->m_pSurface;
	pNew->m_pOriginalBrushPoly = pPoly1->m_pOriginalBrushPoly;
	
	// Add poly1's vertices, except for the joined two.all of poly1's vertices.
	i = (poly1v2+1) % pPoly1->NumVerts();
	do
	{
		pNew->AddVert(pPoly1->Pt(i));
		pNew->Alpha(pNew->NumVerts()-1) = pPoly1->Alpha(i);
		pNew->Index(pNew->NumVerts()-1) = pPoly1->Index(i);
		i = (i+1) % pPoly1->NumVerts();
	} while(i != poly1v1);
	

	// Add all of poly2's vertices.
	i = end = poly2v1;
	do
	{
		pNew->AddVert(pPoly2->Pt(i));
		pNew->Alpha(pNew->NumVerts()-1) = pPoly2->Alpha(i);
		pNew->Index(pNew->NumVerts()-1) = pPoly2->Index(i);
		i = (i+1) % pPoly2->NumVerts();
	} while(i != end);

	ASSERT(pNew->NumVerts() == nNewPolyVerts);
	return pNew;
}




// ----------------------------------------------------------------------- //
//
//      ROUTINE:        CPreWorld counting functions
//
// ----------------------------------------------------------------------- //



uint32 CPreWorld::NumPolyVerts()
{
	uint32 num=0;
	GPOS pos;

	for(pos=m_Polies; pos; )
		num += m_Polies.GetNext(pos)->NumVerts();

	return num;
}
uint32 CPreWorld::NumPhysicsPoints()
{
	uint32 count = 0;
	CMoByteArray pointsUsed;
	pointsUsed.SetSize(m_Points.GetSize());
	memset(pointsUsed.GetArray(), 0, m_Points.GetSize());
	for(GPOS pos = m_Polies; pos; )
	{
		CPrePoly* pPoly = m_Polies.GetNext(pos);
		if(!IsPhysicsPoly(pPoly))
			continue;
		for(uint32 i = 0; i < pPoly->NumVerts(); ++i)
		{
			if(!pointsUsed[pPoly->Vert(i).m_Index])
			{
				++count;
				pointsUsed[pPoly->Vert(i).m_Index] = 1;
			}
		}
	}
	return count;
}









































bool CPreMainWorld::AddBlindObjectData(const std::vector<uint8>& data, uint32 id, uint32& index)
{
	index = (uint32)-1;
	uint8* copy = new uint8[data.size()];
	if(!copy)
		return false;

	memcpy(copy, data.begin()._Myptr, data.size());
	CPreBlindData* entry = new CPreBlindData(copy, data.size(), id);
	if(!entry)
	{
		delete [] copy;
		return false;
	}

	index = m_BlindObjectData.size();
	m_BlindObjectData.push_back(entry);
	return true;
}

CPreSurface::CPreSurface()
{
	m_pOriginalPoly = NULL;
	m_pPlane = NULL;
	m_Dist = 0.0f;
	m_nSurfaceFlags = 0;
	m_nMaterialFlags = 0;
}

CPreWorldModelGroup::~CPreWorldModelGroup()
{
}

//////////////////////////////////////////////////////////////////////
// Packed material cache.

ILTInStream* OpenInFile(const char* pszFilename);

static void NormalizeMaterialName(char* pszName)
{
	for (char* pChar = pszName; *pChar; ++pChar)
	{
		if (*pChar == '/')
			*pChar = '\\';
		*pChar = static_cast<char>(toupper(*pChar));
	}
}

CMaterialFile* CPackMaterialMgr::GetMaterial(const char* pszMaterial)
{
	if (!pszMaterial)
		return NULL;

	char szKey[MAX_PATH + 1];
	LTStrCpy(szKey, pszMaterial, sizeof(szKey));
	NormalizeMaterialName(szKey);
	TMaterialMap::iterator it = m_Materials.find(szKey);
	if (it != m_Materials.end())
		return it->second;

	CMaterialFile* pMaterial = new CMaterialFile;
	if (!pMaterial)
		return NULL;

	if (!CMaterialInfoMgr::GetSingleton().GetBasePath())
		CMaterialInfoMgr::GetSingleton().SetBasePath(g_pGlobs->m_ProjectDir);

	char szFilename[MAX_PATH + 1];
	LTSNPrintF(szFilename, sizeof(szFilename), "%s\\%s", g_pGlobs->m_ProjectDir, pszMaterial);
	ILTInStream* pInFile = OpenInFile(szFilename);
	if (!pInFile)
	{
		delete pMaterial;
		return NULL;
	}

	if (!pMaterial->Load(*pInFile, CMaterialInfoMgr::GetSingleton()))
	{
		pInFile->Release();
		delete pMaterial;
		return NULL;
	}

	pInFile->Release();
	m_Materials[szKey] = pMaterial;
	return pMaterial;
}
CPackMaterialMgr::~CPackMaterialMgr()
{
	for (TMaterialMap::iterator it = m_Materials.begin(); it != m_Materials.end(); ++it)
	{
		delete it->second;
		it->second = NULL;
	}
}

CPackMaterialMgr& CPackMaterialMgr::GetSingleton()
{
	static CPackMaterialMgr s_MaterialMgr;
	return s_MaterialMgr;
}
