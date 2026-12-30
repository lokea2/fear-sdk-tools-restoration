// RecentMenuMgr.cpp: the recently used file menus of the application
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "modeledit.h"
#include "modeleditdlg.h"
#include "recentmenumgr.h"

//from afximpl.h
BOOL AFXAPI AfxFullPath(LPTSTR lpszPathOut, LPCTSTR lpszFileIn);

IMPLEMENT_DYNAMIC(CRecentMenuMgr, CCmdTarget)

BEGIN_MESSAGE_MAP(CRecentMenuMgr, CCmdTarget)
	ON_UPDATE_COMMAND_UI_RANGE(0, 0xFFFF, OnUpdateRecentFile)
	ON_COMMAND_EX_RANGE(0, 0xFFFF, OnOpenRecentFile)
END_MESSAGE_MAP()

//the list can also sit in a sub menu
void CRecentMenuList::UpdateMenu(CCmdUI* pCmdUI)
{
	CMenu* pMenu = pCmdUI->m_pMenu;

	if(pCmdUI->m_pSubMenu)
		pCmdUI->m_pMenu = pCmdUI->m_pSubMenu;

	CRecentFileList::UpdateMenu(pCmdUI);

	if(pCmdUI->m_pSubMenu)
		pCmdUI->m_pMenu = pMenu;
}

CRecentMenuMgr::~CRecentMenuMgr()
{
	while(!m_Lists.IsEmpty())
	{
		CRecentMenuList* pList = (CRecentMenuList*)m_Lists.RemoveHead();
		pList->WriteList();
		delete pList;
	}
}

//adds a list, the items of its menu start at the specified command
CRecentMenuList* CRecentMenuMgr::AddList(UINT nIDStart, LPCTSTR lpszSection, LPCTSTR lpszEntryFormat, TRecentFileFilterFn pFilterFn,
										 int nSize, bool bDelayRead, int nMaxDispLen, UINT nStart)
{
	CRecentMenuList* pList = new CRecentMenuList(nIDStart, lpszSection, lpszEntryFormat, pFilterFn, nSize, nMaxDispLen, nStart);

	if(!bDelayRead)
		pList->ReadList();

	m_Lists.AddTail(pList);
	return pList;
}

CRecentMenuList* CRecentMenuMgr::FindList(UINT nID)
{
	POSITION pos = m_Lists.GetHeadPosition();
	while(pos)
	{
		CRecentMenuList* pList = (CRecentMenuList*)m_Lists.GetNext(pos);
		if((pList->GetIDStart() <= nID) && (nID < pList->GetIDStart() + pList->GetSize()))
			return pList;
	}

	return NULL;
}


//adds a file to the list that accepts it
bool CRecentMenuMgr::AddFile(LPCTSTR lpszPathName)
{
	TCHAR szTemp[_MAX_PATH];
	AfxFullPath(szTemp, lpszPathName);
	POSITION pos = m_Lists.GetHeadPosition();
	while(pos)
	{
		CRecentMenuList* pList = (CRecentMenuList*)m_Lists.GetNext(pos);
		if(pList->IsMyFile(szTemp))
		{
			pList->Add(szTemp);
			return true;
		}
	}
	return false;
}
void CRecentMenuMgr::OnUpdateRecentFile(CCmdUI* pCmdUI)
{
	CRecentMenuList* prfl = FindList(pCmdUI->m_nID);
	if(prfl)
	{
		pCmdUI->Enable(prfl->GetSize() > 0);
		prfl->UpdateMenu(pCmdUI);
	}
	else
	{
		pCmdUI->ContinueRouting();
	}
}
BOOL CRecentMenuMgr::OnOpenRecentFile(UINT nID)
{
	CRecentMenuList* prfl = FindList(nID);
	if(prfl)
	{
		int nIndex = nID - prfl->GetIDStart();
#line 105
		LTASSERT((*prfl)[nIndex].GetLength() != 0, __FUNCTION__);

		if(!((CModelEditDlg*)AfxGetMainWnd())->DoLoadModel((*prfl)[nIndex]))
			prfl->Remove(nIndex);

		return TRUE;
	}

	return FALSE;
}

//removes a list from the manager, the list itself is not deleted
bool CRecentMenuMgr::RemoveList(CRecentMenuList* pList)
{
	POSITION pos = m_Lists.Find(pList);
	if(pos)
	{
		m_Lists.RemoveAt(pos);
		return true;
	}

	return false;
}
