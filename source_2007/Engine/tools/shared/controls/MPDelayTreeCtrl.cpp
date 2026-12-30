//------------------------------------------------------------------
// MPDelayTreeCtrl.cpp
//------------------------------------------------------------------
#include "stdafx.h"
#include "MPDelayTreeCtrl.h"

IMPLEMENT_DYNAMIC(CMPDelayTreeCtrl, CTreeCtrl)

BEGIN_MESSAGE_MAP(CMPDelayTreeCtrl, CTreeCtrl)
	ON_NOTIFY_REFLECT_EX(TVN_ITEMEXPANDING, OnItemExpanding)
END_MESSAGE_MAP()

CMPDelayTreeCtrl::CMPDelayTreeCtrl()
{
}

CMPDelayTreeCtrl::~CMPDelayTreeCtrl()
{
}

HTREEITEM CMPDelayTreeCtrl::InsertDummyItem(HTREEITEM hParent)
{
	HTREEITEM hItem = InsertItem("[Data Unavailable]", 0, 0, hParent);
	if(!hItem)
		return NULL;

	SetItemData(hItem, (DWORD_PTR)-1);
	return hItem;
}

BOOL CMPDelayTreeCtrl::OnItemExpanding(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	*pResult = 0;

	if(pNMTreeView->action & TVE_EXPAND)
	{
		HTREEITEM hChild = GetChildItem(pNMTreeView->itemNew.hItem);
		if(hChild && (GetItemData(hChild) == (DWORD_PTR)-1))
		{
			CWaitCursor WaitCursor;

			if(PopulateItem(pNMTreeView->itemNew.hItem, pNMTreeView->itemNew.lParam))
				DeleteItem(hChild);
		}
	}

	return FALSE;
}

HTREEITEM CMPDelayTreeCtrl::InsertDelayItem(LPCTSTR szText, int nImage, int nSelectedImage, HTREEITEM hParent, HTREEITEM hInsertAfter)
{
	HTREEITEM hItem = InsertItem(szText, nImage, nSelectedImage, hParent, hInsertAfter);
	if(!hItem)
		return NULL;

	InsertDummyItem(hItem);
	return hItem;
}
