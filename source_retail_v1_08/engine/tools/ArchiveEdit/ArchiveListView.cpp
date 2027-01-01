//------------------------------------------------------------------
// ArchiveListView.cpp
//
// The files and folders of the current folder. The commands of the menus are in ArchiveListView_Msg.cpp
//------------------------------------------------------------------
#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "ArchiveListView.h"
#include "DataTransfer.h"
#include "MainFrm.h"
#include "MFCUtil.h"
#include "OleArchiveDataSource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// posted by AddDroppedFiles
#define WM_ADD_DROPPED_FILES	(WM_APP + 10)

// the shell asks for the picture that is dragged
static const UINT s_nGetDragImage = RegisterWindowMessage(DI_GETDRAGIMAGE);

// what is shown below the name of a tile
static UINT s_TileColumns[] = { CArchiveListView::COLUMN_TYPE, CArchiveListView::COLUMN_COMPRESSED };

IMPLEMENT_DYNCREATE(CArchiveListView, CListView)

BEGIN_MESSAGE_MAP(CArchiveListView, CListView)
	ON_WM_STYLECHANGED()
	ON_WM_CREATE()
	ON_MESSAGE(WM_APPCOMMAND, OnAppCommand)
	ON_MESSAGE(WM_ARCHIVE_FILE_ADDED, OnArchiveAddFile)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_ADDED, OnArchiveAddFolder)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_CHANGED, OnArchiveSetActiveFolder)
	ON_MESSAGE(WM_ARCHIVE_COMPRESSION_CHANGED, OnArchiveSetCompression)
	ON_MESSAGE(WM_ARCHIVE_FILE_MOVED, OnArchiveMoveFile)
	ON_MESSAGE(WM_ARCHIVE_FILE_COPIED, OnArchiveCopyFile)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_RENAMED, OnArchiveMoveFolder)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_COPIED, OnArchiveCopyFolder)
	ON_MESSAGE(WM_ARCHIVE_FILE_DELETED, OnArchiveDeleteFile)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_DELETED, OnArchiveDeleteFolder)
	ON_MESSAGE(WM_ARCHIVE_CHANGED, OnArchiveChanged)
	ON_MESSAGE(WM_ARCHIVE_FILE_CUT, OnArchiveSelectCutFile)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_CUT, OnArchiveSelectCutFolder)
	ON_MESSAGE(WM_ARCHIVE_FILE_UNCUT, OnArchiveUnselectCutFile)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_UNCUT, OnArchiveUnselectCutFolder)
	ON_MESSAGE(WM_ADD_DROPPED_FILES, OnAddDroppedFiles)
	ON_COMMAND(ID_ITEM_EXTRACT, OnItemExtract)
	ON_UPDATE_COMMAND_UI(ID_ITEM_EXTRACT, OnUpdateItemExtract)
	ON_COMMAND(ID_ITEM_PROPERTIES, OnItemProperties)
	ON_UPDATE_COMMAND_UI(ID_ITEM_PROPERTIES, OnUpdateItemProperties)
	ON_COMMAND(ID_VIEW_REFRESH, OnViewRefresh)
	ON_COMMAND(ID_ITEM_NEW_FOLDER, OnItemNewFolder)
	ON_COMMAND(ID_ITEM_OPEN, OnItemOpen)
	ON_UPDATE_COMMAND_UI(ID_ITEM_OPEN, OnUpdateItemOpen)
	ON_COMMAND(ID_ITEM_SELECT_ALL, OnItemSelectAll)
	ON_UPDATE_COMMAND_UI(ID_ITEM_SELECT_ALL, OnUpdateItemSelectAll)
	ON_COMMAND(ID_ITEM_RENAME, OnItemRename)
	ON_UPDATE_COMMAND_UI(ID_ITEM_RENAME, OnUpdateItemRename)
	ON_COMMAND(ID_ITEM_DELETE, OnItemDelete)
	ON_UPDATE_COMMAND_UI(ID_ITEM_DELETE, OnUpdateItemDelete)
	ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
	ON_UPDATE_COMMAND_UI(ID_EDIT_COPY, OnUpdateEditCopy)
	ON_COMMAND(ID_EDIT_CUT, OnEditCut)
	ON_UPDATE_COMMAND_UI(ID_EDIT_CUT, OnUpdateEditCut)
	ON_COMMAND(ID_EDIT_PASTE, OnEditPaste)
	ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE, OnUpdateEditPaste)
	ON_NOTIFY_REFLECT(LVN_ITEMACTIVATE, OnItemActivate)
	ON_NOTIFY_REFLECT(LVN_DELETEITEM, OnDeleteItem)
	ON_NOTIFY_REFLECT(LVN_COLUMNCLICK, OnColumnClick)
	ON_WM_RBUTTONDOWN()
	ON_NOTIFY_REFLECT(LVN_BEGINDRAG, OnBeginDrag)
	ON_NOTIFY_REFLECT(LVN_BEGINRDRAG, OnBeginRDrag)
	ON_REGISTERED_MESSAGE(s_nGetDragImage, OnGetDragImage)
	ON_WM_TIMER()
	ON_NOTIFY_REFLECT(LVN_ITEMCHANGING, OnItemChanging)
	ON_NOTIFY_REFLECT(LVN_ITEMCHANGED, OnItemChanged)
	ON_NOTIFY_REFLECT(NM_SETFOCUS, OnItemChanged)
	ON_NOTIFY_REFLECT(LVN_BEGINLABELEDIT, OnBeginLabelEdit)
	ON_NOTIFY_REFLECT(LVN_ENDLABELEDIT, OnEndLabelEdit)
	ON_COMMAND(ID_VIEW_UP, OnViewUp)
	ON_UPDATE_COMMAND_UI(ID_VIEW_UP, OnUpdateViewUp)
	ON_COMMAND(ID_VIEW_BACK, OnViewBack)
	ON_UPDATE_COMMAND_UI(ID_VIEW_BACK, OnUpdateViewBack)
	ON_COMMAND(ID_VIEW_FORWARD, OnViewForward)
	ON_UPDATE_COMMAND_UI(ID_VIEW_FORWARD, OnUpdateViewForward)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

DWORD GetDllVersion(LPCTSTR pszDll)
{
	DWORD dwVersion = 0;
	HMODULE hDll = LoadLibrary(pszDll);
	if(hDll)
	{
		DLLGETVERSIONPROC pfnGetVersion = (DLLGETVERSIONPROC)GetProcAddress(hDll, "DllGetVersion");
		if(pfnGetVersion)
		{
			DLLVERSIONINFO Info;
			ZeroMemory(&Info, sizeof(Info));
			Info.cbSize = sizeof(Info);
			HRESULT hResult = pfnGetVersion(&Info);
			if(SUCCEEDED(hResult))
				dwVersion = MAKELONG(Info.dwMinorVersion, Info.dwMajorVersion);
		}
		FreeLibrary(hDll);
	}
	return dwVersion;
}

// nAmount is 0 to 255
COLORREF DarkenColor(int nAmount, COLORREF Color)
{
	int nRed = MulDiv(GetRValue(Color), 255 - nAmount, 255);
	int nGreen = MulDiv(GetGValue(Color), 255 - nAmount, 255);
	int nBlue = MulDiv(GetBValue(Color), 255 - nAmount, 255);
	return RGB(nRed, nGreen, nBlue);
}

COLORREF LightenColor(int nAmount, COLORREF Color)
{
	int nRed = GetRValue(Color) + MulDiv(255 - GetRValue(Color), nAmount, 255);
	int nGreen = GetGValue(Color) + MulDiv(255 - GetGValue(Color), nAmount, 255);
	int nBlue = GetBValue(Color) + MulDiv(255 - GetBValue(Color), nAmount, 255);
	return RGB(nRed, nGreen, nBlue);
}

// whole numbers, unlike those of CArchiveEditApp::FormatSize
static void FormatSize(uint64 nSize, CString& sSize)
{
	if(nSize >= ((uint64)100 << 40))
		sSize.Format(_T("%I64d TB"), nSize >> 40);
	else if(nSize >= ((uint64)100 << 30))
		sSize.Format(_T("%I64d GB"), nSize >> 30);
	else if(nSize >= ((uint64)100 << 20))
		sSize.Format(_T("%I64d MB"), nSize >> 20);
	else if(nSize >= 1024)
		sSize.Format(_T("%I64d KB"), nSize >> 10);
	else
		sSize.Format(_T("%I64d B"), nSize);

	int nDigits = 0;
	for(int nChar = sSize.GetLength() - 1; nChar >= 0; --nChar)
	{
		if(_istdigit(sSize.LockBuffer()[nChar]))
			++nDigits;
		sSize.UnlockBuffer();

		if(nDigits == 4)
		{
			sSize.Insert(nChar + 1, _T(','));
			nDigits = 0;
		}
	}
}

CArchiveListView::CArchiveListView() :
	m_DropSource(this)
{
	m_bComCtl6 = GetDllVersion(_T("comctl32.dll")) >= MAKELONG(0, 6);
	m_bContextMenu = false;
	m_bRightDrag = false;
	m_bFilling = false;
	m_nInProcInfo = RegisterClipboardFormat(_T("ArchiveEditInProcInfo"));
	m_nInProcData = RegisterClipboardFormat(_T("ArchiveEditInProcData"));
	CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC_SERVER, IID_IDropTargetHelper, (void**)&m_pDropTargetHelper);
}

CArchiveListView::~CArchiveListView()
{
}

BOOL CArchiveListView::PreCreateWindow(CREATESTRUCT& cs)
{
	return CListView::PreCreateWindow(cs);
}

void CArchiveListView::OnStyleChanged(int nStyleType, LPSTYLESTRUCT lpStyleStruct)
{
	CListView::OnStyleChanged(nStyleType, lpStyleStruct);
}

int CArchiveListView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if(CListView::OnCreate(lpCreateStruct) == -1)
		return -1;

	CListCtrl& List = GetListCtrl();
	List.SetExtendedStyle(LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP | LVS_EX_HEADERDRAGDROP);
	ModifyStyle(0, WS_CLIPSIBLINGS | LVS_REPORT | LVS_SHAREIMAGELISTS | LVS_SHOWSELALWAYS | LVS_AUTOARRANGE | LVS_EDITLABELS, SWP_FRAMECHANGED);

	SHFILEINFO Info;
	HIMAGELIST hSmall = (HIMAGELIST)SHGetFileInfo(_T("C:\\"), 0, &Info, sizeof(Info), SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
	HIMAGELIST hLarge = (HIMAGELIST)SHGetFileInfo(_T("C:\\"), 0, &Info, sizeof(Info), SHGFI_SYSICONINDEX | SHGFI_LARGEICON);
	ListView_SetImageList(GetSafeHwnd(), hSmall, LVSIL_SMALL);
	ListView_SetImageList(GetSafeHwnd(), hLarge, LVSIL_NORMAL);

	List.InsertColumn(COLUMN_NAME, _T("Name"), LVCFMT_LEFT, 200);
	List.InsertColumn(COLUMN_TYPE, _T("Type"), LVCFMT_LEFT, 140);
	List.InsertColumn(COLUMN_UNCOMPRESSED, _T("Uncompressed"), LVCFMT_RIGHT, 100);
	List.InsertColumn(COLUMN_COMPRESSED, _T("Compressed"), LVCFMT_RIGHT, 100);
	List.InsertColumn(COLUMN_RATIO, _T("Ratio"), LVCFMT_RIGHT, 50);
	List.InsertColumn(COLUMN_LEVEL, _T("Level"), LVCFMT_RIGHT, 50);
	List.SetBkColor(GetSysColor(COLOR_WINDOW));

	m_ItemMenu.LoadMenu(IDR_LIST_ITEM);
	m_ListMenu.LoadMenu(IDR_LIST);
	m_ItemMenu.SetDefaultItem(ID_ITEM_OPEN);

	m_DropTarget.Register(this);

	if(m_bComCtl6)
	{
		LVTILEVIEWINFO TileInfo;
		TileInfo.cbSize = sizeof(TileInfo);
		TileInfo.dwMask = LVTVIM_COLUMNS;
		TileInfo.dwFlags = LVTVIF_AUTOSIZE;
		TileInfo.cLines = 2;
		::SendMessage(m_hWnd, LVM_SETTILEVIEWINFO, 0, (LPARAM)&TileInfo);
		SetWatermark();
	}

	LoadViewMode();
	return 0;
}

void CArchiveListView::OnInitialUpdate()
{
	CListView::OnInitialUpdate();
	FillList(false);
}

void CArchiveListView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
	switch(lHint)
	{
	case 1:
		FillList(false);
		break;

	case 2:
		AddFile((LPCTSTR)pHint);
		break;

	case 3:
		{
			CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
			if(pFrame)
			{
				pFrame->m_wndStatusBar.SetPaneText(0, m_sItems);
				pFrame->m_wndStatusBar.SetPaneText(1, m_sSize);
				pFrame->m_wndStatusBar.SetPaneText(2, m_sPackedSize);
			}
		}
		break;
	}
}

void CArchiveListView::OnDestroy()
{
	SaveViewMode();
	CListView::OnDestroy();
}

void CArchiveListView::OnTimer(UINT nIDEvent)
{
	CListView::OnTimer(nIDEvent);
}

LRESULT CArchiveListView::OnAppCommand(WPARAM wParam, LPARAM lParam)
{
	switch(GET_APPCOMMAND_LPARAM(lParam))
	{
	case APPCOMMAND_BROWSER_BACKWARD:
		if(GetArchiveDoc())
			GetArchiveDoc()->GoBack();
		break;

	case APPCOMMAND_BROWSER_FORWARD:
		if(GetArchiveDoc())
			GetArchiveDoc()->GoForward();
		break;

	case APPCOMMAND_BROWSER_REFRESH:
		FillList(false);
		break;
	}
	return 0;
}

void CArchiveListView::SetWatermark()
{
	HBITMAP hBitmap = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDB_WATERMARK), IMAGE_BITMAP, 0, 0, LR_DEFAULTCOLOR);
	m_Watermark.SetBitmap(hBitmap);
	DeleteObject(hBitmap);

	// a little darker than the background, or lighter if that is black
	COLORREF Color = DarkenColor(5, GetSysColor(COLOR_WINDOW));
	if(Color == GetSysColor(COLOR_WINDOW))
		Color = LightenColor(10, GetSysColor(COLOR_WINDOW));
	m_Watermark.ReplaceColor(RGB(0, 0, 0), Color);
	m_Watermark.ReplaceColor(RGB(255, 255, 255), GetSysColor(COLOR_WINDOW));

	hBitmap = m_Watermark.DetachBitmap();
	LVBKIMAGE Image = { 0 };
	Image.ulFlags = LVBKIF_TYPE_WATERMARK;
	Image.hbm = hBitmap;
	SendMessage(LVM_SETBKIMAGE, 0, (LPARAM)&Image);
}

void CArchiveListView::LoadViewMode()
{
	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(pHeader)
	{
		BYTE* pOrder = NULL;
		UINT nBytes = 0;
		theApp.GetProfileBinary(_T("ListView"), _T("ColumnOrder"), &pOrder, &nBytes);
		if(pOrder)
		{
			pHeader->SetOrderArray(nBytes / sizeof(int), (int*)pOrder);
			delete [] pOrder;
		}

		int nWidths[NUM_COLUMNS] = { 200, 140, 100, 100, 50, 50 };
		CString sEntry;
		for(uint32 nColumn = 0; nColumn < pHeader->GetItemCount(); ++nColumn)
		{
			sEntry.Format(_T("ColumnWidth%d"), nColumn);
			GetListCtrl().SetColumnWidth(nColumn, theApp.GetProfileInt(_T("ListView"), sEntry, nColumn < NUM_COLUMNS ? nWidths[nColumn] : 100));
		}
	}

	int nMode = theApp.GetProfileInt(_T("ListView"), _T("ViewMode"), LV_VIEW_DETAILS);
	if(nMode < LV_VIEW_ICON || nMode > LV_VIEW_MAX)
		nMode = LV_VIEW_DETAILS;
	if(m_bComCtl6)
		SendMessage(LVM_SETVIEW, nMode);
	else
	{
		if(nMode == LV_VIEW_TILE)
			nMode = LV_VIEW_DETAILS;
		ModifyStyle(LVS_TYPEMASK, nMode);
	}
}

void CArchiveListView::SaveViewMode()
{
	int nMode = GetViewMode();
	theApp.WriteProfileInt(_T("ListView"), _T("ViewMode"), nMode);

	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(pHeader && nMode == LV_VIEW_DETAILS)
	{
		int* pOrder = new int[pHeader->GetItemCount()];
		if(pOrder)
		{
			pHeader->GetOrderArray(pOrder, pHeader->GetItemCount());
			theApp.WriteProfileBinary(_T("ListView"), _T("ColumnOrder"), (BYTE*)pOrder, pHeader->GetItemCount() * sizeof(int));
			delete [] pOrder;
		}

		CString sEntry;
		for(uint32 nColumn = 0; nColumn < pHeader->GetItemCount(); ++nColumn)
		{
			sEntry.Format(_T("ColumnWidth%d"), nColumn);
			theApp.WriteProfileInt(_T("ListView"), sEntry, GetListCtrl().GetColumnWidth(nColumn));
		}
	}
}

void CArchiveListView::UpdateStatusBar()
{
	if(m_bFilling)
		return;

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	if(!pFrame)
		return;

	uint32 nFiles = 0;
	uint32 nFolders = 0;
	uint64 nSize = 0;
	uint64 nPackedSize = 0;
	uint32 nSelected = GetListCtrl().GetSelectedCount();
	if(nSelected)
	{
		int nItem = -1;
		for(uint32 nSelection = 0; nSelection < nSelected; ++nSelection)
		{
			nItem = GetListCtrl().GetNextItem(nItem, LVNI_SELECTED);
			if(nItem == -1)
				break;

			SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
			if(!pItem)
				continue;

			switch(pItem->m_eType)
			{
			case SListItem::TYPE_FILE:
				++nFiles;
				nSize += pItem->m_nSize;
				nPackedSize += pItem->m_nPackedSize;
				break;

			case SListItem::TYPE_FOLDER:
				++nFolders;
				break;
			}
		}
		m_sItems.Format(_T("%d Files, %d Folders selected"), nFiles, nFolders);
		pFrame->m_wndStatusBar.SetPaneText(0, m_sItems);
	}
	else
	{
		uint32 nItems = GetListCtrl().GetItemCount();
		for(uint32 nItem = 0; nItem < nItems; ++nItem)
		{
			SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
			if(!pItem)
				continue;

			switch(pItem->m_eType)
			{
			case SListItem::TYPE_FILE:
				++nFiles;
				nSize += pItem->m_nSize;
				nPackedSize += pItem->m_nPackedSize;
				break;

			case SListItem::TYPE_FOLDER:
				++nFolders;
				break;
			}
		}
		m_sItems.Format(_T("%d Files, %d Folders"), nFiles, nFolders);
		pFrame->m_wndStatusBar.SetPaneText(0, m_sItems);
	}

	theApp.FormatSize(nSize, m_sSize);
	pFrame->m_wndStatusBar.SetPaneText(1, m_sSize);
	theApp.FormatSize(nPackedSize, m_sPackedSize);
	pFrame->m_wndStatusBar.SetPaneText(2, m_sPackedSize);
}

void CArchiveListView::ClearSortArrow()
{
	if(!GetListCtrl().GetHeaderCtrl())
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	GetListCtrl().GetHeaderCtrl()->GetItem(m_Sort.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	GetListCtrl().GetHeaderCtrl()->SetItem(m_Sort.m_nColumn, &Item);
	SendMessage(LVM_SETSELECTEDCOLUMN, -1);
	m_Sort.m_nColumn = -1;
	Invalidate();
}

int CALLBACK CArchiveListView::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	SListItem* pItem1 = (SListItem*)lParam1;
	SListItem* pItem2 = (SListItem*)lParam2;
	CArchiveListView* pThis = (CArchiveListView*)lParamSort;

	if(pItem1->m_eType != pItem2->m_eType)
	{
		if(pItem1->m_eType == SListItem::TYPE_FOLDER)
			return pThis->m_Sort.m_bAscending ? -1 : 1;
		else
			return pThis->m_Sort.m_bAscending ? 1 : -1;
	}

	switch(pThis->m_Sort.m_nColumn)
	{
	case COLUMN_NAME:
		if(pThis->m_Sort.m_bAscending)
		{
			LPCTSTR psz1 = pItem1->m_sName;
			LPCTSTR psz2 = pItem2->m_sName;
			return LTStrICmp(psz1, psz2);
		}
		else
		{
			LPCTSTR psz1 = pItem2->m_sName;
			LPCTSTR psz2 = pItem1->m_sName;
			return LTStrICmp(psz1, psz2);
		}

	case COLUMN_TYPE:
		if(pThis->m_Sort.m_bAscending)
		{
			LPCTSTR psz1 = pItem1->m_sType;
			LPCTSTR psz2 = pItem2->m_sType;
			return LTStrICmp(psz1, psz2);
		}
		else
		{
			LPCTSTR psz1 = pItem2->m_sType;
			LPCTSTR psz2 = pItem1->m_sType;
			return LTStrICmp(psz1, psz2);
		}

	case COLUMN_UNCOMPRESSED:
		if(pThis->m_Sort.m_bAscending)
			return (int)(pItem1->m_nSize - pItem2->m_nSize);
		else
			return (int)(pItem2->m_nSize - pItem1->m_nSize);

	case COLUMN_COMPRESSED:
		if(pThis->m_Sort.m_bAscending)
			return (int)(pItem1->m_nPackedSize - pItem2->m_nPackedSize);
		else
			return (int)(pItem2->m_nPackedSize - pItem1->m_nPackedSize);

	case COLUMN_RATIO:
		if(pThis->m_Sort.m_bAscending)
			return pItem1->m_nRatio - pItem2->m_nRatio;
		else
			return pItem2->m_nRatio - pItem1->m_nRatio;

	case COLUMN_LEVEL:
		if(pThis->m_Sort.m_bAscending)
			return pItem1->m_nCompression - pItem2->m_nCompression;
		else
			return pItem2->m_nCompression - pItem1->m_nCompression;
	}
	return 0;
}

void CArchiveListView::SetTileColumns(int nItem)
{
	if(!m_bComCtl6)
		return;
	if(nItem == -1)
		return;

	LVTILEINFO Info;
	Info.cbSize = sizeof(Info);
	Info.iItem = nItem;
	Info.cColumns = 2;
	Info.puColumns = s_TileColumns;
	SendMessage(LVM_SETTILEINFO, 0, (LPARAM)&Info);
}

void CArchiveListView::AddFolderCallback(const char* pszName, bool bCut, void* pUser)
{
	CArchiveListView* pThis = (CArchiveListView*)pUser;
	if(!pThis)
		return;

	MPA2W sName(pszName);
	SHFILEINFO Info = { 0 };
	SHGetFileInfo(sName, FILE_ATTRIBUTE_DIRECTORY, &Info, sizeof(Info), SHGFI_SYSICONINDEX | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);

	CListCtrl& List = pThis->GetListCtrl();
	int nItem = List.InsertItem(List.GetItemCount(), sName, Info.iIcon);
	if(nItem != -1)
	{
		List.SetItemData(nItem, (DWORD_PTR)new SListItem(SListItem::TYPE_FOLDER, sName, Info.szTypeName, 0, 0, 0, 0));
		List.SetItemText(nItem, COLUMN_TYPE, Info.szTypeName);
		List.SetItemState(nItem, bCut ? LVIS_CUT : 0, LVIS_CUT);
		pThis->SetTileColumns(nItem);
	}
}

void CArchiveListView::AddFileCallback(const char* pszName, uint64 nPackedSize, uint64 nSize, int nCompression, bool bCut, void* pUser)
{
	CArchiveListView* pThis = (CArchiveListView*)pUser;
	if(!pThis)
		return;

	MPA2W sName(pszName);
	SHFILEINFO Info = { 0 };
	SHGetFileInfo(sName, FILE_ATTRIBUTE_NORMAL, &Info, sizeof(Info), SHGFI_SYSICONINDEX | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);

	CListCtrl& List = pThis->GetListCtrl();
	int nItem = List.InsertItem(List.GetItemCount(), sName, Info.iIcon);
	if(nItem != -1)
	{
		List.SetItemText(nItem, COLUMN_TYPE, Info.szTypeName);

		CString sText;
		if((nPackedSize == 0) && (0 != nSize))
			List.SetItemText(nItem, COLUMN_COMPRESSED, _T("?"));
		else
		{
			FormatSize(nPackedSize, sText);
			List.SetItemText(nItem, COLUMN_COMPRESSED, sText);
		}
		FormatSize(nSize, sText);
		List.SetItemText(nItem, COLUMN_UNCOMPRESSED, sText);

		int nRatio = 0;
		if(nSize == 0)
		{
			List.SetItemText(nItem, COLUMN_RATIO, nPackedSize ? _T("-oo%") : _T("0%"));
			if(nPackedSize)
				nRatio = INT_MIN / 2;
		}
		else if(nPackedSize == 0)
		{
			List.SetItemText(nItem, COLUMN_RATIO, _T("?"));
		}
		else
		{
			nRatio = (int)((int64)(100 * (nSize - nPackedSize)) / (int64)nSize);
			sText.Format(_T("%d%%"), nRatio);
			List.SetItemText(nItem, COLUMN_RATIO, sText);
		}

		sText.Format(_T("%d"), nCompression);
		List.SetItemText(nItem, COLUMN_LEVEL, sText);

		List.SetItemData(nItem, (DWORD_PTR)new SListItem(SListItem::TYPE_FILE, sName, Info.szTypeName, nSize, nPackedSize, nCompression, nRatio));
		List.SetItemState(nItem, bCut ? LVIS_CUT : 0, LVIS_CUT);
		pThis->SetTileColumns(nItem);
	}
}

void CArchiveListView::FillList(bool bKeepSort)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	SetRedraw(FALSE);
	CWaitCursor Wait;
	m_bFilling = true;
	GetListCtrl().DeleteAllItems();

	pDoc->EnumerateFoldersInActiveFolder(AddFolderCallback, this);
	pDoc->EnumerateFilesInActiveFolder(AddFileCallback, this);

	if(GetListCtrl().GetItemCount())
	{
		if(bKeepSort && m_Sort.m_nColumn != -1)
			GetListCtrl().SortItems(CompareItems, (LPARAM)this);
		else
		{
			ClearSortArrow();
			m_Sort.m_bAscending = true;
			m_Sort.m_nColumn = COLUMN_NAME;

			CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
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
			SendMessage(LVM_SETSELECTEDCOLUMN, m_Sort.m_nColumn);
		}
	}
	else
		ClearSortArrow();

	SetRedraw(TRUE);
	Invalidate();
	m_bFilling = false;
	UpdateStatusBar();
}

void CArchiveListView::AddFolder(LPCTSTR pszName)
{
	SHFILEINFO Info = { 0 };
	SHGetFileInfo(pszName, FILE_ATTRIBUTE_DIRECTORY, &Info, sizeof(Info), SHGFI_SYSICONINDEX | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);

	CListCtrl& List = GetListCtrl();
	int nItem = List.InsertItem(List.GetItemCount(), pszName, Info.iIcon);
	if(nItem != -1)
	{
		List.SetItemData(nItem, (DWORD_PTR)new SListItem(SListItem::TYPE_FOLDER, pszName, Info.szTypeName, 0, 0, 0, 0));
		List.SetItemText(nItem, COLUMN_TYPE, Info.szTypeName);
		SetTileColumns(nItem);
	}
	ClearSortArrow();
}

void CArchiveListView::AddFile(LPCTSTR pszFile)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	if(!pDoc->GetArchiveTree())
		return;

	std::vector<std::wstring> Parts;
	TokenizeString(pszFile, Parts, _T("\\/"));
	LPCTSTR pszName = Parts[Parts.size() - 1].c_str();

	SHFILEINFO Info = { 0 };
	SHGetFileInfo(pszName, FILE_ATTRIBUTE_NORMAL, &Info, sizeof(Info), SHGFI_SYSICONINDEX | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);

	CListCtrl& List = GetListCtrl();
	int nItem = List.InsertItem(List.GetItemCount(), pszName, Info.iIcon);
	if(nItem != -1)
	{
		List.SetItemText(nItem, COLUMN_TYPE, Info.szTypeName);

		CString sText;
		uint32 nHigh;
		uint32 nLow;
		uint64 nSize = 0;
		HRESULT hResult = pDoc->GetArchiveTree()->GetUncompressedFileSize(CComBSTR(pszFile), &nHigh, &nLow);
		if(SUCCEEDED(hResult))
			nSize = ((uint64)nHigh << 32) | nLow;
		uint64 nPackedSize = 0;
		hResult = pDoc->GetArchiveTree()->GetCompressedFileSize(CComBSTR(pszFile), &nHigh, &nLow);
		if(SUCCEEDED(hResult))
			nPackedSize = ((uint64)nHigh << 32) | nLow;
		int nCompression = 0;
		pDoc->GetArchiveTree()->GetCompression(CComBSTR(pszFile), &nCompression);

		if((nPackedSize == 0) && (0 != nSize))
			List.SetItemText(nItem, COLUMN_COMPRESSED, _T("?"));
		else
		{
			FormatSize(nPackedSize, sText);
			List.SetItemText(nItem, COLUMN_COMPRESSED, sText);
		}
		FormatSize(nSize, sText);
		List.SetItemText(nItem, COLUMN_UNCOMPRESSED, sText);

		int nRatio = 0;
		if(nSize == 0)
		{
			List.SetItemText(nItem, COLUMN_RATIO, nPackedSize ? _T("-oo%") : _T("0%"));
			if(nPackedSize)
				nRatio = INT_MIN / 2;
		}
		else if(nPackedSize == 0)
		{
			List.SetItemText(nItem, COLUMN_RATIO, _T("?"));
		}
		else
		{
			nRatio = (int)((int64)(100 * (nSize - nPackedSize)) / (int64)nSize);
			sText.Format(_T("%d%%"), nRatio);
			List.SetItemText(nItem, COLUMN_RATIO, sText);
		}

		sText.Format(_T("%d"), nCompression);
		List.SetItemText(nItem, COLUMN_LEVEL, sText);

		List.SetItemData(nItem, (DWORD_PTR)new SListItem(SListItem::TYPE_FILE, pszName, Info.szTypeName, nSize, nPackedSize, nCompression, nRatio));
		SetTileColumns(nItem);
	}
	ClearSortArrow();
}

void CArchiveListView::OnItemActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMITEMACTIVATE* pActivate = (NMITEMACTIVATE*)pNMHDR;
	*pResult = 0;

	SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(pActivate->iItem);
	if(!pItem)
		return;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	switch(pItem->m_eType)
	{
	case SListItem::TYPE_FILE:
		{
			CString sName = GetListCtrl().GetItemText(pActivate->iItem, COLUMN_NAME);
			pDoc->ExecuteFileInActiveFolder(sName);
		}
		break;

	case SListItem::TYPE_FOLDER:
		{
			LPCTSTR szFolder = pDoc->GetActiveFolder();
			CString sFolder(szFolder);
			CString sName = GetListCtrl().GetItemText(pActivate->iItem, COLUMN_NAME);
			sFolder += (LPCTSTR)sName;
			pDoc->SetFolder(sFolder);
		}
		break;
	}
}

void CArchiveListView::OnDeleteItem(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLISTVIEW* pListView = (NMLISTVIEW*)pNMHDR;
	*pResult = 0;
	delete (SListItem*)pListView->lParam;
}

void CArchiveListView::OnColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLISTVIEW* pListView = (NMLISTVIEW*)pNMHDR;
	*pResult = 0;

	SSort Sort = m_Sort;
	ClearSortArrow();
	m_Sort = Sort;

	if(m_Sort.m_nColumn == pListView->iSubItem)
		m_Sort.m_bAscending = !m_Sort.m_bAscending;
	else
		m_Sort.m_bAscending = true;
	m_Sort.m_nColumn = pListView->iSubItem;
	GetListCtrl().SortItems(CompareItems, (LPARAM)this);

	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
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
	SendMessage(LVM_SETSELECTEDCOLUMN, m_Sort.m_nColumn);
}

void CArchiveListView::OnItemChanging(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
}

void CArchiveListView::OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	UpdateStatusBar();
}

void CArchiveListView::OnBeginLabelEdit(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	if(pFrame)
		pFrame->m_bAccelerators = false;
}

void CArchiveListView::OnEndLabelEdit(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLVDISPINFO* pInfo = (NMLVDISPINFO*)pNMHDR;
	*pResult = 0;

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	if(pFrame)
		pFrame->m_bAccelerators = true;

	if(!pInfo)
		return;
	if(!pInfo->item.pszText)
		return;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	IArchiveTree* pArchiveTree = pDoc->GetArchiveTree();
	if(!pArchiveTree)
		return;
	SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(pInfo->item.iItem);
	if(!pItem)
		return;

	switch(pItem->m_eType)
	{
	case SListItem::TYPE_FILE:
		{
			CString sName = GetListCtrl().GetItemText(pInfo->item.iItem, COLUMN_NAME);
			CString sFile(pDoc->GetActiveFolder());
			sFile += (LPCTSTR)sName;
			CString sNewFile(pDoc->GetActiveFolder());
			LPCTSTR szText = pInfo->item.pszText;
			sNewFile += szText;
			HRESULT hResult;
			hResult = pArchiveTree->FileExists(CComBSTR(sNewFile));
			if(SUCCEEDED(hResult))
			{
				CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, IDS_RENAME_FILE_TITLE, IDS_RENAME_FILE, (LPCTSTR)sNewFile);
				PostMessage(LVM_EDITLABEL, pInfo->item.iItem);
				break;
			}
			*pResult = pDoc->MoveFile(sFile, sNewFile);
		}
		break;

	case SListItem::TYPE_FOLDER:
		{
			CString sName = GetListCtrl().GetItemText(pInfo->item.iItem, COLUMN_NAME);
			CString sFolder(pDoc->GetActiveFolder());
			sFolder += (LPCTSTR)sName;
			CString sNewFolder(pDoc->GetActiveFolder());
			LPCTSTR szText = pInfo->item.pszText;
			sNewFolder += szText;
			HRESULT hResult;
			hResult = pArchiveTree->FolderExists(CComBSTR(sNewFolder));
			if(SUCCEEDED(hResult))
			{
				CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, IDS_RENAME_FOLDER_TITLE, IDS_RENAME_FOLDER, (LPCTSTR)sNewFolder);
				PostMessage(LVM_EDITLABEL, pInfo->item.iItem);
				break;
			}
			*pResult = pDoc->MoveFolder(sFolder, sNewFolder);
		}
		break;
	}
}

void CArchiveListView::OnRButtonDown(UINT nFlags, CPoint point)
{
	if(m_bContextMenu)
	{
		CListView::OnRButtonDown(nFlags, point);
		return;
	}

	// returns when the button is released, a drag is done by then
	CListView::OnRButtonDown(nFlags, point);
	if(m_bRightDrag)
	{
		m_bRightDrag = false;
		return;
	}
	ShowContextMenu();
}

bool CArchiveListView::ShowContextMenu()
{
	CPoint ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptClient(ptScreen);
	ScreenToClient(&ptClient);

	CMenu* pMenu;
	UINT nFlags = 0;
	GetListCtrl().HitTest(ptClient, &nFlags);
	if(nFlags & LVHT_NOWHERE)
		pMenu = m_ListMenu.GetSubMenu(0);
	else
	{
		pMenu = m_ItemMenu.GetSubMenu(0);
		pMenu->SetDefaultItem(ID_ITEM_OPEN);
	}

	m_bContextMenu = true;
	pMenu->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, GetParentFrame());
	m_bContextMenu = false;
	return true;
}

LRESULT CArchiveListView::OnArchiveAddFile(WPARAM wParam, LPARAM lParam)
{
	SArchiveFileInfo* pFile = (SArchiveFileInfo*)wParam;
	if(!pFile)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;
	if(!pDoc->IsInCurrentFolder(pFile->m_pszFile))
		return 0;

	CString sFile(pFile->m_pszFile);
	if(!pDoc->RemoveCurrentFolder(sFile))
		return 0;

	LPCTSTR pszName = sFile;
	SHFILEINFO Info = { 0 };
	SHGetFileInfo(pszName, FILE_ATTRIBUTE_NORMAL, &Info, sizeof(Info), SHGFI_SYSICONINDEX | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);

	CListCtrl& List = GetListCtrl();
	int nItem = List.InsertItem(List.GetItemCount(), pszName, Info.iIcon);
	if(nItem != -1)
	{
		List.SetItemText(nItem, COLUMN_TYPE, Info.szTypeName);

		CString sText;
		if((pFile->m_nPackedSize == 0) && (0 != pFile->m_nSize))
			List.SetItemText(nItem, COLUMN_COMPRESSED, _T("?"));
		else
		{
			FormatSize(pFile->m_nPackedSize, sText);
			List.SetItemText(nItem, COLUMN_COMPRESSED, sText);
		}
		FormatSize(pFile->m_nSize, sText);
		List.SetItemText(nItem, COLUMN_UNCOMPRESSED, sText);

		int nRatio = 0;
		if(pFile->m_nSize == 0)
		{
			List.SetItemText(nItem, COLUMN_RATIO, pFile->m_nPackedSize ? _T("-oo%") : _T("0%"));
			if(pFile->m_nPackedSize)
				nRatio = INT_MIN / 2;
		}
		else if(pFile->m_nPackedSize == 0)
		{
			List.SetItemText(nItem, COLUMN_RATIO, _T("?"));
		}
		else
		{
			nRatio = (int)((100 * ((int64)pFile->m_nSize - (int64)pFile->m_nPackedSize)) / (int64)pFile->m_nSize);
			sText.Format(_T("%d%%"), nRatio);
			List.SetItemText(nItem, COLUMN_RATIO, sText);
		}

		sText.Format(_T("%d"), pFile->m_nCompression);
		List.SetItemText(nItem, COLUMN_LEVEL, sText);

		List.SetItemData(nItem, (DWORD_PTR)new SListItem(SListItem::TYPE_FILE, pszName, Info.szTypeName, pFile->m_nSize, pFile->m_nPackedSize, pFile->m_nCompression, nRatio));
		SetTileColumns(nItem);
	}
	ClearSortArrow();
	return 0;
}

LRESULT CArchiveListView::OnArchiveAddFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;
	if(!pDoc->IsInCurrentFolder(pszFolder))
		return 0;

	CString sFolder(pszFolder);
	if(!pDoc->RemoveCurrentFolder(sFolder))
		return 0;

	LPCTSTR pszName = sFolder;
	SHFILEINFO Info = { 0 };
	SHGetFileInfo(pszName, FILE_ATTRIBUTE_DIRECTORY, &Info, sizeof(Info), SHGFI_SYSICONINDEX | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);

	CListCtrl& List = GetListCtrl();
	int nItem = List.InsertItem(List.GetItemCount(), pszName, Info.iIcon);
	if(nItem != -1)
	{
		List.SetItemData(nItem, (DWORD_PTR)new SListItem(SListItem::TYPE_FOLDER, pszName, Info.szTypeName, 0, 0, 0, 0));
		List.SetItemText(nItem, COLUMN_TYPE, Info.szTypeName);
		SetTileColumns(nItem);
	}
	ClearSortArrow();
	return 0;
}

LRESULT CArchiveListView::OnArchiveSetActiveFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;

	FillList(false);
	return 0;
}

LRESULT CArchiveListView::OnArchiveSetCompression(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFile = (LPCTSTR)wParam;
	if(!pszFile)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;
	if(!pDoc->IsInCurrentFolder(pszFile))
		return 0;

	int nItem = FindFile(pszFile);
	if(nItem != -1)
	{
		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		pItem->m_nCompression = lParam;
		CString sLevel;
		sLevel.Format(_T("%d"), lParam);
		GetListCtrl().SetItemText(nItem, COLUMN_LEVEL, sLevel);
	}
	return 0;
}

LRESULT CArchiveListView::OnArchiveMoveFile(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFileOld = (LPCTSTR)wParam;
	LPCTSTR pszFileNew = (LPCTSTR)lParam;
	if(!pszFileOld || !pszFileNew)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	if(!pDoc->IsInCurrentFolder(pszFileOld))
		return 0;
	int nItem = FindFile(pszFileOld);
	if(nItem == -1)
		return 0;
	if(!pDoc->IsInCurrentFolder(pszFileNew))
	{
		GetListCtrl().DeleteItem(nItem);
		return 0;
	}
	std::vector<std::wstring> Parts;
	TokenizeString(pszFileNew, Parts, _T("\\/"));
	LPCTSTR pszName = Parts[Parts.size() - 1].c_str();
	SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
	if(pItem)
		pItem->m_sName = pszName;
	GetListCtrl().SetItemText(nItem, COLUMN_NAME, pszName);
	return 0;
}

LRESULT CArchiveListView::OnArchiveCopyFile(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFileOld = (LPCTSTR)wParam;
	LPCTSTR pszFileNew = (LPCTSTR)lParam;
	if(!pszFileOld)
		return 0;
	if(!pszFileNew)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	if(pDoc->IsInCurrentFolder(pszFileNew))
		AddFile(pszFileNew);
	else
	{
		// it may have made a folder of the current one
		CString sFolder(pszFileNew);
		sFolder.Replace(_T('/'), _T('\\'));
		if(LTSubStrIEquals(sFolder, pDoc->GetActiveFolder(), LTStrLen(pDoc->GetActiveFolder())))
		{
			sFolder.Delete(0, LTStrLen(pDoc->GetActiveFolder()));
			int nEnd = sFolder.Find(_T('\\'));
			if(nEnd != -1)
				sFolder.Delete(nEnd, sFolder.GetLength());

			CString sPath(pDoc->GetActiveFolder());
			sPath += sFolder;
			if(FindFolder(sPath) == -1)
				AddFolder(sFolder);
		}
	}
	return 0;
}

LRESULT CArchiveListView::OnArchiveMoveFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFileOld = (LPCTSTR)wParam;
	LPCTSTR pszFileNew = (LPCTSTR)lParam;
	if(!pszFileOld || !pszFileNew)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	if(!pDoc->IsInCurrentFolder(pszFileOld))
		return 0;
	int nItem = FindFolder(pszFileOld);
	if(nItem == -1)
		return 0;
	if(!pDoc->IsInCurrentFolder(pszFileNew))
	{
		GetListCtrl().DeleteItem(nItem);
		return 0;
	}
	std::vector<std::wstring> Parts;
	TokenizeString(pszFileNew, Parts, _T("\\/"));
	LPCTSTR pszName = Parts[Parts.size() - 1].c_str();
	SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
	if(pItem)
		pItem->m_sName = pszName;
	GetListCtrl().SetItemText(nItem, COLUMN_NAME, pszName);
	return 0;
}

LRESULT CArchiveListView::OnArchiveCopyFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFileOld = (LPCTSTR)wParam;
	LPCTSTR pszFileNew = (LPCTSTR)lParam;
	if(!pszFileOld || !pszFileNew)
		return 0;

	return 0;
}

LRESULT CArchiveListView::OnArchiveDeleteFile(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFile = (LPCTSTR)wParam;
	if(!pszFile)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	if(pDoc->IsInCurrentFolder(pszFile))
	{
		int nItem = FindFile(pszFile);
		if(nItem != -1)
			GetListCtrl().DeleteItem(nItem);
	}
	return 0;
}

LRESULT CArchiveListView::OnArchiveDeleteFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	CString sFolder(pszFolder);
	sFolder.Replace(_T('/'), _T('\\'));
	int nEnd = sFolder.ReverseFind(_T('\\'));
	if(nEnd != -1)
		sFolder.Delete(nEnd, sFolder.GetLength());
	int nLength = sFolder.ReverseFind(_T('\\'));
	if(nLength == -1)
		nLength = sFolder.GetLength();
	if(LTSubStrIEquals(pDoc->GetActiveFolder(), sFolder, nLength))
	{
		int nItem = FindFolder(pszFolder);
		if(nItem != -1)
			GetListCtrl().DeleteItem(nItem);
	}
	return 0;
}

LRESULT CArchiveListView::OnArchiveChanged(WPARAM wParam, LPARAM lParam)
{
	FillList(true);
	return 0;
}

LRESULT CArchiveListView::OnArchiveSelectCutFile(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFile = (LPCTSTR)wParam;
	if(!pszFile)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	if(pDoc->IsInCurrentFolder(pszFile))
	{
		int nItem = FindFile(pszFile);
		if(nItem != -1)
			GetListCtrl().SetItemState(nItem, LVIS_CUT, LVIS_CUT);
	}
	return 0;
}

LRESULT CArchiveListView::OnArchiveSelectCutFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	CString sFolder(pszFolder);
	sFolder.Replace(_T('/'), _T('\\'));
	int nEnd = sFolder.ReverseFind(_T('\\'));
	if(nEnd != -1)
		sFolder.Delete(nEnd, sFolder.GetLength());
	int nLength = sFolder.ReverseFind(_T('\\'));
	if(nLength == -1)
		nLength = sFolder.GetLength();
	if(LTSubStrIEquals(pDoc->GetActiveFolder(), sFolder, nLength))
	{
		int nItem = FindFolder(pszFolder);
		if(nItem != -1)
			GetListCtrl().SetItemState(nItem, LVIS_CUT, LVIS_CUT);
	}
	return 0;
}

LRESULT CArchiveListView::OnArchiveUnselectCutFile(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFile = (LPCTSTR)wParam;
	if(!pszFile)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	if(pDoc->IsInCurrentFolder(pszFile))
	{
		int nItem = FindFile(pszFile);
		if(nItem != -1)
			GetListCtrl().SetItemState(nItem, 0, LVIS_CUT);
	}
	return 0;
}

LRESULT CArchiveListView::OnArchiveUnselectCutFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return 0;

	CString sFolder(pszFolder);
	sFolder.Replace(_T('/'), _T('\\'));
	int nEnd = sFolder.ReverseFind(_T('\\'));
	if(nEnd != -1)
		sFolder.Delete(nEnd, sFolder.GetLength());
	int nLength = sFolder.ReverseFind(_T('\\'));
	if(nLength == -1)
		nLength = sFolder.GetLength();
	if(LTSubStrIEquals(pDoc->GetActiveFolder(), sFolder, nLength))
	{
		int nItem = FindFolder(pszFolder);
		if(nItem != -1)
			GetListCtrl().SetItemState(nItem, 0, LVIS_CUT);
	}
	return 0;
}

int CArchiveListView::FindFile(LPCTSTR pszFile)
{
	if(!pszFile)
		return -1;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return -1;

	CString sFile(pszFile);
	pDoc->RemoveCurrentFolder(sFile);

	uint32 nItems = GetListCtrl().GetItemCount();
	for(uint32 nItem = 0; nItem < nItems; ++nItem)
	{
		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			continue;
		switch(pItem->m_eType)
		{
		case SListItem::TYPE_FILE:
			{
				CString sName = GetListCtrl().GetItemText(nItem, COLUMN_NAME);
				if(LTStrIEquals(sName, sFile))
					return nItem;
			}
			break;
		}
	}
	return -1;
}

int CArchiveListView::FindFolder(LPCTSTR pszFolder)
{
	if(!pszFolder)
		return -1;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return -1;

	CString sFolder(pszFolder);
	pDoc->RemoveCurrentFolder(sFolder);
	sFolder.Replace(_T('/'), _T('\\'));
	if(sFolder.ReverseFind(_T('\\')) == sFolder.GetLength() - 1)
		sFolder.Delete(sFolder.GetLength() - 1);

	uint32 nItems = GetListCtrl().GetItemCount();
	for(uint32 nItem = 0; nItem < nItems; ++nItem)
	{
		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			continue;
		switch(pItem->m_eType)
		{
		case SListItem::TYPE_FOLDER:
			{
				CString sName = GetListCtrl().GetItemText(nItem, COLUMN_NAME);
				if(LTStrIEquals(sName, sFolder))
					return nItem;
			}
			break;
		}
	}
	return -1;
}

bool CArchiveListView::GetDropFolder(CPoint point, std::wstring& sFolder)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return false;

	int nItem = GetListCtrl().HitTest(point);
	if(nItem == -1)
	{
		LPCTSTR szFolder = pDoc->GetActiveFolder();
		sFolder = szFolder;
	}
	else
	{
		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		switch(pItem->m_eType)
		{
		case SListItem::TYPE_FILE:
			{
				LPCTSTR szFolder = pDoc->GetActiveFolder();
				sFolder = szFolder;
			}
			break;

		case SListItem::TYPE_FOLDER:
			{
				LPCTSTR szFolder = pDoc->GetActiveFolder();
				sFolder = szFolder;
			}
			sFolder += GetListCtrl().GetItemText(nItem, COLUMN_NAME);
			sFolder += _T("\\");
			break;
		}
	}
	return true;
}

DROPEFFECT CArchiveListView::GetDropEffect(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	if(pDataObject->IsDataAvailable(m_nInProcInfo))
	{
		std::wstring sFolder;
		if(GetDropFolder(point, sFolder))
		{
			HGLOBAL hInfo = pDataObject->GetGlobalData(m_nInProcInfo);
			if(hInfo)
			{
				SInProcInfo* pInfo = (SInProcInfo*)GlobalLock(hInfo);
				if(pInfo && pInfo->m_nProcessID == GetCurrentProcessId())
				{
					LPCTSTR pszFolder = (LPCTSTR)(pInfo + 1);
					if(!LTStrIEquals(sFolder.c_str(), pszFolder))
					{
						GlobalUnlock(hInfo);
						if(GetAsyncKeyState(VK_CONTROL) & 0x8000)
							return DROPEFFECT_COPY;
						return DROPEFFECT_MOVE;
					}
				}
				GlobalUnlock(hInfo);
			}
		}
	}
	return pDataObject->IsDataAvailable(CF_HDROP) ? DROPEFFECT_COPY : DROPEFFECT_NONE;
}

DROPEFFECT CArchiveListView::OnDragEnter(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	DROPEFFECT nEffect = GetDropEffect(pDataObject, dwKeyState, point);
	if(m_pDropTargetHelper)
	{
		POINT pt = point;
		m_pDropTargetHelper->DragEnter(GetSafeHwnd(), pDataObject->GetIDataObject(FALSE), &pt, nEffect);
	}
	return nEffect;
}

DROPEFFECT CArchiveListView::OnDragOver(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	DROPEFFECT nEffect = GetDropEffect(pDataObject, dwKeyState, point);
	if(m_pDropTargetHelper)
	{
		POINT pt = point;
		m_pDropTargetHelper->DragOver(&pt, nEffect);
	}
	AutoScroll();

	GetListCtrl().SetItemState(-1, 0, LVIS_DROPHILITED);
	int nItem = GetListCtrl().HitTest(point);
	if(nItem != -1)
	{
		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(pItem->m_eType == SListItem::TYPE_FOLDER)
			GetListCtrl().SetItemState(nItem, LVIS_DROPHILITED, LVIS_DROPHILITED);
	}
	return nEffect;
}

void CArchiveListView::OnDragLeave()
{
	if(m_pDropTargetHelper)
		m_pDropTargetHelper->DragLeave();
	GetListCtrl().SetItemState(-1, 0, LVIS_DROPHILITED);
}

BOOL CArchiveListView::OnDrop(COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point)
{
	if(m_pDropTargetHelper)
	{
		POINT pt = point;
		m_pDropTargetHelper->Drop(pDataObject->GetIDataObject(FALSE), &pt, dropEffect);
	}
	GetListCtrl().SetItemState(-1, 0, LVIS_DROPHILITED);

	if(pDataObject->IsDataAvailable(m_nInProcInfo) && pDataObject->IsDataAvailable(m_nInProcData))
	{
		int nItem = GetListCtrl().HitTest(point);
		if(nItem != -1)
		{
			SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
			int eType = pItem->m_eType;
			if(eType != SListItem::TYPE_FOLDER)
				return FALSE;
		}

		HGLOBAL hInfo = pDataObject->GetGlobalData(m_nInProcInfo);
		if(hInfo)
		{
			SInProcInfo* pInfo = (SInProcInfo*)GlobalLock(hInfo);
			if(pInfo && pInfo->m_nProcessID == GetCurrentProcessId())
			{
				HGLOBAL hData = pDataObject->GetGlobalData(m_nInProcData);
				if(hData)
				{
					LPCTSTR pszFolder = (LPCTSTR)(pInfo + 1);
					LPCTSTR pData = (LPCTSTR)GlobalLock(hData);
					if(pData)
					{
						if(OnEditPaste_ArchiveEditInProc(nItem, pInfo, pszFolder, pData, dropEffect))
						{
							GlobalUnlock(hData);
							GlobalUnlock(hInfo);
							return TRUE;
						}
					}
					GlobalUnlock(hData);
				}
			}
			GlobalUnlock(hInfo);
		}
	}

	if(!pDataObject->IsDataAvailable(CF_HDROP))
		return FALSE;

	CWaitCursor Wait;
	HDROP hDrop = (HDROP)pDataObject->GetGlobalData(CF_HDROP);
	if(!hDrop)
		return FALSE;
	return AddDroppedFiles(hDrop);
}

bool CArchiveListView::AddDroppedFiles(HDROP hDrop)
{
	CWaitCursor Wait;
	UINT nFiles = DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0);
	if(!nFiles)
		return false;

	m_DropConfig.Clear();

	TCHAR szFile[1024];
	DragQueryFile(hDrop, 0, szFile, LTARRAYSIZE(szFile));
	TCHAR szDrive[_MAX_DRIVE];
	TCHAR szDir[1024];
	_tsplitpath(szFile, szDrive, szDir, NULL, NULL);
	CString sFolder(szDrive);
	sFolder += szDir;
	m_DropConfig.m_sFolder = (LPCTSTR)sFolder;

	for(UINT nFile = 0; nFile < nFiles; ++nFile)
	{
		DragQueryFile(hDrop, nFile, szFile, LTARRAYSIZE(szFile));
		DWORD dwAttributes = GetFileAttributes(szFile);
		if(dwAttributes != INVALID_FILE_ATTRIBUTES && (dwAttributes & FILE_ATTRIBUTE_DIRECTORY))
		{
			CString sSubFolder(szFile);
			sSubFolder += _T("\\");
			m_DropConfig.AddFolderInclude(sSubFolder, CArchiveConfig::INCLUDE_FILES | CArchiveConfig::INCLUDE_FOLDERS);
		}
		else
		{
			CString sFile(szFile);
			sFile.Delete(0, sFolder.GetLength());
			m_DropConfig.AddFileInclude(sFile, true);
		}
	}

	if(!GetArchiveDoc())
		return false;

	// the other program waits until the drop is done, so the files are added later
	m_sDropFolder = sFolder;
	PostMessage(WM_ADD_DROPPED_FILES);
	return true;
}

LRESULT CArchiveListView::OnAddDroppedFiles(WPARAM wParam, LPARAM lParam)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(pDoc)
	{
		pDoc->AddFiles(pDoc->GetActiveFolder(), m_sDropFolder.c_str(), &m_DropConfig);
		m_DropConfig.Clear();
	}
	return 0;
}

void CArchiveListView::CreateFileListFromSelection(std::vector<CString>& Files, std::vector<std::wstring>& Folders)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	uint32 nSelected = GetListCtrl().GetSelectedCount();
	if(!nSelected)
		return;

	int nItem = -1;
	for(uint32 nSelection = 0; nSelection < nSelected; ++nSelection)
	{
		nItem = GetListCtrl().GetNextItem(nItem, LVNI_SELECTED);
		if(nItem == -1)
			break;

		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			continue;

		switch(pItem->m_eType)
		{
		case SListItem::TYPE_FILE:
			Files.push_back(GetListCtrl().GetItemText(nItem, COLUMN_NAME));
			break;

		case SListItem::TYPE_FOLDER:
			{
				std::wstring sFolder(pDoc->GetActiveFolder());
				sFolder += GetListCtrl().GetItemText(nItem, COLUMN_NAME);
				sFolder += _T("\\");
				pDoc->AddFilesWithinFolderToList(Files, sFolder.c_str(), pDoc->GetActiveFolder(), NULL);
				Folders.push_back(sFolder);
			}
			break;
		}
	}
}

bool CArchiveListView::ComputeDragRectangle(RECT* pRect)
{
	CRect Rect(0, 0, 0, 0);
	POSITION pos = GetListCtrl().GetFirstSelectedItemPosition();
	while(pos)
	{
		int nItem = GetListCtrl().GetNextSelectedItem(pos);

		CRect IconRect;
		CRect LabelRect;
		GetListCtrl().GetItemRect(nItem, &IconRect, LVIR_ICON);
		GetListCtrl().GetItemRect(nItem, &LabelRect, LVIR_LABEL);
		Rect |= IconRect;
		Rect |= LabelRect;
	}

	if(pRect)
		*pRect = Rect;
	return true;
}

bool CArchiveListView::CreateDragSourceHelperImage(SHDRAGIMAGE* pshdi)
{
	if(!pshdi)
		return false;

	CRect Rect;
	ComputeDragRectangle(&Rect);

	HDC hScreen = ::GetDC(GetSafeHwnd());
	HDC hDC = CreateCompatibleDC(hScreen);
	::ReleaseDC(GetSafeHwnd(), hScreen);

	void* pBits = NULL;
	BITMAPINFO Info;
	Info.bmiHeader.biSize = sizeof(Info.bmiHeader);
	int nWidth = Rect.Width();
	Info.bmiHeader.biWidth = nWidth;
	int nHeight = Rect.Height();
	Info.bmiHeader.biHeight = nHeight;
	Info.bmiHeader.biPlanes = 1;
	Info.bmiHeader.biBitCount = 24;
	Info.bmiHeader.biCompression = BI_RGB;
	Info.bmiHeader.biSizeImage = 0;
	Info.bmiHeader.biXPelsPerMeter = 0;
	Info.bmiHeader.biYPelsPerMeter = 0;
	Info.bmiHeader.biClrUsed = 0;
	Info.bmiHeader.biClrImportant = 0;
	HBITMAP hBitmap = CreateDIBSection(NULL, &Info, DIB_RGB_COLORS, &pBits, NULL, 0);
	HGDIOBJ hOldBitmap = SelectObject(hDC, hBitmap);

	CRect FillArea(0, 0, nWidth, nHeight);
	CBrush Brush(RGB(255, 0, 255));
	::FillRect(hDC, &FillArea, Brush);

	IMAGELISTDRAWPARAMS Params = { 0 };
	Params.cbSize = sizeof(Params);
	Params.hdcDst = hDC;
	Params.xBitmap = 0;
	Params.yBitmap = 0;
	Params.dwRop = SRCCOPY;
	Params.rgbBk = RGB(255, 0, 255);
	Params.rgbFg = RGB(255, 0, 255);
	Params.i = 0;
	Params.fStyle = ILD_NORMAL;

	POSITION pos = GetListCtrl().GetFirstSelectedItemPosition();
	while(pos)
	{
		int nItem = GetListCtrl().GetNextSelectedItem(pos);

		CRect IconRect;
		CRect LabelRect;
		CRect ItemRect;
		GetListCtrl().GetItemRect(nItem, &IconRect, LVIR_ICON);
		GetListCtrl().GetItemRect(nItem, &LabelRect, LVIR_LABEL);
		ItemRect.UnionRect(&IconRect, &LabelRect);

		CPoint ptImage;
		CImageList* pImage = GetListCtrl().CreateDragImage(nItem, &ptImage);
		pImage->SetBkColor(RGB(255, 0, 255));
		IMAGEINFO ImageInfo;
		pImage->GetImageInfo(0, &ImageInfo);
		CRect ImageRect(ImageInfo.rcImage);

		Params.himl = pImage->m_hImageList;
		Params.x = ItemRect.left - Rect.left;
		Params.y = ItemRect.top - Rect.top;
		Params.cx = ImageRect.Width();
		Params.cy = ImageRect.Height();
		ImageList_DrawIndirect(&Params);
		delete pImage;
	}

	SelectObject(hDC, hOldBitmap);
	DeleteDC(hDC);

	pshdi->crColorKey = RGB(255, 0, 255);
	pshdi->hbmpDragImage = hBitmap;
	pshdi->sizeDragImage.cx = nWidth;
	pshdi->sizeDragImage.cy = nHeight;
	return true;
}

LRESULT CArchiveListView::OnGetDragImage(WPARAM wParam, LPARAM lParam)
{
	SHDRAGIMAGE* pImage = (SHDRAGIMAGE*)lParam;
	if(pImage)
	{
		CreateDragSourceHelperImage(pImage);
		pImage->ptOffset.x = m_ptDragOffset.x;
		pImage->ptOffset.y = m_ptDragOffset.y;
	}
	return 0;
}

// the exe shows that this was a function of its own, as in the tree view (inlined, the name is taken from there)
bool CArchiveListView::GetDragOffset(CPoint point, POINT* pOffset)
{
	CRect Rect;
	ComputeDragRectangle(&Rect);
	pOffset->x = point.x - Rect.left;
	pOffset->y = point.y - Rect.top;
	return true;
}

void CArchiveListView::OnBeginDrag(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLISTVIEW* pListView = (NMLISTVIEW*)pNMHDR;
	*pResult = 0;

	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	std::vector<CString> Files;
	std::vector<std::wstring> Folders;
	CreateFileListFromSelection(Files, Folders);

	GetDragOffset(pListView->ptAction, &m_ptDragOffset);

	CPoint ptScreen;
	GetCursorPos(&ptScreen);
	POINT ptDrag = pListView->ptAction;
	m_DropSource.m_ptDragScreen.x = ptScreen.x;
	m_DropSource.m_ptDragScreen.y = ptScreen.y;
	m_DropSource.m_ptDrag = ptDrag;

	CDataTransfer::Get().DoDragDrop(pDoc, Files, Folders, pDoc->GetActiveFolder(), NULL, GetSafeHwnd(), &pListView->ptAction);
}

void CArchiveListView::OnBeginRDrag(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLISTVIEW* pListView = (NMLISTVIEW*)pNMHDR;
	*pResult = 0;

	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	std::vector<CString> Files;
	std::vector<std::wstring> Folders;
	CreateFileListFromSelection(Files, Folders);

	GetDragOffset(pListView->ptAction, &m_ptDragOffset);
	m_bRightDrag = true;

	CDataTransfer::Get().DoDragDrop(pDoc, Files, Folders, pDoc->GetActiveFolder(), NULL, GetSafeHwnd(), &pListView->ptAction);
}

void CArchiveListView::AutoScroll()
{
	static DWORD s_dwLastScroll = 0;
	DWORD dwTime = GetTickCount();
	if(dwTime - s_dwLastScroll < 100)
		return;
	s_dwLastScroll = dwTime;

	CRect Rect;
	GetClientRect(&Rect);
	CPoint point;
	GetCursorPos(&point);
	ScreenToClient(&point);

	int nHeight = GetSystemMetrics(SM_CYHSCROLL);
	int nWidth = GetSystemMetrics(SM_CXVSCROLL);
	if(point.y > Rect.Height() - nHeight)
		SendMessage(WM_VSCROLL, SB_LINEDOWN, 1);
	else if(point.y < nHeight)
		SendMessage(WM_VSCROLL, SB_LINEUP, 1);
	if(point.x > Rect.Width() - nWidth)
		SendMessage(WM_HSCROLL, SB_LINERIGHT, 1);
	else if(point.x < nWidth)
		SendMessage(WM_HSCROLL, SB_LINELEFT, 1);
}
