// AssetListView.cpp : implementation of the CAssetListView class
//

#include "stdafx.h"
#include "resource.h"
#include "AssetView.h"
#include "AssetListView.h"
#include "MPFrameMgr.h"
#include "SimpleSplitter.h"

//the columns of the lists with resources
enum
{
	eColumn_Name,
	eColumn_Type,
	eColumn_ThisSize,
	eColumn_AllSize,
	eColumn_DependsOn,
	eColumn_UsedBy,
	eColumn_UseCount,
	eColumn_Count
};

//the columns of the list with the properties
enum
{
	ePropertyColumn_Name,
	ePropertyColumn_Type,
	ePropertyColumn_Value,
	ePropertyColumn_Count
};

//the columns of the list with the sizes
enum
{
	eSizeColumn_Platform,
	eSizeColumn_This,
	eSizeColumn_All,
	eSizeColumn_Count
};

static const char* s_szResourceColumns[eColumn_Count] =
{
	"Name",
	"Type",
	"Size This",
	"Size All",
	"Depends On",
	"Used By",
	"Count"
};

static const char* s_szPropertyColumns[ePropertyColumn_Count] =
{
	"Name",
	"Type",
	"Value"
};

static const char* s_szSizeColumns[eSizeColumn_Count] =
{
	"Platform",
	"Size This",
	"Size All"
};

IMPLEMENT_DYNCREATE(CAssetListView, CMPFrameFormView)

BEGIN_MESSAGE_MAP(CAssetListView, CMPFrameFormView)
	ON_COMMAND(ID_SELECT_RESOURCE, OnTreeSynchronize)
	ON_COMMAND(ID_TREE_FINDONDISK, OnTreeFindOnDisk)
	ON_COMMAND(ID_LIST_SYNCHRONIZE, OnListSynchronize)
	ON_COMMAND(ID_LIST_FINDONDISK, OnListFindOnDisk)
	ON_COMMAND(ID_LIST_EXPORT, OnListExport)
	ON_COMMAND(ID_LIST_OPEN, OnListOpen)
	ON_COMMAND(ID_TREE_OPEN, OnTreeOpen)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_FROM, OnTreeFromSelChanged)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_TO, OnTreeToSelChanged)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_LIST_FROM, OnListFromColumnClick)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_LIST_TO, OnListToColumnClick)
	ON_NOTIFY(NM_RCLICK, IDC_LIST_FROM, OnListFromRClick)
	ON_NOTIFY(NM_RCLICK, IDC_LIST_TO, OnListToRClick)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_LIST_FROM, OnListFromItemActivate)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_LIST_TO, OnListToItemActivate)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_PROPERTIES, OnPropertyColumnClick)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_SIZES, OnSizeColumnClick)
END_MESSAGE_MAP()

CAssetListView::CAssetListView() :
	CMPFrameFormView(IDD_ASSETLISTVIEW)
{
}

CAssetListView::~CAssetListView()
{
}

void CAssetListView::DoDataExchange(CDataExchange* pDX)
{
	CMPFrameFormView::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_TREE_FROM, m_TreeFrom);
	DDX_Control(pDX, IDC_LIST_FROM, m_ListFrom);
	DDX_Control(pDX, IDC_TREE_TO, m_TreeTo);
	DDX_Control(pDX, IDC_LIST_TO, m_ListTo);
	DDX_Control(pDX, IDC_PROPERTIES, m_PropertyList);
	DDX_Control(pDX, IDC_SIZES, m_SizeList);
}

void CAssetListView::SaveLayout()
{
	CMPFrameMgr::GetSingleton().Save(m_pContainer, this, "CAssetListView");
}

bool CAssetListView::CreateLayout()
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
		if(!CMPFrameMgr::GetSingleton().CreateTabItemContainer(m_pContainer, pTabContainer, "Depends On", 0, CMPFrameLayout::eLayout_Border, &pTab))
			return false;

		CMPFrameSplitContainer* pSplitContainer = NULL;
		if(!CMPFrameMgr::GetSingleton().CreateSplitContainer(m_pContainer, pTab, rcClient, CMPFrameLayout::eLayout_Border, CMPFrameLayout::eLayout_Border,
			SSS_HORZ | SSS_NOEDGE | SSS_TRACKSOLID, 257, &pSplitContainer))
			return false;
		pSplitContainer->GetSplitter()->SetRatio(0.8f);

		CMPFrameContainer* pTop = pSplitContainer->GetContainerA();
		pTop->SetMargins(0, 0, 0, 0);
		pTop->AddControl(new CMPFrameControlWnd(m_TreeFrom.GetSafeHwnd()));

		CMPFrameContainer* pBottom = pSplitContainer->GetContainerB();
		pBottom->SetMargins(0, 0, 0, 0);
		pBottom->AddControl(new CMPFrameControlWnd(m_ListFrom.GetSafeHwnd()));

		pTab->AddControl(pSplitContainer);
	}

	{
		CMPFrameContainer* pTab = NULL;
		if(!CMPFrameMgr::GetSingleton().CreateTabItemContainer(m_pContainer, pTabContainer, "Used By", 0, CMPFrameLayout::eLayout_Border, &pTab))
			return false;

		CMPFrameSplitContainer* pSplitContainer = NULL;
		if(!CMPFrameMgr::GetSingleton().CreateSplitContainer(m_pContainer, pTab, rcClient, CMPFrameLayout::eLayout_Border, CMPFrameLayout::eLayout_Border,
			SSS_HORZ | SSS_NOEDGE | SSS_TRACKSOLID, 258, &pSplitContainer))
			return false;
		pSplitContainer->GetSplitter()->SetRatio(0.8f);

		CMPFrameContainer* pTop = pSplitContainer->GetContainerA();
		pTop->SetMargins(0, 0, 0, 0);
		pTop->AddControl(new CMPFrameControlWnd(m_TreeTo.GetSafeHwnd()));

		CMPFrameContainer* pBottom = pSplitContainer->GetContainerB();
		pBottom->SetMargins(0, 0, 0, 0);
		pBottom->AddControl(new CMPFrameControlWnd(m_ListTo.GetSafeHwnd()));

		pTab->AddControl(pSplitContainer);
	}

	{
		CMPFrameContainer* pTab = NULL;
		if(!CMPFrameMgr::GetSingleton().CreateTabItemContainer(m_pContainer, pTabContainer, "Properties", 0, CMPFrameLayout::eLayout_Border, &pTab))
			return false;

		CMPFrameSplitContainer* pSplitContainer = NULL;
		if(!CMPFrameMgr::GetSingleton().CreateSplitContainer(m_pContainer, pTab, rcClient, CMPFrameLayout::eLayout_Border, CMPFrameLayout::eLayout_Border,
			SSS_HORZ | SSS_NOEDGE | SSS_TRACKSOLID, 259, &pSplitContainer))
			return false;
		pSplitContainer->GetSplitter()->SetRatio(0.5f);

		CMPFrameContainer* pTop = pSplitContainer->GetContainerA();
		pTop->SetMargins(0, 0, 0, 0);
		pTop->AddControl(new CMPFrameControlWnd(m_SizeList.GetSafeHwnd()));

		CMPFrameContainer* pBottom = pSplitContainer->GetContainerB();
		pBottom->SetMargins(0, 0, 0, 0);
		pBottom->AddControl(new CMPFrameControlWnd(m_PropertyList.GetSafeHwnd()));

		pTab->AddControl(pSplitContainer);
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

	CMPFrameMgr::GetSingleton().Load(m_pContainer, this, "CAssetListView");
	return true;
}

BOOL CAssetListView::OnInitDialog()
{
	CListCtrl* pLists[] = { &m_ListFrom, &m_ListTo };
	for(uint32 nList = 0; nList < LTARRAYSIZE(pLists); nList++)
	{
		CListCtrl* pList = pLists[nList];
		pList->SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP | LVS_EX_DOUBLEBUFFER);
		pList->InsertColumn(eColumn_Name, s_szResourceColumns[eColumn_Name], LVCFMT_LEFT, 300);
		pList->InsertColumn(eColumn_Type, s_szResourceColumns[eColumn_Type], LVCFMT_LEFT, 100);
		pList->InsertColumn(eColumn_ThisSize, s_szResourceColumns[eColumn_ThisSize], LVCFMT_RIGHT, 80);
		pList->InsertColumn(eColumn_AllSize, s_szResourceColumns[eColumn_AllSize], LVCFMT_RIGHT, 80);
		pList->InsertColumn(eColumn_DependsOn, s_szResourceColumns[eColumn_DependsOn], LVCFMT_RIGHT, 80);
		pList->InsertColumn(eColumn_UsedBy, s_szResourceColumns[eColumn_UsedBy], LVCFMT_RIGHT, 80);
		pList->InsertColumn(eColumn_UseCount, s_szResourceColumns[eColumn_UseCount], LVCFMT_RIGHT, 80);
	}

	m_SizeList.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP | LVS_EX_DOUBLEBUFFER);
	m_SizeList.InsertColumn(eSizeColumn_Platform, s_szSizeColumns[eSizeColumn_Platform], LVCFMT_LEFT, 150);
	m_SizeList.InsertColumn(eSizeColumn_This, s_szSizeColumns[eSizeColumn_This], LVCFMT_RIGHT, 80);
	m_SizeList.InsertColumn(eSizeColumn_All, s_szSizeColumns[eSizeColumn_All], LVCFMT_RIGHT, 80);

	m_PropertyList.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP | LVS_EX_DOUBLEBUFFER);
	m_PropertyList.InsertColumn(ePropertyColumn_Name, s_szPropertyColumns[ePropertyColumn_Name], LVCFMT_LEFT, 150);
	m_PropertyList.InsertColumn(ePropertyColumn_Type, s_szPropertyColumns[ePropertyColumn_Type], LVCFMT_LEFT, 80);
	m_PropertyList.InsertColumn(ePropertyColumn_Value, s_szPropertyColumns[ePropertyColumn_Value], LVCFMT_LEFT, 300);

	return TRUE;
}

void CAssetListView::OnInitialUpdate()
{
	CMPFrameFormView::OnInitialUpdate();

	CAssetViewDoc* pDocument = GetDocument();
	if(pDocument)
	{
		m_TreeFrom.SetImageList(&pDocument->m_ImageList, TVSIL_NORMAL);
		m_ListFrom.SetImageList(&pDocument->m_ImageList, LVSIL_SMALL);
		m_TreeTo.SetImageList(&pDocument->m_ImageList, TVSIL_NORMAL);
		m_ListTo.SetImageList(&pDocument->m_ImageList, LVSIL_SMALL);
	}

	Populate();
}

void CAssetListView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
	switch(lHint)
	{
	case eUpdate_Filter:
	case eUpdate_Selection:
		Populate();
		break;
	}
}

void CAssetListView::Populate()
{
	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	m_ListFrom.DeleteAllItems();
	ResetSort(&m_ListFrom, &m_SortFrom);
	m_ListTo.DeleteAllItems();
	ResetSort(&m_ListTo, &m_SortTo);

	m_TreeFrom.PopulateTree(pDocument, (CListCtrl*)this);
	m_TreeTo.PopulateTree(pDocument, (CListCtrl*)this);

	ResetSort(&m_PropertyList, &m_SortProperty);
	PopulatePropertyList();

	ResetSort(&m_SizeList, &m_SortSize);
	PopulateSizeList();
}

void CAssetListView::ResetSort(CListCtrl* pList, SSortColumn* pSortColumn)
{
	if(!pList->GetHeaderCtrl())
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pList->GetHeaderCtrl()->GetItem(pSortColumn->m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	pList->GetHeaderCtrl()->SetItem(pSortColumn->m_nColumn, &Item);
	pList->SetSelectedColumn(-1);

	pSortColumn->m_nColumn = -1;
	pList->Invalidate();
}

void CAssetListView::OnTreeSynchronize()
{
#line 260
	LTASSERT(m_pTabCtrl, "Inavlid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	HTREEITEM hItem;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		hItem = m_TreeFrom.m_hMenuItem;
		if(!hItem)
			hItem = m_TreeFrom.GetSelectedItem();
		pResource = m_TreeFrom.GetResource(hItem);
		if(pResource)
			pDocument->SelectResource(pResource, NULL, true);
		break;

	case 1:
		hItem = m_TreeTo.m_hMenuItem;
		if(!hItem)
			hItem = m_TreeTo.GetSelectedItem();
		pResource = m_TreeTo.GetResource(hItem);
		if(pResource)
			pDocument->SelectResource(pResource, NULL, true);
		break;

	default:
		return;
	}
}

void CAssetListView::OnListFromRClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	if(m_ListFrom.GetSelectedCount() < 1)
		return;

	CPoint ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptClient = ptScreen;
	ScreenToClient(&ptClient);

	CMenu Menu;
	Menu.LoadMenu(IDR_LIST);
	CMenu* pPopup = Menu.GetSubMenu(0);
	if(pPopup)
	{
		pPopup->SetDefaultItem(0, TRUE);
		pPopup->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, AfxGetMainWnd());
	}
}

void CAssetListView::OnListToRClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	if(m_ListTo.GetSelectedCount() < 1)
		return;

	CPoint ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptClient = ptScreen;
	ScreenToClient(&ptClient);

	CMenu Menu;
	Menu.LoadMenu(IDR_LIST);
	CMenu* pPopup = Menu.GetSubMenu(0);
	if(pPopup)
	{
		pPopup->SetDefaultItem(0, TRUE);
		pPopup->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, AfxGetMainWnd());
	}
}

bool CAssetListView::PopulateSizeList()
{
	m_SizeList.DeleteAllItems();

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return false;

	CAssetResource* pResource = pDocument->m_pSelected;
	if(!pResource)
		return true;

	{
		CString sSize;
		for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
		{
			int nItem = m_SizeList.InsertItem(nPlatform, GetToolsPlatformName(nPlatform));

			theApp.FormatSize(pResource->m_PlatformSize[nPlatform].m_nThisSize, sSize);
			m_SizeList.SetItemText(nPlatform, eSizeColumn_This, sSize);

			theApp.FormatSize(pResource->m_PlatformSize[nPlatform].m_nAllSize, sSize);
			m_SizeList.SetItemText(nPlatform, eSizeColumn_All, sSize);

			m_SizeList.SetItemData(nItem, nPlatform);
		}
	}

	return true;
}

int CALLBACK CAssetListView::CompareSizes(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	uint32 nPlatform1 = (uint32)lParam1;
	uint32 nPlatform2 = (uint32)lParam2;
	CAssetListView* pThis = (CAssetListView*)lParamSort;
	CAssetViewDoc* pDocument = pThis->GetDocument();

	switch(pThis->m_SortSize.m_nColumn)
	{
	case eSizeColumn_Platform:
		if(pThis->m_SortSize.m_bAscending)
			return LTStrICmp(GetToolsPlatformName(nPlatform1), GetToolsPlatformName(nPlatform2));
		else
			return LTStrICmp(GetToolsPlatformName(nPlatform2), GetToolsPlatformName(nPlatform1));

	case eSizeColumn_This:
		{
			if(!pDocument)
				return 0;

			CAssetResource* pResource = pDocument->m_pSelected;
			if(!pResource)
				return 0;

			int64 nDifference = (int64)(pResource->m_PlatformSize[nPlatform1].m_nThisSize - pResource->m_PlatformSize[nPlatform2].m_nThisSize);
			if(pThis->m_SortSize.m_bAscending)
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

	case eSizeColumn_All:
		{
			if(!pDocument)
				return 0;

			CAssetResource* pResource = pDocument->m_pSelected;
			if(!pResource)
				return 0;

			int64 nDifference = (int64)(pResource->m_PlatformSize[nPlatform1].m_nAllSize - pResource->m_PlatformSize[nPlatform2].m_nAllSize);
			if(pThis->m_SortSize.m_bAscending)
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

	default:
		return 0;
	}
}

void CAssetListView::OnSizeColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMListView = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	*pResult = 0;

	CWaitCursor WaitCursor;

	SSortColumn OldSort = m_SortSize;
	ResetSort(&m_SizeList, &m_SortSize);
	m_SortSize = OldSort;

	//the same column again: the other direction
	if(m_SortSize.m_nColumn == pNMListView->iSubItem)
		m_SortSize.m_bAscending = !m_SortSize.m_bAscending;
	else
		m_SortSize.m_bAscending = true;
	m_SortSize.m_nColumn = pNMListView->iSubItem;

	m_SizeList.SortItems(CompareSizes, (LPARAM)this);

	CHeaderCtrl* pHeader = m_SizeList.GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_SortSize.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_SortSize.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_SortSize.m_nColumn, &Item);
	m_SizeList.SetSelectedColumn(m_SortSize.m_nColumn);
}

void CAssetListView::OnTreeFindOnDisk()
{
#line 296
	LTASSERT(m_pTabCtrl, "Inavlid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	HTREEITEM hItem;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		hItem = m_TreeFrom.m_hMenuItem;
		if(!hItem)
			hItem = m_TreeFrom.GetSelectedItem();
		pResource = m_TreeFrom.GetResource(hItem);
		break;

	case 1:
		hItem = m_TreeTo.m_hMenuItem;
		if(!hItem)
			hItem = m_TreeTo.GetSelectedItem();
		pResource = m_TreeTo.GetResource(hItem);
		break;

	default:
		return;
	}

	if(!pResource || !pDocument->IsResourceDiskFile(pResource))
		return;

	char szPath[512];
	theApp.m_ProjectDir.GetResourcePath(pDocument->GetString(pResource->m_nName), szPath, LTARRAYSIZE(szPath));

	CString sParameters = "/n,/select,\"";
	sParameters += szPath;
	sParameters += "\"";
	ShellExecute(GetSafeHwnd(), NULL, "explorer.exe", sParameters, NULL, SW_SHOWNORMAL);
}

void CAssetListView::OnListSynchronize()
{
#line 342
	LTASSERT(m_pTabCtrl, "Inavlid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		pResource = (CAssetResource*)m_ListFrom.GetItemData(m_ListFrom.GetNextItem(-1, LVNI_SELECTED));
		if(pResource)
			pDocument->SelectResource(pResource, NULL, true);
		break;

	case 1:
		pResource = (CAssetResource*)m_ListTo.GetItemData(m_ListTo.GetNextItem(-1, LVNI_SELECTED));
		if(pResource)
			pDocument->SelectResource(pResource, NULL, true);
		break;

	default:
		return;
	}
}

void CAssetListView::OnListFindOnDisk()
{
#line 374
	LTASSERT(m_pTabCtrl, "Invalid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		pResource = (CAssetResource*)m_ListFrom.GetItemData(m_ListFrom.GetNextItem(-1, LVNI_SELECTED));
		break;

	case 1:
		pResource = (CAssetResource*)m_ListTo.GetItemData(m_ListTo.GetNextItem(-1, LVNI_SELECTED));
		break;

	default:
		return;
	}

	if(!pResource || !pDocument->IsResourceDiskFile(pResource))
		return;

	char szPath[512];
	theApp.m_ProjectDir.GetResourcePath(pDocument->GetString(pResource->m_nName), szPath, LTARRAYSIZE(szPath));

	CString sParameters = "/n,/select,\"";
	sParameters += szPath;
	sParameters += "\"";
	ShellExecute(GetSafeHwnd(), NULL, "explorer.exe", sParameters, NULL, SW_SHOWNORMAL);
}

void CAssetListView::OnListExport()
{
#line 416
	LTASSERT(m_pTabCtrl, "Invalid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	char szFilter[] = "CSV (Comma Delimited) (*.csv)|*.csv|All Files (*.*)|*.*||";
	CFileDialog Dialog(FALSE, "csv", NULL, OFN_EXPLORER | OFN_ENABLESIZING | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, szFilter, this);
	INT_PTR nResult = Dialog.DoModal();
	switch(nResult)
	{
	case IDOK:
		break;

	default:
		return;
	}

	CWaitCursor WaitCursor;

	FILE* pFile = fopen(Dialog.GetPathName(), "wt");
	if(!pFile)
		return;

	CString sHeader = "Name,Type,ShortName,SourceFile,";
	for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
	{
		sHeader += GetToolsPlatformName(nPlatform);
		sHeader += " This,";
		sHeader += GetToolsPlatformName(nPlatform);
		sHeader += " All,";
	}
	sHeader += "Depends On,Used By\n";
	fwrite((LPCTSTR)sHeader, sHeader.GetLength(), 1, pFile);

	CListCtrl* pList = NULL;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		pList = &m_ListFrom;
		break;

	case 1:
		pList = &m_ListTo;
		break;
	}

	if(!pList)
	{
		fclose(pFile);
		return;
	}

	int nItemCount = pList->GetItemCount();
	for(int nItem = 0; nItem < nItemCount; nItem++)
	{
		CAssetResource* pResource = (CAssetResource*)pList->GetItemData(nItem);
		if(!pResource || !pResource->m_bVisible)
			continue;

		CString sLine;
		sLine += pDocument->GetString(pResource->m_nName);
		sLine += ',';
		sLine += pDocument->GetString(pResource->m_nType);
		sLine += ',';
		sLine += pDocument->GetString(pResource->m_nShortName);
		sLine += ',';
		sLine += pDocument->GetString(pResource->m_nSourceFile);
		sLine += ',';

		for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
		{
			CString sSize;
			sSize.Format("%d,%d,", (uint32)pResource->m_PlatformSize[nPlatform].m_nThisSize, (uint32)pResource->m_PlatformSize[nPlatform].m_nAllSize);
			sLine += sSize;
		}

		CString sCount;
		sCount.Format("%d,%d", pResource->m_DependencyFromList.size(), pResource->m_DependencyToList.size());
		sLine += sCount;
		sLine += '\n';

		fwrite((LPCTSTR)sLine, sLine.GetLength(), 1, pFile);
	}

	fclose(pFile);
}

void CAssetListView::OnTreeFromSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	*pResult = 0;

	CAssetResource* pResource = m_TreeFrom.GetResource(pNMTreeView->itemNew.hItem);
	if(pResource)
	{
		m_ListFrom.DeleteAllItems();
		UpdateAssetListFrom(pResource);
		m_SortCurrent = m_SortFrom;
		m_ListFrom.SortItems(CompareResources, (LPARAM)this);
	}
}

void CAssetListView::OnTreeToSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	*pResult = 0;

	CAssetResource* pResource = m_TreeTo.GetResource(pNMTreeView->itemNew.hItem);
	if(pResource)
	{
		m_ListTo.DeleteAllItems();
		UpdateAssetListTo(pResource);
		m_SortCurrent = m_SortTo;
		m_ListTo.SortItems(CompareResources, (LPARAM)this);
	}
}

void CAssetListView::UpdateAssetListFrom(CAssetResource* pResource)
{
#line 543
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return;

	uint32 nDependencyCount = (uint32)pResource->m_DependencyFromList.size();
	for(uint32 nDependency = 0; nDependency < nDependencyCount; nDependency++)
	{
		CAssetDependency* pDependency = pResource->m_DependencyFromList[nDependency];
		if(!pDependency)
			continue;

		uint32 nResourceCount = (uint32)pDependency->m_ResourceList.size();
		for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
		{
			CAssetResource* pListResource = pDependency->m_ResourceList[nResource];
			if(pListResource)
				AddResourceToList(pListResource, pDependency->m_nUseCount, &m_ListFrom);
		}
	}
}

void CAssetListView::UpdateAssetListTo(CAssetResource* pResource)
{
#line 569
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return;

	uint32 nDependencyCount = (uint32)pResource->m_DependencyToList.size();
	for(uint32 nDependency = 0; nDependency < nDependencyCount; nDependency++)
	{
		CAssetDependency* pDependency = pResource->m_DependencyToList[nDependency];
		if(!pDependency)
			continue;

		uint32 nResourceCount = (uint32)pDependency->m_SourceList.size();
		for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
		{
			CAssetResource* pListResource = pDependency->m_SourceList[nResource];
			if(pListResource)
				AddResourceToList(pListResource, pDependency->m_nUseCount, &m_ListTo);
		}
	}
}

void CAssetListView::AddResourceToList(CAssetResource* pResource, uint32 nUseCount, CListCtrl* pList)
{
	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	int nIcon = pDocument->GetIconIndexForResource(pResource);

	CString sName;
	CString sText;

	int nItem;
	if(!pDocument->IsResourceDiskFile(pResource))
	{
		sName = pDocument->GetString(pResource->m_nSourceFile);
		sName += '\\';
		sName += pDocument->GetString(pResource->m_nName);
		sName.Replace('/', '\\');
		nItem = pList->InsertItem(pList->GetItemCount(), sName, nIcon);
	}
	else
	{
		nItem = pList->InsertItem(pList->GetItemCount(), pDocument->GetString(pResource->m_nName), nIcon);
	}

	pList->SetItemData(nItem, (DWORD_PTR)pResource);
	pList->SetItemText(nItem, eColumn_Type, pDocument->GetString(pResource->m_nType));

	//(always the sizes of the source)
	theApp.FormatSize(pResource->m_PlatformSize[eToolsPlatform_Source].m_nThisSize, sText);
	pList->SetItemText(nItem, eColumn_ThisSize, sText);

	theApp.FormatSize(pResource->m_PlatformSize[eToolsPlatform_Source].m_nAllSize, sText);
	pList->SetItemText(nItem, eColumn_AllSize, sText);

	sText.Format("%d", pResource->m_DependencyFromList.size());
	pList->SetItemText(nItem, eColumn_DependsOn, sText);

	sText.Format("%d", pResource->m_DependencyToList.size());
	pList->SetItemText(nItem, eColumn_UsedBy, sText);

	sText.Format("%d", nUseCount);
	pList->SetItemText(nItem, eColumn_UseCount, sText);

	if(!pResource->m_bExists)
		pList->SetItemState(nItem, LVIS_CUT, LVIS_CUT);
}

int CALLBACK CAssetListView::CompareResources(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CAssetResource* pResource1 = (CAssetResource*)lParam1;
	CAssetResource* pResource2 = (CAssetResource*)lParam2;
	CAssetListView* pThis = (CAssetListView*)lParamSort;
	CAssetViewDoc* pDocument = pThis->GetDocument();

	switch(pThis->m_SortCurrent.m_nColumn)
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

			if(pThis->m_SortCurrent.m_bAscending)
				return LTStrICmp(sName1, sName2);
			else
				return LTStrICmp(sName2, sName1);
		}

	case eColumn_Type:
		return pThis->m_SortCurrent.m_bAscending ? LTStrICmp(pDocument->GetString(pResource1->m_nType), pDocument->GetString(pResource2->m_nType)) :
			LTStrICmp(pDocument->GetString(pResource2->m_nType), pDocument->GetString(pResource1->m_nType));

	case eColumn_ThisSize:
		{
			int64 nDifference = (int64)(pResource1->m_PlatformSize[eToolsPlatform_Source].m_nThisSize - pResource2->m_PlatformSize[eToolsPlatform_Source].m_nThisSize);
			if(pThis->m_SortCurrent.m_bAscending)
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
			if(pThis->m_SortCurrent.m_bAscending)
				return (nDifference < 0) ? -1 : ((nDifference > 0) ? 1 : 0);
			else
				return (nDifference > 0) ? -1 : ((nDifference < 0) ? 1 : 0);
		}

	case eColumn_DependsOn:
		if(pThis->m_SortCurrent.m_bAscending)
			return (int)pResource1->m_DependencyFromList.size() - (int)pResource2->m_DependencyFromList.size();
		else
			return (int)pResource2->m_DependencyFromList.size() - (int)pResource1->m_DependencyFromList.size();

	case eColumn_UsedBy:
		if(pThis->m_SortCurrent.m_bAscending)
			return (int)pResource1->m_DependencyToList.size() - (int)pResource2->m_DependencyToList.size();
		else
			return (int)pResource2->m_DependencyToList.size() - (int)pResource1->m_DependencyToList.size();

	default:
		return 0;
	}
}

void CAssetListView::OnListOpen()
{
#line 941
	LTASSERT(m_pTabCtrl, "Inavlid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		pResource = (CAssetResource*)m_ListFrom.GetItemData(m_ListFrom.GetNextItem(-1, LVNI_SELECTED));
		break;

	case 1:
		pResource = (CAssetResource*)m_ListTo.GetItemData(m_ListTo.GetNextItem(-1, LVNI_SELECTED));
		break;

	default:
		return;
	}

	if(!pResource || !pDocument->IsResourceDiskFile(pResource))
		return;

	char szPath[512];
	theApp.m_ProjectDir.GetResourcePath(pDocument->GetString(pResource->m_nName), szPath, LTARRAYSIZE(szPath));
	ShellExecute(GetSafeHwnd(), NULL, szPath, NULL, NULL, SW_SHOWNORMAL);
}

void CAssetListView::OnTreeOpen()
{
#line 979
	LTASSERT(m_pTabCtrl, "Inavlid tab control pointer");
	if(!m_pTabCtrl)
		return;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = NULL;
	HTREEITEM hItem;
	switch(m_pTabCtrl->GetCurSel())
	{
	case 0:
		hItem = m_TreeFrom.m_hMenuItem;
		if(!hItem)
			hItem = m_TreeFrom.GetSelectedItem();
		pResource = m_TreeFrom.GetResource(hItem);
		break;

	case 1:
		hItem = m_TreeTo.m_hMenuItem;
		if(!hItem)
			hItem = m_TreeTo.GetSelectedItem();
		pResource = m_TreeTo.GetResource(hItem);
		break;

	default:
		return;
	}

	if(!pResource || !pDocument->IsResourceDiskFile(pResource))
		return;

	char szPath[512];
	theApp.m_ProjectDir.GetResourcePath(pDocument->GetString(pResource->m_nName), szPath, LTARRAYSIZE(szPath));
	ShellExecute(GetSafeHwnd(), NULL, szPath, NULL, NULL, SW_SHOWNORMAL);
}

bool CAssetListView::PopulatePropertyList()
{
	m_PropertyList.DeleteAllItems();

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return false;

	CAssetResource* pResource = pDocument->m_pSelected;
	if(pResource)
	{
		uint32 nPropertyCount = (uint32)pResource->m_PropertyList.size();
		for(uint32 nProperty = 0; nProperty < nPropertyCount; nProperty++)
		{
			CAssetProperty* pProperty = pResource->m_PropertyList[nProperty];
			if(!pProperty)
				continue;

			LPCTSTR szName = pDocument->GetString(pProperty->m_nName);
			LPCTSTR szType = pDocument->GetString(pProperty->m_nType);
			LPCTSTR szValue = pDocument->GetString(pProperty->m_nValue);

			int nItem = m_PropertyList.InsertItem(nProperty, szName);
			m_PropertyList.SetItemText(nItem, ePropertyColumn_Type, szType);
			m_PropertyList.SetItemText(nItem, ePropertyColumn_Value, szValue);
			m_PropertyList.SetItemData(nItem, (DWORD_PTR)pProperty);
		}
	}

	return true;
}

int CALLBACK CAssetListView::CompareProperties(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CAssetProperty* pProperty1 = (CAssetProperty*)lParam1;
	CAssetProperty* pProperty2 = (CAssetProperty*)lParam2;
	CAssetListView* pThis = (CAssetListView*)lParamSort;
	CAssetViewDoc* pDocument = pThis->GetDocument();
	if(!pDocument)
		return 0;

	switch(pThis->m_SortProperty.m_nColumn)
	{
	case ePropertyColumn_Name:
		if(pThis->m_SortProperty.m_bAscending)
			return LTStrICmp(pDocument->GetString(pProperty1->m_nName), pDocument->GetString(pProperty2->m_nName));
		else
			return LTStrICmp(pDocument->GetString(pProperty2->m_nName), pDocument->GetString(pProperty1->m_nName));

	case ePropertyColumn_Type:
		if(pThis->m_SortProperty.m_bAscending)
			return LTStrICmp(pDocument->GetString(pProperty1->m_nType), pDocument->GetString(pProperty2->m_nType));
		else
			return LTStrICmp(pDocument->GetString(pProperty2->m_nType), pDocument->GetString(pProperty1->m_nType));

	case ePropertyColumn_Value:
		if(pThis->m_SortProperty.m_bAscending)
			return LTStrICmp(pDocument->GetString(pProperty1->m_nValue), pDocument->GetString(pProperty2->m_nValue));
		else
			return LTStrICmp(pDocument->GetString(pProperty2->m_nValue), pDocument->GetString(pProperty1->m_nValue));

	default:
		return 0;
	}
}

void CAssetListView::OnListToColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMListView = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	*pResult = 0;

	CWaitCursor WaitCursor;

	SSortColumn OldSort = m_SortTo;
	ResetSort(&m_ListTo, &m_SortTo);
	m_SortTo = OldSort;

	//the same column again: the other direction
	if(m_SortTo.m_nColumn == pNMListView->iSubItem)
		m_SortTo.m_bAscending = !m_SortTo.m_bAscending;
	else
		m_SortTo.m_bAscending = true;
	m_SortTo.m_nColumn = pNMListView->iSubItem;

	m_SortCurrent = m_SortTo;
	m_ListTo.SortItems(CompareResources, (LPARAM)this);

	CHeaderCtrl* pHeader = m_ListTo.GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_SortTo.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_SortTo.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_SortTo.m_nColumn, &Item);
	m_ListTo.SetSelectedColumn(m_SortTo.m_nColumn);
}

void CAssetListView::OnListFromColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMListView = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	*pResult = 0;

	CWaitCursor WaitCursor;

	SSortColumn OldSort = m_SortFrom;
	ResetSort(&m_ListFrom, &m_SortFrom);
	m_SortFrom = OldSort;

	//the same column again: the other direction
	if(m_SortFrom.m_nColumn == pNMListView->iSubItem)
		m_SortFrom.m_bAscending = !m_SortFrom.m_bAscending;
	else
		m_SortFrom.m_bAscending = true;
	m_SortFrom.m_nColumn = pNMListView->iSubItem;

	m_SortCurrent = m_SortFrom;
	m_ListFrom.SortItems(CompareResources, (LPARAM)this);

	CHeaderCtrl* pHeader = m_ListFrom.GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_SortFrom.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_SortFrom.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_SortFrom.m_nColumn, &Item);
	m_ListFrom.SetSelectedColumn(m_SortFrom.m_nColumn);
}

void CAssetListView::OnListFromItemActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMITEMACTIVATE pNMItem = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	*pResult = 0;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = (CAssetResource*)m_ListFrom.GetItemData(pNMItem->iItem);
	if(pResource)
		pDocument->SelectResource(pResource, NULL, true);
}

void CAssetListView::OnListToItemActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMITEMACTIVATE pNMItem = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	*pResult = 0;

	CAssetViewDoc* pDocument = GetDocument();
	if(!pDocument)
		return;

	CAssetResource* pResource = (CAssetResource*)m_ListTo.GetItemData(pNMItem->iItem);
	if(pResource)
		pDocument->SelectResource(pResource, NULL, true);
}

void CAssetListView::OnPropertyColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMListView = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	*pResult = 0;

	CWaitCursor WaitCursor;

	SSortColumn OldSort = m_SortProperty;
	ResetSort(&m_PropertyList, &m_SortProperty);
	m_SortProperty = OldSort;

	//the same column again: the other direction
	if(m_SortProperty.m_nColumn == pNMListView->iSubItem)
		m_SortProperty.m_bAscending = !m_SortProperty.m_bAscending;
	else
		m_SortProperty.m_bAscending = true;
	m_SortProperty.m_nColumn = pNMListView->iSubItem;

	m_PropertyList.SortItems(CompareProperties, (LPARAM)this);

	CHeaderCtrl* pHeader = m_PropertyList.GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_SortProperty.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_SortProperty.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_SortProperty.m_nColumn, &Item);
	m_PropertyList.SetSelectedColumn(m_SortProperty.m_nColumn);
}
