#include <stdlib.h>
#include "bdefs.h"
#include "PreWorld.h"
#include "PCRenderTree.h"
#include "PCRenderTreeNode.h"
#include "SectorVisGeometry.h"
#include "FindWorldModel.h"
#include "Processing.h"
#include "iltoutconverter.h"

CPCRenderTreeNode* CPCRenderTree::CreateInitialNode(const CPreWorld* pWorld,
                                                   const CPreSectorList* pSectors)
{
	CPCRenderTreeNode* pNode = new CPCRenderTreeNode(this);
	if (!pNode)
		return NULL;
	uint32 nPoly = 0;
	const LTVector vHalfDims = (pWorld->m_PosMax - pWorld->m_PosMin) * 0.5f;
	pNode->m_vCenter = vHalfDims + pWorld->m_PosMin;
	pNode->m_vHalfDims = vHalfDims;
	ActivateSubTask("Gathering Processed Data");
	for (GPOS pos = pWorld->m_Polies.GetHeadPosition(); pos; ++nPoly)
	{
		if (nPoly % 500 == 0)
			SetProgressBar(static_cast<float>(nPoly) /
			               static_cast<float>(pWorld->m_Polies.GetSize()));
		CPrePoly* pPoly = pWorld->m_Polies.GetNext(pos);
		pNode->AddPoly(pPoly, pSectors);
	}
	SetProgressBar(1.0f);
	pNode->CalcTangentSpace();
	return pNode;
}

bool CPCRenderTree::Write(ILTOutConverter& OutFile)
{
	OutFile << static_cast<uint32>(m_Nodes.size());
	for (TNodeList::iterator it = m_Nodes.begin(); it != m_Nodes.end(); ++it)
	{
		if (!(*it)->Write(OutFile))
			return false;
	}
	return true;
}

CPCRenderTree::CPCRenderTree()
	: m_vWorldOffset(0.0f, 0.0f, 0.0f)
{
}

void CPCRenderTree::ClearNodes()
{
	for (TNodeList::iterator it = m_Nodes.begin(); it != m_Nodes.end(); ++it)
	{
		CPCRenderTreeNode* pNode = *it;
		if (pNode)
			delete pNode;
		*it = NULL;
	}
	TNodeList().swap(m_Nodes);
}

CPCRenderTree::~CPCRenderTree()
{
	ClearNodes();
}

bool CPCRenderTree::CreateSectorNodes(const CPCRenderTreeNode* pInitialNode,
                                     const CPreSectorList* pSectors)
{
	m_Nodes.reserve(m_Nodes.size() + pSectors->GetNumSectors());
	for (uint32 i = 0; i < pSectors->GetNumSectors(); ++i)
	{
		CPCRenderTreeNode* pNode = new CPCRenderTreeNode(this);
		if (!pNode)
			return false;
		pNode->m_aSections = pInitialNode->m_aSections;
		pNode->m_pSector = pSectors->GetSector(i);
		const uint32 nNodeIndex = m_Nodes.size();
		pNode->m_nIndex = nNodeIndex;
		pSectors->GetSector(i)->m_nRenderNodeIndex = nNodeIndex;
		m_Nodes.push_back(pNode);
	}

	for (CPCRenderTreeNode::TTriList::const_iterator it = pInitialNode->m_aTris.begin();
	     it != pInitialNode->m_aTris.end(); ++it)
	{
		if (it->m_pSector)
			m_Nodes[it->m_pSector->m_nRenderNodeIndex]->m_aTris.push_back(*it);
	}
	for (CPCRenderTreeNode::TRawPolyList::const_iterator it = pInitialNode->m_SkyPortals.begin();
	     it != pInitialNode->m_SkyPortals.end(); ++it)
	{
		if (it->m_pSector)
			m_Nodes[it->m_pSector->m_nRenderNodeIndex]->m_SkyPortals.push_back(*it);
	}
	return true;
}

bool CPCRenderTree::ReadWorld(const CPreMainWorld* pMainWorld, const CPreWorld* pWorld)
{
	const CPreWorld& World = *pWorld;
	m_vWorldOffset = pMainWorld->m_vWorldOffset;
	m_sName = World.m_WorldName;

	GPOS pos = World.m_Polies.GetHeadPosition();
	while (pos)
		World.m_Polies.GetNext(pos)->CalcExtents(0.01f);

	ClearNodes();
	const uint8 nMainWorld = World.m_WorldInfoFlags & WMDEF_PHYSICSBSP;
	ActivateSubTask("Gathering Processed Data");

	CPCRenderTreeNode* pInitialNode =
		CreateInitialNode(pWorld, nMainWorld ?
			pMainWorld->m_pSectorTree : NULL);
	if (!pInitialNode)
	{
		ClearNodes();
		return false;
	}
	const LTVector vHalfDims = (World.m_PosMax - World.m_PosMin) * 0.5f;
	pInitialNode->m_vCenter = vHalfDims + World.m_PosMin;
	pInitialNode->m_vHalfDims = vHalfDims;
	pInitialNode->FixTJunctions();

	if (nMainWorld)
	{
		if (!CreateSectorNodes(pInitialNode, pMainWorld->m_pSectorTree))
		{
			delete pInitialNode;
			ClearNodes();
			return false;
		}
		delete pInitialNode;
	}
	else
	{
		pInitialNode->m_nIndex = 0;
		m_Nodes.push_back(pInitialNode);
	}

	m_nShadowVerts = 0;
	m_nShadowTris = 0;
	if (nMainWorld)
		ActivateSubTask("Optimizing Sections");

	uint32 nNode = 0;
	for (TNodeList::iterator it = m_Nodes.begin(); it != m_Nodes.end(); ++it, ++nNode)
	{
		if (nMainWorld)
		{
			SetProgressBar(static_cast<float>(nNode + 1) / static_cast<float>(m_Nodes.size()));
		}
		(*it)->UpdateBounds();
		(*it)->UpdateSectionList();
		(*it)->Optimize();
	}






	if (nMainWorld)
	{
		const uint32 nTris = m_nShadowVerts + m_nShadowTris;
		ReportMessage("%d triangles added for shadow volumes  (+ %d = %d (x%0.2f) total)",
		              m_nShadowTris, m_nShadowVerts, nTris,
		              static_cast<float>(nTris) / static_cast<float>(m_nShadowVerts));
	}
	return true;
}
