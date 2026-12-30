// ----------------------------------------------------------------------- //
//
// MODULE  : BrushContextMgr.cpp
//
// PURPOSE : The list of all the contexts that a brush can be used in, and which
//           of them are currently active
//
// ----------------------------------------------------------------------- //

#include "bdefs.h"
#include "brushcontextmgr.h"
#include "brushcontext.h"
#include "editbrush.h"
#include <algorithm>

// Sorts the contexts so that the ones with the highest priority are first
static bool SortContexts(const IBrushContext* pLHS, const IBrushContext* pRHS)
{
	return pLHS->m_nPriority > pRHS->m_nPriority;
}





CBrushContextMgr::CBrushContextMgr() :
	m_nActiveContexts(0)
{
	CreateContexts();

	LTASSERT(m_Contexts.size() <= 32, "Error: There are more than 32 contexts. Storage of the brush contexts needs to be updated to support more than 32 contexts");

	std::sort(m_Contexts.begin(), m_Contexts.end(), SortContexts);

	UpdateActiveContexts();
}

CBrushContextMgr::~CBrushContextMgr()
{
	for(TContextList::iterator it = m_Contexts.begin(); it != m_Contexts.end(); ++it)
	{
		delete *it;
	}
}

CBrushContextMgr& CBrushContextMgr::GetSingleton()
{
	static CBrushContextMgr s_Mgr;
	return s_Mgr;
}









uint32 CBrushContextMgr::GetNumContexts() const
{
	return m_Contexts.size();
}
const char* CBrushContextMgr::GetContextName(uint32 nIndex) const
{
	LTASSERT(nIndex < m_Contexts.size(), "Error: Invalid index into the contex list");
	return m_Contexts[nIndex]->GetName();
}

uint32 CBrushContextMgr::FindContext(const char* pszName) const
{
	for(uint32 nCurrContext = 0; nCurrContext < m_Contexts.size(); nCurrContext++)
	{
		if(stricmp(m_Contexts[nCurrContext]->GetName(), pszName) == 0)
			return nCurrContext;
	}

	return INVALID_CONTEXT;
}






bool CBrushContextMgr::IsContextActive(uint32 nIndex) const
{
	LTASSERT(nIndex < m_Contexts.size(), "Error: Invalid index into the contex list");
	return m_Contexts[nIndex]->m_bActive;
}


void CBrushContextMgr::ActivateContext(uint32 nIndex, bool bActivate)
{
	LTASSERT(nIndex < m_Contexts.size(), "Error: Invalid index into the contex list");
	m_Contexts[nIndex]->m_bActive = bActivate;

	UpdateActiveContexts();
}



uint32 CBrushContextMgr::GetContextPriority(uint32 nIndex) const
{
	LTASSERT(nIndex < m_Contexts.size(), "Error: Invalid index into the contex list");
	return m_Contexts[nIndex]->m_nPriority;
}

void CBrushContextMgr::UpdateBrushContexts(CEditBrush* pBrush) const
{
	uint32 nContexts = 0;

	for(uint32 nCurrContext = 0; nCurrContext < m_Contexts.size(); nCurrContext++)
	{
		if(m_Contexts[nCurrContext]->IsInContext(pBrush, nContexts))
			nContexts |= m_Contexts[nCurrContext]->m_nFlag;
	}

	pBrush->m_nContexts = nContexts;
}

void CBrushContextMgr::SetupNewBrush(CEditBrush* pBrush) const
{
	for(TContextList::const_iterator it = m_Contexts.begin(); it != m_Contexts.end(); ++it)
	{
		if((*it)->m_bActive && (*it)->SetupBrush(pBrush))
			break;
	}

	UpdateBrushContexts(pBrush);
}

void CBrushContextMgr::UpdateActiveContexts()
{
	m_nActiveContexts = 0;

	for(uint32 nCurrContext = 0; nCurrContext < m_Contexts.size(); nCurrContext++)
	{
		if(m_Contexts[nCurrContext]->m_bActive)
			m_nActiveContexts |= m_Contexts[nCurrContext]->m_nFlag;
	}
}

void CBrushContextMgr::CreateContexts()
{
	m_Contexts.reserve(32);

	m_Contexts.push_back(new CBrushContext_All);
	m_Contexts.push_back(new CBrushContext_Visibility);
	m_Contexts.push_back(new CBrushContext_AINavMesh);
	m_Contexts.push_back(new CBrushContext_AINavMeshCarver);
	m_Contexts.push_back(new CBrushContext_Default);
	m_Contexts.push_back(new CBrushContext_Solid);
	m_Contexts.push_back(new CBrushContext_Visualization);
	m_Contexts.push_back(new CBrushContext_StreamingRegion);
}
