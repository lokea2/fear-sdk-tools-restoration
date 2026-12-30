#include "bdefs.h"
#include "objectresourcegatherer.h"
#include "streamingbuilder.h"
#include "SectorVisGeometry.h"
#include "EditRegion.h"
#include "EditPoly.h"
#include "PrefabRef.h"
#include "ltstrutils.h"

#include <float.h>
#include <math.h>

CObjectResourceGatherer::SResourceAreaMaps::SResourceAreaMaps()
{
}

CObjectResourceGatherer::SResourceAreaMaps::~SResourceAreaMaps()
{
	Clear();
}

void CObjectResourceGatherer::SResourceAreaMaps::Clear()
{
	for (TAreaMap::iterator iArea = m_Areas.begin(); iArea != m_Areas.end(); ++iArea)
		delete iArea->second;
	m_Areas.clear();
	m_ObjectAreas.clear();
}

CObjectResourceGatherer::SResourceAreas::SResourceAreas()
{
}

CObjectResourceGatherer::SResourceAreas::~SResourceAreas()
{
}

bool CObjectResourceGatherer::SResourceAreas::CollectAreas(CWorldNode* pRoot, CObjectResourceGatherer* pGatherer)
{
	if (!pRoot || !pGatherer || !pGatherer->m_pBuilder)
		return false;

	m_pGatherer = pGatherer;
	m_pBuilder = pGatherer->m_pBuilder;
	return CollectAreas(m_Maps.m_Areas, pRoot, NULL);
}

bool CObjectResourceGatherer::SResourceAreas::CollectAreas(TAreaMap& Areas, CWorldNode* pNode, CWorldNode* pPrefab)
{
	if (!pNode)
		return true;

	if (pNode->GetType() == Node_Object && !LTStrICmp(pNode->GetClassName(), "ObjectResourceArea"))
	{
		CObjectResourceArea* pArea = m_pBuilder->CreateResourceArea(*pNode->AsObject(), pPrefab);
		if (pArea)
		{
			const char* pszName = pNode->GetName();
			Areas.insert(TAreaMap::value_type(pszName, pArea));
		}
	}

	GPOS Pos = pNode->m_Children.GetHeadPosition();
	while (Pos)
	{
		if (!CollectAreas(Areas, pNode->m_Children.GetNext(Pos), pPrefab))
			return false;
	}
	return true;
}

void CObjectResourceGatherer::SResourceAreas::MapObjectToArea(const char* pszObject, const char* pszArea)
{
	if (!pszObject || !*pszObject || !pszArea || !*pszArea)
		return;

	TAreaMap::const_iterator iArea = m_Maps.m_Areas.find(pszArea);
	if (iArea == m_Maps.m_Areas.end())
		return;
	CObjectResourceArea* pArea = iArea->second;
	if (pArea)
		m_Maps.m_ObjectAreas[pszObject] = pArea;
}

CObjectResourceArea* CObjectResourceGatherer::SResourceAreas::FindArea(const char* pszObject) const
{
	TAreaMap::const_iterator iArea = m_Maps.m_ObjectAreas.find(pszObject);
	if (iArea != m_Maps.m_ObjectAreas.end())
		return iArea->second;
	return NULL;
}
