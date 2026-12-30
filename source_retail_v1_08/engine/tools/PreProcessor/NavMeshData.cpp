#include "bdefs.h"
#include "WorldNode.h"
#include "EditBrush.h"
#include "EditPoly.h"
#include "ltstrutils.h"
#include "iltoutconverter.h"
#include "NavMeshData.h"
#include "preworld.h"
#include "brushtoworld.h"
#include "processing.h"
#include "classbind.h"
#include "node_ops.h"
#include <float.h>
#include <time.h>

uint32 GetBrushType(CEditBrush *pBrush);

bool CNavMeshData::AddBlindData(CPreMainWorld* pWorld, const std::vector<uint8>& bytes) const
{
	uint32 nIndex;
	if (!pWorld)
		return false;
	if (!pWorld->AddBlindObjectData(bytes, 0x83f47c31, nIndex))
		return false;

	if (m_pPrimaryRoot)
	{
		CRealProp* pProp = static_cast<CRealProp*>(m_pPrimaryRoot->m_PropList.GetMatchingProp("BlindDataIndex", LT_PT_REAL));
		if (pProp)
			pProp->SetValue((float)nIndex + 0.1f);
	}
	return true;
}

void CNavMeshData::ReportStats() const
{
	ReportMessage("Brushes: %d", m_Brushes.size());
	ReportMessage("Carvers: %d", m_Carvers.m_Carvers.size());
	ReportMessage("Regions: %d", m_Regions.size());
	ReportMessage("Nodes: %d", m_CoverNodes.size());
}

void CNavMeshData::CalculateBounds()
{
	if (m_Brushes.empty())
	{
		m_vMin.x = 0.0f;
		m_vMax.x = 0.0f;
		m_vMin.z = 0.0f;
		m_vMax.z = 0.0f;
		return;
	}

	LTVector vFirst = m_Brushes.front().m_pBrush->m_Polies[0]->Pt(0);
	m_vMin = vFirst;
	m_vMax = vFirst;
	m_vMin.y = -FLT_MAX;
	m_vMax.y = FLT_MAX;
	for (std::vector<SNavMeshBrush>::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it)
	{
		uint32 nVerts = it->m_pBrush->m_Points.GetSize();
		for (uint32 i = 0; i < nVerts; ++i)
		{
			const LTVector& vPoint = it->m_pBrush->m_Polies[0]->Pt(i);
			LTVector vPos;
			vPos.z = vPoint.z;
			vPos.x = vPoint.x;
			const float &fX = vPos.x;
			if (fX < m_vMin.x)
				m_vMin.x = fX;
			else if (fX > m_vMax.x)
				m_vMax.x = fX;

			if (vPos.z < m_vMin.z)
				m_vMin.z = vPos.z;
			else if (vPos.z > m_vMax.z)
				m_vMax.z = vPos.z;
		}
	}
}

void CNavMeshData::SaveRegion(ILTOutConverter* pOut, const SNavMeshRegion& region) const
{
	*pOut << (uint32)region.m_Carvers.size();
	for (std::vector<SNavMeshCarver>::const_iterator it = region.m_Carvers.begin(); it != region.m_Carvers.end(); ++it)
		const_cast<CBrushHull&>(it->m_Hull).Write(pOut);
}

const SNavMeshCarver* CNavMeshData::GetCarver(uint32 nIndex) const
{
	if (nIndex < m_Carvers.m_Carvers.size())
		return &m_Carvers.m_Carvers[nIndex];
	return NULL;
}

CWorldNode* CNavMeshData::GetLink(uint32 nIndex) const
{
	if (nIndex < m_Links.size())
		return m_Links[nIndex];
	return NULL;
}

SNavMeshRegion* CNavMeshData::GetRegion(uint32 nIndex) const
{
	if (nIndex < m_Regions.size())
		return m_Regions[nIndex];
	return NULL;
}

bool CNavMeshData::Save(ILTOutConverter* pOut) const
{
	if (!pOut)
		return false;

	if (m_Brushes.empty())
		return true;

	uint32 nBrushes = m_Brushes.size();
	uint32 nLinks = m_Links.size();
	uint32 nRegions = m_Regions.size();
	uint32 nCoverNodes = m_CoverNodes.size();

	*pOut << (uint32)6;
	*pOut << m_vMin;
	*pOut << m_vMax;
	*pOut << m_nRootCount;
	*pOut << nBrushes;
	for (std::vector<SNavMeshBrush>::const_iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it)
	{
		*pOut << it->m_nMeshIndex;
		*pOut << it->m_nLinkIndex;
		uint32 nVerts = it->m_pBrush->m_Points.GetSize();
		*pOut << nVerts;
		for (uint32 i = 0; i < nVerts; ++i)
		{
			LTVector vPos = it->m_pBrush->m_Polies[0]->Pt(i);
			*pOut << vPos;
		}
	}

	SaveRegion(pOut, m_Carvers);
	*pOut << nRegions;
	for (std::vector<SNavMeshRegion*>::const_iterator it = m_Regions.begin(); it != m_Regions.end(); ++it)
		SaveRegion(pOut, **it);

	*pOut << nCoverNodes;
	for (std::vector<SNavMeshCoverNode*>::const_iterator it = m_CoverNodes.begin(); it != m_CoverNodes.end(); ++it)
	{
		SNavMeshCoverNode* pNode = *it;
		*pOut << pNode->m_nIndex;
		pOut->WriteString(pNode->m_sName.c_str());
		*pOut << pNode->m_vPos;
	}

	*pOut << nLinks;
	for (std::vector<SNavMeshBrush>::const_iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it)
	{
		if (it->m_nLinkIndex == -1)
			continue;

		*pOut << it->m_nLinkIndex;
		CWorldNode* pLink = GetLink(it->m_nLinkIndex);
		if (LTStrCmp(pLink->GetClassName(), "AINavMeshLinkLoseTarget") == 0)
			*pOut << (uint32)1;
		else
			*pOut << (uint32)0;

		uint32 nVerts = it->m_pBrush->m_Points.GetSize();
		*pOut << nVerts;
		for (uint32 i = 0; i < nVerts; ++i)
		{
			LTVector vPos = it->m_pBrush->m_Polies[0]->Pt(i);
			*pOut << vPos;
		}
	}

	*pOut << (uint32)m_Restrictions.size();
	for (std::vector<SNavMeshRestriction>::const_iterator it = m_Restrictions.begin(); it != m_Restrictions.end(); ++it)
	{
		*pOut << it->m_nMeshIndex;
		pOut->WriteString(it->m_sType.c_str());
		*pOut << (uint32)it->m_bInclude;
		*pOut << (uint32)it->m_Characters.size();
		for (uint32 i = 0; i < it->m_Characters.size(); ++i)
			pOut->WriteString(it->m_Characters[i].c_str());
	}
	return true;
}

int32 CNavMeshData::AddLink(CWorldNode* pNode)
{
	if (!pNode)
		return -1;

	CRealProp* pProp = static_cast<CRealProp*>(pNode->m_PropList.GetMatchingProp("AINavMeshLinkID", LT_PT_REAL));
	if (pProp)
		pProp->SetValue((float)m_Links.size());
	m_Links.push_back(pNode);
	return m_Links.size() - 1;
}

void CNavMeshData::AddCoverNode(CWorldNode* pNode)
{
	if (!pNode)
		return;

	SNavMeshCoverNode* pCover = new SNavMeshCoverNode;
	pCover->m_nIndex = m_CoverNodes.size();

	CStringProp* pName = static_cast<CStringProp*>(pNode->m_PropList.GetMatchingProp("Name", LT_PT_STRING));
	if (pName)
		pCover->m_sName = pName->GetString();

	CVectorProp* pPos = static_cast<CVectorProp*>(pNode->m_PropList.GetMatchingProp("Pos", LT_PT_VECTOR));
	if (pPos)
		pCover->m_vPos = pPos->m_Vector;

	m_CoverNodes.push_back(pCover);
}

void CNavMeshData::AddBrush(CEditBrush* pBrush, uint32 nMeshIndex, int32 nLinkIndex)
{
	if (pBrush)
	{
		SNavMeshBrush brush = { pBrush, nMeshIndex, nLinkIndex };
		m_Brushes.push_back(brush);
	}
}

void CNavMeshData::ProjectCarver(CEditBrush* pBrush, SNavMeshRegion& region)
{
	SNavMeshCarver carver;
	carver.m_pBrush = pBrush;
	carver.m_Hull.BuildFromBrush(carver.m_pBrush);
	if (carver.m_Hull.GetNumHullVerts() > 0)
		region.m_Carvers.push_back(carver);
}

void CNavMeshData::AddCarver(CEditBrush* pBrush)
{
	ProjectCarver(pBrush, m_Carvers);
}

void CNavMeshData::AddRegion(CWorldNode* pNode)
{
	SNavMeshRegion* pRegion = new SNavMeshRegion;
	CRealProp* pProp = static_cast<CRealProp*>(pNode->m_PropList.GetMatchingProp("AIRegionID", LT_PT_REAL));
	if (pProp)
		pProp->SetValue((float)m_Regions.size());

	for (GPOS pos = pNode->m_Children; pos;)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(pos);
		if (pChild->GetType() == Node_Brush)
		{
			CEditBrush* pBrush = static_cast<CEditBrush*>(pChild);
			if (pBrush->m_Polies.GetSize() != 1)
				ProjectCarver(pBrush, *pRegion);
		}
	}

	m_Regions.push_back(pRegion);
}

CNavMeshData::CNavMeshData()
{
	m_pPrimaryRoot = NULL;
	m_nRootCount = 0;
}

CNavMeshData::~CNavMeshData()
{
	for (std::vector<SNavMeshRegion*>::iterator it = m_Regions.begin(); it != m_Regions.end(); ++it)
		delete *it;

	for (std::vector<SNavMeshCoverNode*>::iterator it = m_CoverNodes.begin(); it != m_CoverNodes.end(); ++it)
		delete *it;
}

void CNavMeshData::ReadRestrictions(const TNavMeshNodes& roots)
{
	m_Restrictions.resize(roots.size());
	uint32 nMeshIndex = 1;
	uint32 nRestriction = 1;
	for (TNavMeshNodes::const_iterator it = roots.begin(); it != roots.end(); ++it)
	{
		CWorldNode* pRoot = *it;
		SNavMeshRestriction& restriction = m_Restrictions[nRestriction - 1];
		restriction.m_nMeshIndex = nMeshIndex;
		++nMeshIndex;
		++nRestriction;
		CPropList& props = pRoot->m_PropList;
		CStringProp* pType = static_cast<CStringProp*>(props.GetMatchingProp("NavMeshType", LT_PT_STRING));
		if (pType)
			restriction.m_sType = pType->GetString();

		CStringProp* pMask = static_cast<CStringProp*>(props.GetMatchingProp("MaskType", LT_PT_STRING));
		if (pMask)
			restriction.m_bInclude = LTStrEquals(pMask->GetString(), "Include");

		char szName[32];
		uint32 nCharacters = 0;
		for (uint32 i = 0; i < 16; ++i)
		{
			LTSNPrintF(szName, sizeof(szName), "%s%d", "CharacterType", i);
			CStringProp* pCharacter = static_cast<CStringProp*>(props.GetMatchingProp(szName, LT_PT_STRING));
			if (pCharacter && LTStrCmp(pCharacter->GetString(), "None") != 0)
				++nCharacters;
		}

		restriction.m_Characters.resize(nCharacters);
		uint32 nCharacter = 0;
		uint32 i = 0;
		do
		{
			LTSNPrintF(szName, sizeof(szName), "%s%d", "CharacterType", i);
			CStringProp* pCharacter = static_cast<CStringProp*>(props.GetMatchingProp(szName, LT_PT_STRING));
			if (pCharacter && LTStrCmp(pCharacter->GetString(), "None") != 0)
			{
				restriction.m_Characters[nCharacter] = pCharacter->GetString();
				++nCharacter;
			}
		}
		while (++i < 16);
	}
}

void CNavMeshData::LoadRestrictions(const TNavMeshNodes& roots)
{
	// Supply defaults for optional properties before reading each root.
	const SNavMeshRestriction defaults = { 0, false };
	m_Restrictions.resize(roots.size(), defaults);
	ReadRestrictions(roots);
}


