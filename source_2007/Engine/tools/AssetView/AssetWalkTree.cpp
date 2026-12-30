// AssetWalkTree.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "AssetView.h"
#include "AssetWalkTree.h"

IMPLEMENT_DYNAMIC(CAssetWalkTree, CMPDelayTreeCtrl)

BEGIN_MESSAGE_MAP(CAssetWalkTree, CMPDelayTreeCtrl)
	ON_NOTIFY_REFLECT(TVN_DELETEITEM, OnDeleteItem)
	ON_NOTIFY_REFLECT(NM_RCLICK, OnRClick)
	ON_MESSAGE(WM_MENU_CLOSED, OnMenuClosed)
	ON_NOTIFY_REFLECT(NM_DBLCLK, OnDblclk)
END_MESSAGE_MAP()

CAssetWalkTree::CAssetWalkTree() :
	m_hMenuItem(NULL)
{
}

CAssetWalkTree::~CAssetWalkTree()
{
}

CAssetResource* CAssetWalkTree::GetResource(HTREEITEM hItem)
{
	SItemData* pItemData = (SItemData*)GetItemData(hItem);
	if(!pItemData || (pItemData == (SItemData*)-1) || (pItemData->m_eType != eItem_Resource))
		return NULL;

	return pItemData->m_pResource;
}

bool CAssetWalkTree::PopulateTree(CAssetViewDoc* pDocument, CListCtrl* pListView)
{
#line 49
	LTASSERT(pDocument, "Invalid document pointer");
	if(!pDocument)
		return false;
#line 52
	LTASSERT(pListView, "Invalid list view pointer");
	if(!pListView)
		return false;

	m_pDocument = pDocument;
	m_pListView = pListView;

	DeleteAllItems();

	CAssetResource* pSelected = m_pDocument->m_pSelected;
	if(pSelected)
	{
		TFolderList FolderList;
		AddResourceToTree(pSelected, TVI_ROOT, FolderList);
	}

	return true;
}

HTREEITEM CAssetWalkTree::AddResourceToTree(CAssetResource* pResource, HTREEITEM hParent, TFolderList& FolderList)
{
#line 74
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return NULL;

	HTREEITEM hFolder = hParent;
	if(hParent != TVI_ROOT)
		hFolder = AddFolderToTree(pResource, hParent, FolderList);

	bool bChildren = HasChildren(pResource);
	int nIcon = m_pDocument->GetIconIndexForResource(pResource);

	//(the same name in both cases)
	uint32 nName = pResource->m_nName;
	if(m_pDocument->IsResourceRecord(pResource))
		nName = pResource->m_nName;

	HTREEITEM hItem;
	if(bChildren)
		hItem = InsertDelayItem(m_pDocument->GetString(nName), nIcon, nIcon, hFolder, TVI_LAST);
	else
		hItem = InsertItem(m_pDocument->GetString(nName), nIcon, nIcon, hFolder, TVI_LAST);

	SetItemData(hItem, (DWORD_PTR)new SItemData(pResource));
	return hItem;
}

HTREEITEM CAssetWalkTree::AddFolderToTree(CAssetResource* pResource, HTREEITEM hParent, TFolderList& FolderList)
{
#line 104
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return NULL;

	uint32 nFolderCount = (uint32)FolderList.size();
	for(uint32 nFolder = 0; nFolder < nFolderCount; nFolder++)
	{
		if(FolderList[nFolder].m_nType == pResource->m_nType)
			return FolderList[nFolder].m_hItem;
	}

	HTREEITEM hItem = InsertItem(m_pDocument->GetString(pResource->m_nType), 0, 1, hParent, TVI_LAST);
	SetItemData(hItem, (DWORD_PTR)new SItemData(pResource->m_nType));

	FolderList.push_back(SFolder(pResource->m_nType, hItem));
	return hItem;
}

void CAssetWalkTree::OnDeleteItem(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	*pResult = 0;

	SItemData* pItemData = (SItemData*)GetItemData(pNMTreeView->itemOld.hItem);
	if(pItemData && (pItemData != (SItemData*)-1))
		delete pItemData;
}

void CAssetWalkTree::OnRClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	CPoint ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptClient = ptScreen;
	ScreenToClient(&ptClient);

	UINT nFlags = 0;
	HTREEITEM hItem = HitTest(ptClient, &nFlags);
	if(hItem && !(nFlags & TVHT_NOWHERE))
	{
		SItemData* pItemData = (SItemData*)GetItemData(hItem);
		if(pItemData && (pItemData != (SItemData*)-1) && (pItemData->m_eType == eItem_Resource) && pItemData->m_pResource)
		{
			m_hMenuItem = hItem;

			CMenu Menu;
			Menu.LoadMenu(IDR_WALKTREE);
			CMenu* pPopup = Menu.GetSubMenu(0);
			if(pPopup)
			{
				pPopup->SetDefaultItem(0, TRUE);
				pPopup->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, AfxGetMainWnd());
			}
		}
	}

	PostMessage(WM_MENU_CLOSED);
}

LRESULT CAssetWalkTree::OnMenuClosed(WPARAM wParam, LPARAM lParam)
{
	m_hMenuItem = NULL;
	return 0;
}

void CAssetWalkTree::OnDblclk(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	CPoint ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptClient = ptScreen;
	ScreenToClient(&ptClient);

	UINT nFlags = 0;
	HTREEITEM hItem = HitTest(ptClient, &nFlags);
	if(hItem && !(nFlags & TVHT_NOWHERE) && !ItemHasChildren(hItem) && GetParentItem(hItem))
	{
		SItemData* pItemData = (SItemData*)GetItemData(hItem);
		if(pItemData && (pItemData != (SItemData*)-1) && (pItemData->m_eType == eItem_Resource) && pItemData->m_pResource)
			m_pListView->PostMessage(WM_COMMAND, ID_SELECT_RESOURCE);
	}
}
