// AssetDelayTreeCtrl.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "AssetView.h"
#include "AssetDelayTreeCtrl.h"
#include <algorithm>

IMPLEMENT_DYNAMIC(CAssetDelayTreeCtrl, CMPDelayTreeCtrl)

BEGIN_MESSAGE_MAP(CAssetDelayTreeCtrl, CMPDelayTreeCtrl)
	ON_NOTIFY_REFLECT(NM_RCLICK, OnRClick)
	ON_MESSAGE(WM_MENU_CLOSED, OnMenuClosed)
END_MESSAGE_MAP()

CAssetDelayTreeCtrl::CAssetDelayTreeCtrl() :
	m_pDocument(NULL),
	m_hMenuItem(NULL)
{
}

CAssetDelayTreeCtrl::~CAssetDelayTreeCtrl()
{
}

bool CAssetDelayTreeCtrl::PopulateTree(CAssetViewDoc* pDocument, CView* pTreeView, CTreeContainer* pRootItem)
{
#line 65
	LTASSERT(pDocument, "Invalid document pointer");
	if(!pDocument)
		return false;
#line 69
	LTASSERT(pTreeView, "Invalid tree view pointer");
	if(!pTreeView)
		return false;

	DeleteAllItems();
	m_ItemList.resize(0);

	m_pTreeView = pTreeView;
	m_pDocument = pDocument;

	if(!pRootItem)
		return false;

	m_hRoot = InsertItem(pDocument->GetString(pRootItem->m_nName), 0, 0);
	if(!m_hRoot)
		return false;

	AddChildren(m_hRoot, pRootItem);
	Expand(m_hRoot, TVE_EXPAND);
	return true;
}

bool CAssetDelayTreeCtrl::PopulateItem(HTREEITEM hItem, LPARAM lParam)
{
	CTreeContainer* pTreeItem = (CTreeContainer*)lParam;
	if(!pTreeItem)
		return false;

	AddChildren(hItem, pTreeItem);
	return true;
}

bool CAssetDelayTreeCtrl::HasVisibleResource(CTreeContainer* pTreeItem)
{
	if(!pTreeItem)
		return false;

	uint32 nResourceCount = (uint32)pTreeItem->m_ResourceList.size();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		if(pTreeItem->m_ResourceList[nResource] && pTreeItem->m_ResourceList[nResource]->m_bVisible)
			return true;
	}

	uint32 nFileCount = (uint32)pTreeItem->m_FileList.size();
	for(uint32 nFile = 0; nFile < nFileCount; nFile++)
	{
		CTreeContainer* pFile = pTreeItem->m_FileList[nFile];
		if(!pFile)
			continue;

		if(pFile->m_pResource && pFile->m_pResource->m_bVisible)
			return true;

		if(HasVisibleResource(pFile))
			return true;
	}

	uint32 nFolderCount = (uint32)pTreeItem->m_FolderList.size();
	for(uint32 nFolder = 0; nFolder < nFolderCount; nFolder++)
	{
		CTreeContainer* pFolder = pTreeItem->m_FolderList[nFolder];
		if(pFolder && HasVisibleResource(pFolder))
			return true;
	}

	return false;
}

bool CAssetDelayTreeCtrl::HasExistingResource(CTreeContainer* pTreeItem)
{
	if(!pTreeItem)
		return false;

	uint32 nResourceCount = (uint32)pTreeItem->m_ResourceList.size();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		if(pTreeItem->m_ResourceList[nResource] && pTreeItem->m_ResourceList[nResource]->m_bExists)
			return true;
	}

	uint32 nFileCount = (uint32)pTreeItem->m_FileList.size();
	for(uint32 nFile = 0; nFile < nFileCount; nFile++)
	{
		CTreeContainer* pFile = pTreeItem->m_FileList[nFile];
		if(!pFile)
			continue;

		if(pFile->m_pResource && pFile->m_pResource->m_bExists)
			return true;

		if(HasExistingResource(pFile))
			return true;
	}

	uint32 nFolderCount = (uint32)pTreeItem->m_FolderList.size();
	for(uint32 nFolder = 0; nFolder < nFolderCount; nFolder++)
	{
		CTreeContainer* pFolder = pTreeItem->m_FolderList[nFolder];
		if(pFolder && HasExistingResource(pFolder))
			return true;
	}

	return false;
}

void CAssetDelayTreeCtrl::GetSize(CTreeContainer* pTreeItem, uint32 nPlatform, uint64& nSize)
{
	if(pTreeItem->m_pResource)
		nSize += pTreeItem->m_pResource->m_PlatformSize[nPlatform].m_nThisSize;

	uint32 nFolderCount = (uint32)pTreeItem->m_FolderList.size();
	for(uint32 nFolder = 0; nFolder < nFolderCount; nFolder++)
	{
		CTreeContainer* pFolder = pTreeItem->m_FolderList[nFolder];
		if(!pFolder || !HasVisibleResource(pFolder))
			continue;

		GetSize(pFolder, nPlatform, nSize);
	}

	uint32 nFileCount = (uint32)pTreeItem->m_FileList.size();
	for(uint32 nFile = 0; nFile < nFileCount; nFile++)
	{
		CTreeContainer* pFile = pTreeItem->m_FileList[nFile];
		if(!pFile)
			continue;

		if(pFile->m_pResource && !pFile->m_pResource->m_bVisible)
			continue;

		if(!pFile->m_pResource && !HasVisibleResource(pFile))
			continue;

		GetSize(pFile, nPlatform, nSize);
	}

	uint32 nResourceCount = (uint32)pTreeItem->m_ResourceList.size();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		CAssetResource* pResource = pTreeItem->m_ResourceList[nResource];
		if(!pResource || !pResource->m_bVisible)
			continue;

		nSize += pResource->m_PlatformSize[nPlatform].m_nThisSize;
	}
}

void CAssetDelayTreeCtrl::GetResourceCount(CTreeContainer* pTreeItem, uint32& nCount)
{
	if(pTreeItem->m_pResource)
		nCount++;

	uint32 nFolderCount = (uint32)pTreeItem->m_FolderList.size();
	for(uint32 nFolder = 0; nFolder < nFolderCount; nFolder++)
	{
		CTreeContainer* pFolder = pTreeItem->m_FolderList[nFolder];
		if(!pFolder || !HasVisibleResource(pFolder))
			continue;

		GetResourceCount(pFolder, nCount);
	}

	uint32 nFileCount = (uint32)pTreeItem->m_FileList.size();
	for(uint32 nFile = 0; nFile < nFileCount; nFile++)
	{
		CTreeContainer* pFile = pTreeItem->m_FileList[nFile];
		if(!pFile)
			continue;

		if(pFile->m_pResource && !pFile->m_pResource->m_bVisible)
			continue;

		if(!pFile->m_pResource && !HasVisibleResource(pFile))
			continue;

		GetResourceCount(pFile, nCount);
	}

	uint32 nResourceCount = (uint32)pTreeItem->m_ResourceList.size();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		CAssetResource* pResource = pTreeItem->m_ResourceList[nResource];
		if(!pResource || !pResource->m_bVisible)
			continue;

		nCount++;
	}
}

bool CAssetDelayTreeCtrl::DoesItemExist(HTREEITEM hItem)
{
	CString sPath;
	while(hItem)
	{
		CTreeContainer* pTreeItem = (CTreeContainer*)GetItemData(hItem);
		if(pTreeItem && pTreeItem->m_bPath)
		{
			LPCTSTR szName = m_pDocument->GetString(pTreeItem->m_nName);

			//what is in a database is no file
			if(m_pDocument->IsContainerFile(szName))
				return true;

			CString sFolder(szName);
			sPath = sFolder + "\\" + sPath;
		}

		hItem = GetParentItem(hItem);
	}

	char szFile[512];
	theApp.m_ProjectDir.GetResourcePath(sPath, szFile, LTARRAYSIZE(szFile));
	return GetFileAttributes(szFile) != INVALID_FILE_ATTRIBUTES;
}

void CAssetDelayTreeCtrl::AddChildren(HTREEITEM hParent, CTreeContainer* pTreeItem)
{
	CString sSize;
	CString sName;

	uint32 nFolderCount = (uint32)pTreeItem->m_FolderList.size();
	for(uint32 nFolder = 0; nFolder < nFolderCount; nFolder++)
	{
		CTreeContainer* pFolder = pTreeItem->m_FolderList[nFolder];
		if(!pFolder || !HasVisibleResource(pFolder))
			continue;

		sName = m_pDocument->GetString(pFolder->m_nName);

		if(!pFolder->m_bPath)
		{
			CString sCount;
			uint32 nCount = 0;
			GetResourceCount(pFolder, nCount);
			sCount.Format("%d", nCount);

			sName += " (";
			sName += sCount;
			sName += ")";
		}

		uint64 nSize = 0;
		GetSize(pFolder, m_pDocument->m_nActivePlatform, nSize);
		theApp.FormatSize(nSize, sSize);

		sName += " (";
		sName += sSize;
		sName += ")";

		HTREEITEM hItem = InsertDelayItem(sName, 0, 1, hParent, TVI_LAST);
		SetItemData(hItem, (DWORD_PTR)pFolder);

		if(!DoesItemExist(hItem))
			SetItemState(hItem, TVIS_CUT, TVIS_CUT);
	}

	uint32 nFileCount = (uint32)pTreeItem->m_FileList.size();
	for(uint32 nFile = 0; nFile < nFileCount; nFile++)
	{
		CTreeContainer* pFile = pTreeItem->m_FileList[nFile];
		if(!pFile)
			continue;

		if(pFile->m_pResource && !pFile->m_pResource->m_bVisible)
			continue;

		bool bChildren = HasVisibleResource(pFile);
		if(!pFile->m_pResource && !bChildren)
			continue;

		//(always the size for the first platform)
		uint64 nSize = 0;
		GetSize(pFile, 0, nSize);
		theApp.FormatSize(nSize, sSize);

		sName = m_pDocument->GetString(pFile->m_nName);
		sName += " (";
		sName += sSize;
		sName += ")";

		int nIcon = 0;
		int nSelectedIcon = 1;
		bool bMissing;
		if(pFile->m_pResource)
		{
			nIcon = nSelectedIcon = m_pDocument->GetIconIndexForResource(pFile->m_pResource);
			bMissing = !pFile->m_pResource->m_bExists;
		}
		else
		{
			m_pDocument->GetIconIndexForFile(pFile->m_nName, nIcon, nSelectedIcon);
			bMissing = !HasExistingResource(pFile);
		}

		HTREEITEM hItem;
		if(bChildren)
			hItem = InsertDelayItem(sName, nIcon, nSelectedIcon, hParent, TVI_LAST);
		else
			hItem = InsertItem(sName, nIcon, nSelectedIcon, hParent, TVI_LAST);
		SetItemData(hItem, (DWORD_PTR)pFile);

		if(pFile->m_pResource)
		{
			TResourceItemList::iterator itItem = std::lower_bound(m_ItemList.begin(), m_ItemList.end(), pFile->m_pResource);
			m_ItemList.insert(itItem, SResourceItem(pFile->m_pResource, hItem));
		}

		if(bMissing || (!pFile->m_pResource && !DoesItemExist(hItem)))
			SetItemState(hItem, TVIS_CUT, TVIS_CUT);
	}

	uint32 nResourceCount = (uint32)pTreeItem->m_ResourceList.size();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		CAssetResource* pResource = pTreeItem->m_ResourceList[nResource];
		if(!pResource || !pResource->m_bVisible)
			continue;

		int nIcon = m_pDocument->GetIconIndexForResource(pResource);
		bool bMissing = !pResource->m_bExists;

		HTREEITEM hItem = InsertItem(m_pDocument->GetString(pResource->m_nShortName), nIcon, nIcon, hParent, TVI_LAST);
		SetItemData(hItem, (DWORD_PTR)pResource);

		TResourceItemList::iterator itItem = std::lower_bound(m_ItemList.begin(), m_ItemList.end(), pResource);
		m_ItemList.insert(itItem, SResourceItem(pResource, hItem));

		if(bMissing)
			SetItemState(hItem, TVIS_CUT, TVIS_CUT);
	}
}

HTREEITEM CAssetDelayTreeCtrl::FindItem(CAssetResource* pResource, const CTreeContainer::TContainerList& Path, uint32 nPath, HTREEITEM hItem)
{
	if(nPath >= Path.size())
	{
		for(uint32 nTry = 0; nTry < 2; nTry++)
		{
			TResourceItemList::iterator itEnd = m_ItemList.end();
			TResourceItemList::iterator itItem = std::lower_bound(m_ItemList.begin(), itEnd, pResource);
			if((itItem != itEnd) && (itItem->m_pResource == pResource))
				return itItem->m_hItem;

			HTREEITEM hChild = GetChildItem(hItem);
			while(hChild)
			{
				if(ItemHasChildren(hChild))
				{
					CTreeContainer* pTreeItem = (CTreeContainer*)GetItemData(hChild);
					if(pTreeItem && (pTreeItem->m_pResource == pResource))
						return hChild;
				}
				else if((CAssetResource*)GetItemData(hChild) == pResource)
				{
					return hChild;
				}

				hChild = GetNextSiblingItem(hChild);
			}

			Expand(hItem, TVE_EXPAND);
		}

		return NULL;
	}

	CTreeContainer* pTreeItem = Path[nPath];

	HTREEITEM hChild = NULL;
	for(uint32 nTry = 0; nTry < 2; nTry++)
	{
		TResourceItemList::iterator itEnd = m_ItemList.end();
		TResourceItemList::iterator itItem = std::lower_bound(m_ItemList.begin(), itEnd, pResource);
		if((itItem != itEnd) && (itItem->m_pResource == pResource))
			return itItem->m_hItem;

		hChild = GetChildItem(hItem);
		while(hChild)
		{
			if(ItemHasChildren(hChild) && ((CTreeContainer*)GetItemData(hChild) == pTreeItem))
				break;
			hChild = GetNextSiblingItem(hChild);
		}
		if(hChild)
			break;

		//the children are added now
		Expand(hItem, TVE_EXPAND);
	}

	return FindItem(pResource, Path, nPath + 1, hChild);
}

void CAssetDelayTreeCtrl::OnRClick(NMHDR* pNMHDR, LRESULT* pResult)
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
		m_hMenuItem = hItem;

		CAssetResource* pResource = NULL;
		if(ItemHasChildren(hItem))
		{
			CTreeContainer* pTreeItem = (CTreeContainer*)GetItemData(hItem);
			if(pTreeItem && pTreeItem->m_pResource)
				pResource = pTreeItem->m_pResource;
		}
		else
		{
			pResource = (CAssetResource*)GetItemData(hItem);
		}

		if(pResource)
		{
			CMenu Menu;
			Menu.LoadMenu(IDR_TREE_RESOURCE);
			CMenu* pPopup = Menu.GetSubMenu(0);
			if(pPopup)
				pPopup->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, AfxGetMainWnd());
		}
		else
		{
			CMenu Menu;
			Menu.LoadMenu(IDR_TREE_FOLDER);
			CMenu* pPopup = Menu.GetSubMenu(0);
			if(pPopup)
				pPopup->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, AfxGetMainWnd());
		}
	}

	PostMessage(WM_MENU_CLOSED);
}

LRESULT CAssetDelayTreeCtrl::OnMenuClosed(WPARAM wParam, LPARAM lParam)
{
	m_hMenuItem = NULL;
	return 0;
}
