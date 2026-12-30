//------------------------------------------------------------------
//
//   MODULE  : SPELLMGR.CPP
//
//   PURPOSE : Implements class CSpellMgr
//
//   CREATED : On 10/29/98 At 6:08:04 PM
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "SpellMgr.h"
#include "ltassert.h"
#include <algorithm>

//------------------------------------------------------------------
//
//   FUNCTION : CSpellMgr()
//
//   PURPOSE  : Standard constuctor
//
//------------------------------------------------------------------

CSpellMgr::CSpellMgr()
{
}

//------------------------------------------------------------------
//
//   FUNCTION : ~CSpellMgr
//
//   PURPOSE  : Standard destructor
//
//------------------------------------------------------------------

CSpellMgr::~CSpellMgr()
{
	// Call Term()

	Term();
}

//------------------------------------------------------------------
//
//   FUNCTION : Term()
//
//   PURPOSE  : Terminates class CSpellMgr
//
//------------------------------------------------------------------

void CSpellMgr::Term()
{
	CLinkListNode<CSpell *> *pNode = m_collSpells.GetHead();

	while (pNode)
	{
		delete pNode->m_Data;

		pNode = pNode->m_pNext;
	}

	m_collSpells.RemoveAll();

	for (std::vector<CEffectPropertySet *>::iterator it = m_collPrefabs.begin(); it != m_collPrefabs.end(); it ++)
	{
		delete *it;
	}

	m_collPrefabs.clear();
}

//------------------------------------------------------------------
//
//   FUNCTION : AddSpell()
//
//   PURPOSE  : Adds a new spell
//
//------------------------------------------------------------------

CSpell* CSpellMgr::AddSpell()
{
	CSpell *pNewSpell = new CSpell;
	if (!pNewSpell) return NULL;

	// Add it to the list of spells

	m_collSpells.AddTail(pNewSpell);
	
	// Success !!

	return pNewSpell;
}

//------------------------------------------------------------------
//
//   FUNCTION : DeleteSpell()
//
//   PURPOSE  : Deletes a spell
//
//------------------------------------------------------------------

void CSpellMgr::DeleteSpell(CSpell *pSpell)
{
	CLinkListNode<CSpell *> *pNode = m_collSpells.GetHead();

	while (pNode)
	{
		if (pNode->m_Data == pSpell)
		{
			// Found it in the list....

			delete pSpell;

			m_collSpells.Remove(pNode);

			// Success !!
			
			return;
		}
		
		pNode = pNode->GetNext();
	}

	// Shouldn't EVER EVER get here....

#line 134 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellMgr.cpp"
	LTASSERT(0, "");
#line 131 "SpellMgr.cpp"
}

//------------------------------------------------------------------
//
//   FUNCTION : FindSpellByName()
//
//   PURPOSE  : Locates a named spell and returns it
//
//------------------------------------------------------------------

CSpell* CSpellMgr::FindSpellByName(const char *sSpellName)
{
	CLinkListNode<CSpell *> *pNode = m_collSpells.GetHead();

	while (pNode)
	{
		if (stricmp(pNode->m_Data->GetName(), sSpellName) == 0) return pNode->m_Data;

		pNode = pNode->m_pNext;
	}

	// Failure....

	return NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : GetUniqueSpellName()
//
//   PURPOSE  : Makes a name that no spell has yet
//
//------------------------------------------------------------------

void CSpellMgr::GetUniqueSpellName(const char *sName, CString &sResult)
{
	sResult = sName;

	int nIndex = 1;

	CString sBase(sName);
	sBase.TrimRight("1234567890_");

	while (FindSpellByName(sResult))
	{
		sResult.Format("%s_%d", sBase, nIndex);
		nIndex ++;
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : AddPrefab()
//
//   PURPOSE  : Adds a new prefab
//
//------------------------------------------------------------------

CEffectPropertySet* CSpellMgr::AddPrefab(const CEffectTypeDesc *pTypeDesc)
{
	CEffectPropertySet *pNewPrefab = new CEffectPropertySet(pTypeDesc);
	if (!pNewPrefab) return NULL;

	m_collPrefabs.push_back(pNewPrefab);

	return pNewPrefab;
}

//------------------------------------------------------------------
//
//   FUNCTION : DeletePrefab()
//
//   PURPOSE  : Deletes a prefab
//
//------------------------------------------------------------------

void CSpellMgr::DeletePrefab(CEffectPropertySet *pPrefab)
{
	std::vector<CEffectPropertySet *>::iterator it = std::find(m_collPrefabs.begin(), m_collPrefabs.end(), pPrefab);

	if (it != m_collPrefabs.end())
	{
		delete pPrefab;
		m_collPrefabs.erase(it);
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : FindPrefabByName()
//
//   PURPOSE  : Locates a named prefab and returns it
//
//------------------------------------------------------------------

CEffectPropertySet* CSpellMgr::FindPrefabByName(const char *sPrefabName)
{
	for (std::vector<CEffectPropertySet *>::iterator it = m_collPrefabs.begin(); it != m_collPrefabs.end(); it ++)
	{
		if ((*it)->CompareName(sPrefabName) == 0) return *it;
	}

	return NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : GetUniquePrefabName()
//
//   PURPOSE  : Makes a name that no prefab has yet
//
//------------------------------------------------------------------

void CSpellMgr::GetUniquePrefabName(const char *sName, CString &sResult)
{
	sResult = sName;

	int nIndex = 1;

	CString sBase(sName);
	sBase.TrimRight("1234567890_");

	while (FindPrefabByName(sResult))
	{
		sResult.Format("%s_%d", sBase, nIndex);
		nIndex ++;
	}
}
