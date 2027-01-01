// AssetTreeView.cpp : implementation of the CAssetTreeView class
//

#include "stdafx.h"
#include "resource.h"
#include "AssetView.h"
#include "AssetTreeView.h"
#include "MPFrameMgr.h"
#include "SimpleSplitter.h"	// one more header stood here (PopulateList shows it in the exe); which one is our guess

//the columns of the lists with resources
enum
{
	eColumn_Name,
	eColumn_Type,
	eColumn_ThisSize,
	eColumn_AllSize,
	eColumn_DependsOn,
	eColumn_UsedBy,
	eColumn_Count
};

static const char* s_szListColumns[eColumn_Count] =
{
	"Name",
	"Type",
	"Size This",
	"Size All",
	"Depends On",
	"Used By"
};

IMPLEMENT_DYNCREATE(CAssetTreeView, CMPFrameFormView)

BEGIN_MESSAGE_MAP(CAssetTreeView, CMPFrameFormView)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_RESOURCES, OnListColumnClick)
	ON_NOTIFY(TVN_SELCHANGED, IDC_DISKTREE, OnDiskTreeSelChanged)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TYPETREE, OnTypeTreeSelChanged)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_RESOURCES, OnListItemChanged)
	ON_COMMAND(ID_TREE_FINDONDISK, OnFindOnDisk)
	ON_COMMAND(ID_TREE_OPEN, OnOpen)
END_MESSAGE_MAP()

CAssetTreeView::CAssetTreeView() :
	CMPFrameFormView(IDD_ASSETTREEVIEW),
	m_pTabCtrl(NULL)
{
}

CAssetTreeView::~CAssetTreeView()
{
}

void CAssetTreeView::DoDataExchange(CDataExchange* pDX)
{
	CMPFrameFormView::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_DISKTREE, m_DiskTree);
	DDX_Control(pDX, IDC_TYPETREE, m_TypeTree);
	DDX_Control(pDX, IDC_RESOURCES, m_List);
}

bool CAssetTreeView::CreateLayout()
{
	CRect rcClient;
	GetClientRect(&rcClient);

	CMPFrameContainer* pContainer = NULL;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(NULL, this, rcClient, CMPFrameLayout::eLayout_Border, &pContainer))
		return false;

	m_pContainer = pContainer;
	pContainer->SetMargins(11, 11, 11, 11);
	pContainer->SetMargins(0, 0, 0, 0);

	CMPFrameTabContainer* pTabContainer = NULL;
	if(!CMPFrameMgr::GetSingleton().CreateTabContainer(m_pContainer, pContainer, rcClient, 0, 256, &pTabContainer))
		return false;

	m_pTabCtrl = pTabContainer->GetTabCtrl();

	{
		CMPFrameContainer* pTab = NULL;
		if(!CMPFrameMgr::GetSingleton().CreateTabItemContainer(m_pContainer, pTabContainer, "Disk", 0, CMPFrameLayout::eLayout_Border, &pTab))
			return false;
		pTab->AddControl(new CMPFrameControlWnd(m_DiskTree.GetSafeHwnd()));
	}

	{
		CMPFrameContainer* pTab = NULL;
		if(!CMPFrameMgr::GetSingleton().CreateTabItemContainer(m_pContainer, pTabContainer, "Type", 0, CMPFrameLayout::eLayout_Border, &pTab))
			return false;
		pTab->AddControl(new CMPFrameControlWnd(m_TypeTree.GetSafeHwnd()));
	}

	{
		CMPFrameContainer* pTab = NULL;
		if(!CMPFrameMgr::GetSingleton().CreateTabItemContainer(m_pContainer, pTabContainer, "Flat", 0, CMPFrameLayout::eLayout_Border, &pTab))
			return false;
		pTab->AddControl(new CMPFrameControlWnd(m_List.GetSafeHwnd()));
	}

	pContainer->AddControl(pTabContainer);

	int nWidth = rcClient.Width();
	int nHeight = rcClient.Height();

	//the grip is in the lower right corner
	if(::IsWindow(m_SizeGrip.GetSafeHwnd()))
	{
		RECT rcGrip;
		m_SizeGrip.GetWindowRect(&rcGrip);
		m_SizeGrip.SetWindowPos(NULL, nWidth - (rcGrip.right - rcGrip.left), nHeight - (rcGrip.bottom - rcGrip.top), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_SizeGrip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}

	if(m_pContainer)
		m_pContainer->SetRect(CRect(0, 0, nWidth, nHeight));

	CMPFrameMgr::GetSingleton().Load(m_pContainer, this, "CAssetTreeView");
	return true;
}

void CAssetTreeView::SaveLayout()
{
	CMPFrameMgr::GetSingleton().Save(m_pContainer, this, "CAssetTreeView");
}

BOOL CAssetTreeView::OnInitDialog()
{
	m_List.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP | LVS_EX_DOUBLEBUFFER);
	m_List.InsertColumn(eColumn_Name, s_szListColumns[eColumn_Name], LVCFMT_LEFT, 300);
	m_List.InsertColumn(eColumn_Type, s_szListColumns[eColumn_Type], LVCFMT_LEFT, 100);
	m_List.InsertColumn(eColumn_ThisSize, s_szListColumns[eColumn_ThisSize], LVCFMT_RIGHT, 80);
	m_List.InsertColumn(eColumn_AllSize, s_szListColumns[eColumn_AllSize], LVCFMT_RIGHT, 80);
	m_List.InsertColumn(eColumn_DependsOn, s_szListColumns[eColumn_DependsOn], LVCFMT_RIGHT, 80);
	m_List.InsertColumn(eColumn_UsedBy, s_szListColumns[eColumn_UsedBy], LVCFMT_RIGHT, 80);
	return TRUE;
}

void CAssetTreeView::ResetSort()
{
	if(!m_List.GetHeaderCtrl())
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	m_List.GetHeaderCtrl()->GetItem(m_Sort.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	m_List.GetHeaderCtrl()->SetItem(m_Sort.m_nColumn, &Item);
	m_List.SetSelectedColumn(-1);

	m_Sort.m_nColumn = -1;
	m_List.Invalidate();
}

void CAssetTreeView::PopulateTrees()
{
	CWaitCursor WaitCursor;

	m_List.DeleteAllItems();

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	__time64_t nStart;
	_time64(&nStart);
	m_DiskTree.PopulateTree(pDocument, this, pDocument->GetRootItem());
	__time64_t nDisk;
	_time64(&nDisk);

	char szTime[32];
	FormatTime(szTime, LTARRAYSIZE(szTime), nDisk - nStart, "%.2d:%.2d:%.2d");
	OutputDebugString("Disk Tree:\t\t");
	OutputDebugString(szTime);
	OutputDebugString("\n");

	m_TypeTree.PopulateTree(pDocument, this, pDocument->GetTypeRootItem());
	__time64_t nType;
	_time64(&nType);

	char szTypeTime[32];
	FormatTime(szTypeTime, LTARRAYSIZE(szTypeTime), nType - nDisk, "%.2d:%.2d:%.2d");
	OutputDebugString("Type Tree:\t\t");
	OutputDebugString(szTypeTime);
	OutputDebugString("\n");

	PopulateList(pDocument);
	__time64_t nList;
	_time64(&nList);

	char szListTime[32];
	FormatTime(szListTime, LTARRAYSIZE(szListTime), nList - nType, "%.2d:%.2d:%.2d");
	OutputDebugString("List:\t\t");
	OutputDebugString(szListTime);
	OutputDebugString("\n");
}

void CAssetTreeView::PopulateList(CAssetViewDoc* pDocument)
{
	ResetSort();
#line 195
	LTASSERT(pDocument, "Invalid document pointer");
	if(!pDocument)
		return;

	CString sName;
	CString sText;

	uint32 nResourceCount = pDocument->GetResourceCountInternal();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		CAssetResource* pResource = pDocument->GetResourceInternal(nResource);
		if(!pResource || !pResource->m_bVisible)
			continue;

		int nIcon = pDocument->GetIconIndexForResource(pResource);

		int nItem;
		if(!pDocument->IsResourceDiskFile(pResource))
		{
			sName = pDocument->GetString(pResource->m_nSourceFile);
			sName += '\\';
			sName += pDocument->GetString(pResource->m_nName);
			sName.Replace('/', '\\');
			nItem = m_List.InsertItem(nResource, sName, nIcon);
		}
		else
		{
			nItem = m_List.InsertItem(nResource, pDocument->GetString(pResource->m_nName), nIcon);
		}

		m_List.SetItemData(nItem, (DWORD_PTR)pResource);
		m_List.SetItemText(nItem, eColumn_Type, pDocument->GetString(pResource->m_nType));

		theApp.FormatSize(pResource->m_PlatformSize[pDocument->m_nActivePlatform].m_nThisSize, sText);
		m_List.SetItemText(nItem, eColumn_ThisSize, sText);

		theApp.FormatSize(pResource->m_PlatformSize[pDocument->m_nActivePlatform].m_nAllSize, sText);
		m_List.SetItemText(nItem, eColumn_AllSize, sText);

		sText.Format("%d", pResource->m_DependencyFromList.size());
		m_List.SetItemText(nItem, eColumn_DependsOn, sText);

		sText.Format("%d", pResource->m_DependencyToList.size());
		m_List.SetItemText(nItem, eColumn_UsedBy, sText);

		if(!pResource->m_bExists)
			m_List.SetItemState(nItem, LVIS_CUT, LVIS_CUT);
	}
}

int CALLBACK CAssetTreeView::CompareResources(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CAssetResource* pResource1 = (CAssetResource*)lParam1;
	CAssetResource* pResource2 = (CAssetResource*)lParam2;
	CAssetTreeView* pThis = (CAssetTreeView*)lParamSort;
	CAssetViewDoc* pDocument = pThis->GetDocument();

	switch(pThis->m_Sort.m_nColumn)
	{
	case eColumn_Name:
		{
			CString sName1;
			if(!pDocument->IsResourceDiskFile(pResource1))
			{
				sName1 = pDocument->GetString(pResource1->m_nSourceFile);
				sName1 += '\\';
				sName1 += pDocument->GetString(pResource1->m_nName);
				sName1.Replace('/', '\\');
			}
			else
			{
				sName1 = pDocument->GetString(pResource1->m_nName);
			}

			CString sName2;
			if(!pDocument->IsResourceDiskFile(pResource2))
			{
				sName2 = pDocument->GetString(pResource2->m_nSourceFile);
				sName2 += '\\';
				sName2 += pDocument->GetString(pResource2->m_nName);
				sName2.Replace('/', '\\');
			}
			else
			{
				sName2 = pDocument->GetString(pResource2->m_nName);
			}

			if(pThis->m_Sort.m_bAscending)
				return LTStrICmp(sName1, sName2);
			else
				return LTStrICmp(sName2, sName1);
		}

	case eColumn_Type:
		return pThis->m_Sort.m_bAscending ? LTStrICmp(pDocument->GetString(pResource1->m_nType), pDocument->GetString(pResource2->m_nType)) :
			LTStrICmp(pDocument->GetString(pResource2->m_nType), pDocument->GetString(pResource1->m_nType));

	case eColumn_ThisSize:
		{
			int64 nDifference = (int64)(pResource1->m_PlatformSize[eToolsPlatform_Source].m_nThisSize - pResource2->m_PlatformSize[eToolsPlatform_Source].m_nThisSize);
			if(pThis->m_Sort.m_bAscending)
			{
				if(nDifference < 0)
					return -1;
				if(nDifference > 0)
					return 1;
			}
			else
			{
				if(nDifference > 0)
					return -1;
				if(nDifference < 0)
					return 1;
			}
			return 0;
		}

	case eColumn_AllSize:
		{
			int64 nDifference = (int64)(pResource1->m_PlatformSize[eToolsPlatform_Source].m_nAllSize - pResource2->m_PlatformSize[eToolsPlatform_Source].m_nAllSize);
			if(pThis->m_Sort.m_bAscending)
				return (nDifference < 0) ? -1 : ((nDifference > 0) ? 1 : 0);
			else
				return (nDifference > 0) ? -1 : ((nDifference < 0) ? 1 : 0);
		}

	case eColumn_DependsOn:
		if(pThis->m_Sort.m_bAscending)
			return (int)pResource1->m_DependencyFromList.size() - (int)pResource2->m_DependencyFromList.size();
		else
			return (int)pResource2->m_DependencyFromList.size() - (int)pResource1->m_DependencyFromList.size();

	case eColumn_UsedBy:
		if(pThis->m_Sort.m_bAscending)
			return (int)pResource1->m_DependencyToList.size() - (int)pResource2->m_DependencyToList.size();
		else
			return (int)pResource2->m_DependencyToList.size() - (int)pResource1->m_DependencyToList.size();

	default:
		return 0;
	}
}

void CAssetTreeView::OnListColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMListView = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	*pResult = 0;

	CWaitCursor WaitCursor;

	SSortColumn OldSort = m_Sort;
	ResetSort();
	m_Sort = OldSort;

	//the same column again: the other direction
	if(m_Sort.m_nColumn == pNMListView->iSubItem)
		m_Sort.m_bAscending = !m_Sort.m_bAscending;
	else
		m_Sort.m_bAscending = true;
	m_Sort.m_nColumn = pNMListView->iSubItem;

	m_List.SortItems(CompareResources, (LPARAM)this);

	CHeaderCtrl* pHeader = m_List.GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_Sort.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_Sort.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_Sort.m_nColumn, &Item);
	m_List.SetSelectedColumn(m_Sort.m_nColumn);

}

void CAssetTreeView::OnDiskTreeSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	*pResult = 0;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	if(m_DiskTree.ItemHasChildren(pNMTreeView->itemNew.hItem))
	{
		CTreeContainer* pTreeItem = (CTreeContainer*)m_DiskTree.GetItemData(pNMTreeView->itemNew.hItem);
		if(pTreeItem)
			pResource = pTreeItem->m_pResource;
	}
	else
	{
		pResource = (CAssetResource*)m_DiskTree.GetItemData(pNMTreeView->itemNew.hItem);
	}

	pDocument->SelectResource(pResource, (CView*)&m_DiskTree, true);
}

void CAssetTreeView::OnTypeTreeSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	*pResult = 0;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	if(m_TypeTree.ItemHasChildren(pNMTreeView->itemNew.hItem))
	{
		CTreeContainer* pTreeItem = (CTreeContainer*)m_TypeTree.GetItemData(pNMTreeView->itemNew.hItem);
		if(pTreeItem)
			pResource = pTreeItem->m_pResource;
	}
	else
	{
		pResource = (CAssetResource*)m_TypeTree.GetItemData(pNMTreeView->itemNew.hItem);
	}

	pDocument->SelectResource(pResource, (CView*)&m_TypeTree, true);
}

void CAssetTreeView::OnListItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMListView = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	*pResult = 0;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	if((pNMListView->iItem != -1) && (pNMListView->uNewState & LVIS_SELECTED) && !(pNMListView->uOldState & LVIS_SELECTED))
	{
		CAssetResource* pResource = (CAssetResource*)m_List.GetItemData(pNMListView->iItem);
		pDocument->SelectResource(pResource, (CView*)&m_List, true);
	}
}

void CAssetTreeView::OnInitialUpdate()
{
	CMPFrameFormView::OnInitialUpdate();

	CAssetViewDoc* pDocument = GetDocument();
	if(pDocument)
	{
		m_List.SetImageList(&pDocument->m_ImageList, LVSIL_SMALL);
		m_DiskTree.SetImageList(&pDocument->m_ImageList, TVSIL_NORMAL);
		m_TypeTree.SetImageList(&pDocument->m_ImageList, TVSIL_NORMAL);
	}

	PopulateTrees();
}

void CAssetTreeView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
	//the selection in one window changes the others, they tell the document again
	static bool s_bUpdating = false;

	switch(lHint)
	{
	case eUpdate_Filter:
		PopulateTrees();
		break;

	case eUpdate_Selection:
		if(!s_bUpdating)
		{
			CAssetViewDoc* pDocument = GetDocument();
			if(pDocument)
			{
				s_bUpdating = true;
				if((CWnd*)&m_List != pSender)
					SelectInList();
				if((CWnd*)&m_DiskTree != pSender)
					SelectInTree(&m_DiskTree, pDocument->m_pRootItem);
				if((CWnd*)&m_TypeTree != pSender)
					SelectInTree(&m_TypeTree, pDocument->m_pTypeRootItem);
				s_bUpdating = false;
			}
		}
		break;
	}
}

void CAssetTreeView::SelectInList()
{
	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = pDocument->m_pSelected;
	if(!pResource)
		return;

	LVFINDINFO FindInfo = { 0 };
	FindInfo.flags = LVFI_PARAM;
	FindInfo.lParam = (LPARAM)pResource;
	int nItem = m_List.FindItem(&FindInfo);
	if(nItem != -1)
	{
		m_List.SetItemState(-1, 0, LVIS_SELECTED);
		m_List.SetItemState(nItem, LVIS_SELECTED, LVIS_SELECTED);
		m_List.EnsureVisible(nItem, FALSE);
	}
}

void CAssetTreeView::SelectInTree(CAssetDelayTreeCtrl* pTree, CTreeContainer* pRootItem)
{
	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = pDocument->m_pSelected;
	if(!pResource)
		return;

	CTreeContainer::TContainerList Path;
	pDocument->FindResourceInTree(pResource, Path, pRootItem);

	HTREEITEM hItem = pTree->FindItem(pResource, Path, 0, pTree->GetRoot());
	if(hItem)
	{
		pTree->SelectItem(hItem);
		pTree->EnsureVisible(hItem);
	}
}

void CAssetTreeView::OnFindOnDisk()
{
#line 576
	LTASSERT(m_pTabCtrl, "Invalid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	HTREEITEM hItem;
	CAssetResource* pResource = NULL;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		hItem = m_DiskTree.m_hMenuItem;
		if(!hItem)
			hItem = m_DiskTree.GetSelectedItem();
		if(m_DiskTree.ItemHasChildren(hItem))
		{
			CTreeContainer* pTreeItem = (CTreeContainer*)m_DiskTree.GetItemData(hItem);
			if(pTreeItem && pTreeItem->m_pResource)
			{
				pResource = pTreeItem->m_pResource;
				if(!pDocument->IsResourceDiskFile(pResource))
				{
					FindOnDisk(hItem, &m_DiskTree);
					return;
				}
			}
			else
			{
				FindOnDisk(hItem, &m_DiskTree);
				return;
			}
		}
		else
		{
			pResource = (CAssetResource*)m_DiskTree.GetItemData(hItem);
			if(!pDocument->IsResourceDiskFile(pResource))
			{
				FindOnDisk(hItem, &m_DiskTree);
				return;
			}
		}

		break;

	case 1:
		hItem = m_TypeTree.m_hMenuItem;
		if(!hItem)
			hItem = m_TypeTree.GetSelectedItem();
		if(m_TypeTree.ItemHasChildren(hItem))
		{
			CTreeContainer* pTreeItem = (CTreeContainer*)m_TypeTree.GetItemData(hItem);
			if(pTreeItem && pTreeItem->m_pResource)
			{
				pResource = pTreeItem->m_pResource;
				if(!pDocument->IsResourceDiskFile(pResource))
				{
					FindOnDisk(hItem, &m_TypeTree);
					return;
				}
			}
			else
			{
				FindOnDisk(hItem, &m_TypeTree);
				return;
			}
		}
		else
		{
			pResource = (CAssetResource*)m_TypeTree.GetItemData(hItem);
			if(!pDocument->IsResourceDiskFile(pResource))
			{
				FindOnDisk(hItem, &m_TypeTree);
				return;
			}
		}

		break;

	}

	if(!pResource)
		return;

	char szPath[512];
	LPCTSTR szName = pDocument->GetString(pResource->m_nName);
	theApp.m_ProjectDir.GetResourcePath(szName, szPath, LTARRAYSIZE(szPath));

	CString sParameters = "/n,/select,\"";
	sParameters += szPath;
	sParameters += "\"";
	ShellExecute(GetSafeHwnd(), NULL, "explorer.exe", sParameters, NULL, SW_SHOWNORMAL);
}

void CAssetTreeView::FindOnDisk(HTREEITEM hItem, CTreeCtrl* pTree)
{
	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	//the path is in the names of the items
	CString sPath;
	while(hItem)
	{
		CTreeContainer* pTreeItem = (CTreeContainer*)pTree->GetItemData(hItem);
		if(pTreeItem && pTreeItem->m_bPath)
		{
			LPCTSTR szName = pDocument->GetString(pTreeItem->m_nName);
			if(pDocument->IsContainerFile(szName))
			{
				sPath = szName;
			}
			else
			{
				CString sFolder(szName);
				sPath = sFolder + "\\" + sPath;
			}
		}

		hItem = pTree->GetParentItem(hItem);
	}

	char szPath[512];
	theApp.m_ProjectDir.GetResourcePath(sPath, szPath, LTARRAYSIZE(szPath));

	DWORD dwAttributes = GetFileAttributes(szPath);
	if(dwAttributes != INVALID_FILE_ATTRIBUTES)
	{
		if(dwAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			CString sParameters = "/n,\"";
			sParameters += szPath;
			sParameters += "\"";
			ShellExecute(GetSafeHwnd(), NULL, "explorer.exe", sParameters, NULL, SW_SHOWNORMAL);
		}
		else
		{
			CString sParameters = "/n,/select,\"";
			sParameters += szPath;
			sParameters += "\"";
			ShellExecute(GetSafeHwnd(), NULL, "explorer.exe", sParameters, NULL, SW_SHOWNORMAL);
		}
	}
}

void CAssetTreeView::OnOpen()
{
#line 725
	LTASSERT(m_pTabCtrl, "Invalid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	HTREEITEM hItem;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		hItem = m_DiskTree.m_hMenuItem;
		if(!hItem)
			hItem = m_DiskTree.GetSelectedItem();
		Open(hItem, &m_DiskTree);
		break;

	case 1:
		hItem = m_TypeTree.m_hMenuItem;
		if(!hItem)
			hItem = m_TypeTree.GetSelectedItem();
		Open(hItem, &m_TypeTree);
		break;
	}
}

void CAssetTreeView::Open(HTREEITEM hItem, CTreeCtrl* pTree)
{
	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	if(pTree->ItemHasChildren(hItem))
	{
		CTreeContainer* pTreeItem = (CTreeContainer*)pTree->GetItemData(hItem);
		if(pTreeItem && pTreeItem->m_pResource)
			pResource = pTreeItem->m_pResource;
	}
	else
	{
		pResource = (CAssetResource*)pTree->GetItemData(hItem);
	}

	if(!pResource)
		return;

	if(!pDocument->IsResourceDiskFile(pResource))
	{
		Open(pTree->GetParentItem(hItem), pTree);
		return;
	}

	char szPath[512];
	theApp.m_ProjectDir.GetResourcePath(pDocument->GetString(pResource->m_nName), szPath, LTARRAYSIZE(szPath));
	ShellExecute(GetSafeHwnd(), NULL, szPath, NULL, NULL, SW_SHOWNORMAL);
}
