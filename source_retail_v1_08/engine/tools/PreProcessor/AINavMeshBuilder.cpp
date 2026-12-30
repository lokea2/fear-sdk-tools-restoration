#include "bdefs.h"
#include "WorldNode.h"
#include "preworld.h"
#include "brushtoworld.h"
#include "processing.h"
#include "ltstrutils.h"
#include "classbind.h"
#include "node_ops.h"
#include "iltoutconverter.h"
#include "AINavMeshBuilder.h"

uint32 GetBrushType(CEditBrush *pBrush);

uint8 CAINavMeshBuilder::HasBrushType(CWorldNode* pBrush, const char* pszType)
{
	if (pBrush)
	{
		CBaseProp* pProp = pBrush->m_PropList.GetProp("Type");
		if (pProp && pProp->GetType() == LT_PT_STRING)
			return static_cast<uint8>(stricmp(static_cast<CStringProp*>(pProp)->GetString(), pszType) == 0);
	}
	return false;
}

bool CAINavMeshBuilder::IsValidNavMeshLink(CWorldNode* pNode)
{
	if (!pNode)
		return false;
	if (pNode->m_Children.GetSize() <= 1)
		return true;

	ReportWarning("NavMeshLink '%s' has more than 1 child! Omitting from AINavMesh.", pNode->GetName());
	return false;
}

bool CAINavMeshBuilder::IsValidNavMeshCarver(CEditBrush* pBrush)
{
	if (!pBrush)
		return false;
	if (pBrush->m_Polies.GetSize() != 1)
		return true;

	ReportWarning("Carver '%s' has only than 1 poly! Omitting from AINavMesh.", pBrush->GetName());
	return false;
}

bool CAINavMeshBuilder::IsValidNavMeshRegion(CWorldNode* pNode)
{
	if (!pNode)
		return false;

	int nBrushes = 0;
	for (GPOS pos = pNode->m_Children; pos;)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(pos);
		if (pChild->GetType() != Node_Brush)
			continue;

		CEditBrush* pBrush = static_cast<CEditBrush*>(pChild);
		if (pBrush->m_Polies.GetSize() == 1)
			ReportWarning("Region '%s' contains brush '%s' with only than 1 poly! Omitting from AIRegion.", pNode->GetName(), pBrush->GetName());
		else
		{
			CBaseProp* pProp = pBrush->m_PropList.GetProp("Type");
			const bool bNormal = pProp && pProp->GetType() == LT_PT_STRING && stricmp(static_cast<CStringProp*>(pProp)->GetString(), "Normal") == 0;
			if (!bNormal)
				ReportWarning("Region '%s' contains brush of type other than Normal! Omitting from AIRegion.", pNode->GetName(), pBrush->GetName());
			else
				++nBrushes;
		}
	}

	if (nBrushes < 1)
	{
		ReportWarning("Region '%s' has no brushes! Omitting from AINavMesh.", pNode->GetName());
		return false;
	}
	return true;
}

void CAINavMeshBuilder::CollectNavMeshCarvers(CWorldNode* pNode, CNavMeshData* pData)
{
	if (!pNode || !pData)
		return;
	if (pNode->GetType() == Node_Brush) {
		CEditBrush* pBrush = static_cast<CEditBrush*>(pNode);
		bool bValid = false;
		if (HasBrushType(pBrush, "AINavMeshCarver"))
			bValid = IsValidNavMeshCarver(pBrush);
		if (bValid)
			pData->AddCarver(pBrush);
	}
	for (GPOS pos = pNode->m_Children; pos;)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(pos);
		CollectNavMeshCarvers(pChild, pData);
	}
}

void CAINavMeshBuilder::CollectNavMeshRegions(CWorldNode* pNode, CNavMeshData* pData)
{
	if (!pNode || !pData)
		return;

	if (pNode->GetType() == Node_Object && stricmp(pNode->GetClassName(), "AIRegion") == 0 &&
	    IsValidNavMeshRegion(pNode))
	{
		pData->AddRegion(pNode);
	}
	else
	{
		for (GPOS pos = pNode->m_Children; pos;)
		{
			CWorldNode* pChild = pNode->m_Children.GetNext(pos);
			CollectNavMeshRegions(pChild, pData);
		}
	}
}

void CAINavMeshBuilder::CollectNavMeshCoverNodes(CWorldNode* pNode, CNavMeshData* pData)
{
	if (!pNode || !pData)
		return;

	if (pNode->GetType() == Node_Object && stricmp(pNode->GetClassName(), "AINodeCover") == 0)
		pData->AddCoverNode(pNode);

	for (GPOS pos = pNode->m_Children; pos;)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(pos);
		CollectNavMeshCoverNodes(pChild, pData);
	}
}

uint32 CAINavMeshBuilder::CollectNavMeshRoots(CWorldNode* pNode, TNavMeshNodes* pRoots)
{
	if (!pNode || !pRoots)
		return 0;

	WorldNodeType type = pNode->GetType();
	uint32 nRoots = 0;
	if (type == Node_Object && stricmp(pNode->GetClassName(), "AINavMesh") == 0)
	{
		pRoots->push_back(pNode);
		return 1;
	}
	else
	{
		for (GPOS pos = pNode->m_Children; pos;)
		{
			CWorldNode* pChild = pNode->m_Children.GetNext(pos);
			nRoots += CollectNavMeshRoots(pChild, pRoots);
		}
	}
	return nRoots;
}

void CAINavMeshBuilder::DestroyNavMeshCarvers(CEditRegion* pRegion, CNavMeshData* pData)
{
	if (pRegion && pData)
	{
		int32 nCarvers = pData->GetNumCarvers();
		for (int32 i = 0; i < nCarvers; ++i)
		{
			const SNavMeshCarver* pCarver = pData->GetCarver(i);
			if (pCarver)
				no_DestroyNode(pRegion, pCarver->m_pBrush, FALSE);
		}
	}
}

void CAINavMeshBuilder::DestroyNavMeshRegionBrushes(CEditRegion* pRegion, CNavMeshData* pData)
{
	if (!pRegion || !pData)
		return;

	int32 nRegions = pData->GetNumRegions();
	for (int32 i = 0; i < nRegions; ++i)
	{
		SNavMeshRegion* pRegionData = pData->GetRegion(i);
		if (pRegionData)
		{
			for (std::vector<SNavMeshCarver>::iterator it = pRegionData->m_Carvers.begin(); it != pRegionData->m_Carvers.end(); ++it)
			{
				CEditBrush* pBrush = it->m_pBrush;
				no_DestroyNode(pRegion, pBrush, TRUE);
			}
		}
	}
}

void CAINavMeshBuilder::DetachNavMeshLinks(CEditRegion* pRegion, CNavMeshData* pData)
{
	if (!pRegion || !pData)
		return;

	int32 nLinks = pData->GetNumLinks();
	for (int32 i = 0; i < nLinks; ++i)
	{
		CWorldNode* pNode = pData->GetLink(i);
		if (pNode)
		{
			CEditRegion* pEditRegion = pRegion;
			for (GPOS pos = pNode->m_Children; pos;)
			{
				CWorldNode* pChild = pNode->m_Children.GetNext(pos);
				no_DestroyNode(pEditRegion, pChild, TRUE);
			}
			pNode->RemoveFromTree();
		}
	}
}

void CAINavMeshBuilder::AttachNavMeshLinks(CEditRegion* pRegion, CNavMeshData* pData, CWorldNode* pRoot)
{
	if (pRegion && pData && pRoot)
	{
		int32 nLinks = pData->GetNumLinks();
		for (int32 i = 0; i < nLinks; ++i)
		{
			CWorldNode* pNode = pData->GetLink(i);
			if (pNode)
			{
				pRoot->m_Children.AddHead(pNode);
				pNode->SetParent(pRoot);
			}
		}
	}
}

CAINavMeshBuilder::CAINavMeshBuilder()
{
	m_pRegion = NULL;
	m_pPrimaryRoot = NULL;
	m_pData = NULL;
}

CAINavMeshBuilder::~CAINavMeshBuilder()
{
	if (m_pRegion && m_pPrimaryRoot)
	{
		DestroyNavMeshCarvers(m_pRegion, m_pData);
		DestroyNavMeshRegionBrushes(m_pRegion, m_pData);
		DetachNavMeshLinks(m_pRegion, m_pData);
		for (TNavMeshNodes::iterator it = m_Roots.begin(); it != m_Roots.end(); ++it)
		{
			CWorldNode* pRoot = *it;
			CEditRegion* pRegion = m_pRegion;
			if (pRegion && pRoot)
			{
				for (GPOS pos = pRoot->m_Children; pos;)
				{
					CWorldNode* pChild = pRoot->m_Children.GetNext(pos);
					no_DestroyNode(pRegion, pChild, TRUE);
				}
			}
		}

		AttachNavMeshLinks(m_pRegion, m_pData, m_pPrimaryRoot);
	}
	delete m_pData;
}

bool CAINavMeshBuilder::IsValidBrush(CEditBrush* pBrush)
{
	if (!pBrush)
		return false;

	CBaseProp* pProp = pBrush->m_PropList.GetProp("Type");
	bool bNormal = pProp && pProp->GetType() == LT_PT_STRING &&
	               stricmp(static_cast<CStringProp*>(pProp)->GetString(), "Normal") == 0;
	if (!bNormal)
	{
		LTVector vPos = pBrush->GetUpperLeftCornerPos() + m_vWorldOffset;
		ReportWarning("Brush '%s' (at %f %f %f) is not of type \"Normal\"! Omitting from AINavMesh.",
		              pBrush->GetName(), vPos.x, vPos.y, vPos.z);
		return false;
	}

	if (pBrush->m_Polies.GetSize() > 1)
	{
		LTVector vPos = m_vWorldOffset + pBrush->GetUpperLeftCornerPos();
		ReportWarning("Brush '%s' (at %f %f %f) has more than 1 poly! Omitting from AINavMesh.",
		              pBrush->GetName(), vPos.x, vPos.y, vPos.z);
		return false;
	}

	if (pBrush->m_Polies[0]->IsConcave())
	{
		LTVector vPos = m_vWorldOffset + pBrush->GetUpperLeftCornerPos();
		ReportWarning("Brush '%s' (at %f %f %f) is concave! Omitting from AINavMesh.",
		              pBrush->GetName(), vPos.x, vPos.y, vPos.z);
		return false;
	}

	LTVector vNormal = pBrush->m_Polies[0]->Normal();
	if (vNormal.Dot(LTVector(0.0f, 1.0f, 0.0f)) < 0.0f)
	{
		LTVector vPos = m_vWorldOffset + pBrush->GetUpperLeftCornerPos();
		ReportWarning("Brush '%s' (at %f %f %f) is downward facing! Omitting from AINavMesh.",
		              pBrush->GetName(), vPos.x, vPos.y, vPos.z);
		return false;
	}

	CWorldNode* pParent = pBrush->GetParent();
	if (pParent && strnicmp(pParent->GetClassName(), "AINavMeshLink", 13) == 0 &&
	    pParent->m_Children.GetSize() > 1)
	{
		LTVector vPos = m_vWorldOffset + pBrush->GetUpperLeftCornerPos();
		ReportWarning("Brush '%s' (at %f %f %f) is the child of a NavMeshLink with more than 1 child! Omitting from AINavMesh.",
		              pBrush->GetName(), vPos.x, vPos.y, vPos.z);
		return false;
	}

	return true;
}

void CAINavMeshBuilder::CollectBrushes(CWorldNode* pNode, uint32 nMeshIndex, CNavMeshData* pData)
{
	if (!pNode || !pData)
		return;

	if (pNode->GetType() == Node_Brush)
	{
		CWorldNode* pParent = pNode->GetParent();
		int32 nLinkIndex = -1;
		if (pParent && strnicmp(pParent->GetClassName(), "AINavMeshLink", 13) == 0 &&
		    IsValidNavMeshLink(pParent))
			nLinkIndex = pData->AddLink(pParent);

		CEditBrush* pBrush = static_cast<CEditBrush*>(pNode);
		if (IsValidBrush(pBrush))
			pData->AddBrush(pBrush, nMeshIndex, nLinkIndex);
	}

	for (GPOS pos = pNode->m_Children; pos;)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(pos);
		CollectBrushes(pChild, nMeshIndex, pData);
	}
}

CNavMeshData* CAINavMeshBuilder::Collect(CEditRegion* pRegion, const LTVector& vWorldOffset)
{
	if (!pRegion)
		return NULL;

	m_pRegion = pRegion;
	m_vWorldOffset = vWorldOffset;
	CWorldNode* pRoot = pRegion->GetRootNode();
	uint32 nRoots = CollectNavMeshRoots(pRoot, &m_Roots);
	if (m_Roots.empty())
	{
		ReportMessage("No AINavMesh found in level.");
		return NULL;
	}

	m_pPrimaryRoot = m_Roots.front();
	m_pData = new CNavMeshData;
	m_pData->m_pPrimaryRoot = m_pPrimaryRoot;
	CNavMeshData* pRootData = m_pData;
	pRootData->m_nRootCount = nRoots;
	m_pData->ReadRestrictions(m_Roots);
	uint32 nMeshIndex = 1;
	for (TNavMeshNodes::iterator it = m_Roots.begin(); it != m_Roots.end(); ++it, ++nMeshIndex)
	{
		CWorldNode* pNode = *it;
		CPropList& props = pNode->m_PropList;
		CRealProp* pIndex = static_cast<CRealProp*>(props.GetMatchingProp("AINavMeshIndex", LT_PT_LONGINT));
		if (pIndex)
		{
			pIndex->SetValue((float)nMeshIndex);
		}
		else
		{
			pIndex = new CRealProp("AINavMeshIndex");
			if (!pIndex)
			{
				ReportError("Unable to allocate memory for a new nav mesh index property");
				delete m_pData;
				m_pData = NULL;
				return NULL;
			}
			pIndex->m_Type = LT_PT_LONGINT;
			pIndex->SetValue((float)nMeshIndex);
			uint32 nPropIndex = props.m_Props.GetSize();
			CBaseProp* pNewProp = pIndex;
			props.m_Props.Insert(nPropIndex, pNewProp);
		}

		CollectBrushes(pNode, nMeshIndex, m_pData);
	}

	CollectNavMeshCarvers(pRoot, m_pData);
	CollectNavMeshRegions(pRoot, m_pData);
	CollectNavMeshCoverNodes(pRoot, m_pData);
	m_pData->CalculateBounds();
	return m_pData;
}
