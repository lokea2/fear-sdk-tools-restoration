#include "stdafx.h"
#include "GDBEditTypeRecordLinkValueActivateDlg.h"
#include "GDBEditTypeRecordLink.h"
#include "GDBEdit.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditTreeView.h"
#include "MainFrm.h"
#include "MPMenu.h"
#include "SimpleSplitter.h"
#include <algorithm>
#include <shlwapi.h>

extern CMPMenu g_Menu; // reconstructed global name

// The parts of the common controls 6 that need _WIN32_WINNT 0x0501
#ifndef LVM_SETVIEW
#define LV_VIEW_ICON		0x0000
#define LV_VIEW_DETAILS		0x0001
#define LV_VIEW_LIST		0x0003
#define LV_VIEW_TILE		0x0004
#define LVM_SETSELECTEDCOLUMN	(LVM_FIRST + 140)
#define LVM_SETVIEW			(LVM_FIRST + 142)
#define LVM_GETVIEW			(LVM_FIRST + 143)
#define LVM_SETTILEVIEWINFO	(LVM_FIRST + 162)
#define LVM_SETTILEINFO		(LVM_FIRST + 164)
#define LVTVIF_AUTOSIZE		0x00000000
#define LVTVIM_COLUMNS		0x00000002
typedef struct tagLVTILEVIEWINFO
{
	UINT	cbSize;
	DWORD	dwMask;
	DWORD	dwFlags;
	SIZE	sizeTile;
	int		cLines;
	RECT	rcLabelMargin;
} LVTILEVIEWINFO;
typedef struct tagLVTILEINFO
{
	UINT	cbSize;
	int		iItem;
	UINT	cColumns;
	PUINT	puColumns;
} LVTILEINFO;
#endif
#ifndef HDF_SORTUP
#define HDF_SORTUP			0x0400
#define HDF_SORTDOWN		0x0200
#endif

// The columns that a tile shows below the name
static UINT s_aTileColumns[] = { 1 };

// The version of a system library, from the documentation of the shell (used by ProgressModalDlg.cpp too)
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

IMPLEMENT_DYNAMIC(CGDBEditTypeRecordLinkValueActivateDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeRecordLinkValueActivateDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_DESTROY()
	ON_NOTIFY(TBN_DROPDOWN, 1256, OnToolbarDropDown)
	ON_WM_INITMENUPOPUP()
	ON_MESSAGE(WM_UNINITMENUPOPUP, OnUnInitMenuPopup)
	ON_WM_DRAWITEM()
	ON_WM_MEASUREITEM()
	ON_COMMAND(0x80d1, OnCycleMode)
	ON_COMMAND(0x80da, OnUpOneLevel)
	ON_COMMAND(0x80e3, OnTileMode)
	ON_UPDATE_COMMAND_UI(0x80e3, OnUpdateTileMode)
	ON_COMMAND(0x80e4, OnIconMode)
	ON_UPDATE_COMMAND_UI(0x80e4, OnUpdateIconMode)
	ON_COMMAND(0x80d4, OnListMode)
	ON_UPDATE_COMMAND_UI(0x80d4, OnUpdateListMode)
	ON_COMMAND(0x80d9, OnDetailsMode)
	ON_UPDATE_COMMAND_UI(0x80d9, OnUpdateDetailsMode)
	ON_BN_CLICKED(3, OnClear)
	ON_NOTIFY(TVN_ITEMEXPANDED, 258, OnTreeItemExpanded)
	ON_NOTIFY(TVN_SELCHANGED, 258, OnTreeSelChanged)
	ON_NOTIFY(LVN_DELETEITEM, 1251, OnListDeleteItem)
	ON_NOTIFY(LVN_ITEMACTIVATE, 1251, OnListItemActivate)
	ON_NOTIFY_EX(TTN_NEEDTEXT, 0, OnToolTip)
	ON_CBN_EDITCHANGE(1252, OnPathEditChange)
	ON_CBN_SELCHANGE(1252, OnPathSelChange)
	ON_NOTIFY(HDN_ITEMCLICK, 0, OnHeaderClick)
	ON_NOTIFY(LVN_ITEMCHANGED, 1251, OnListItemChanged)
END_MESSAGE_MAP()

CGDBEditTypeRecordLinkValueActivateDlg::CGDBEditTypeRecordLinkValueActivateDlg(CWnd* pParent) : CDialog(IDD, pParent)
{
	m_pSplitter = NULL;
	m_hRoot = TVI_ROOT;
	m_nSort = SORT_NONE;
	m_bNewControls = GetDllVersion(L"comctl32.dll") >= MAKELONG(0, 6);
}

CGDBEditTypeRecordLinkValueActivateDlg::~CGDBEditTypeRecordLinkValueActivateDlg()
{
}

INT_PTR CGDBEditTypeRecordLinkValueActivateDlg::DoModal(CGDBEditTypeRecordLink* pRecordLink, CGDBEditTypeRecordLinkData::TCategories* pCategoryList, CGDBEditRecord* pRecord)
{
	m_pRecordLink = pRecordLink;
	m_pCategoryList = pCategoryList;
	m_pRecord = pRecord;
	return CDialog::DoModal();
}

// One of the images of the tree view of the main frame
int CGDBEditTypeRecordLinkValueActivateDlg::GetTreeImage(int nImage)
{
	return ((CGDBEditTreeView*)((CMainFrame*)AfxGetMainWnd())->m_pTreeView)->m_nImages[nImage];
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnToolbarDropDown(NMHDR* pNotify, LRESULT* pResult)
{
	NMTOOLBAR* pToolbar = (NMTOOLBAR*)pNotify;
	*pResult = 0;
	if (pToolbar->iItem == 0x80d1)
	{
		CMenu* pMenu = m_ViewMenu.GetSubMenu(0);
		CRect rc;
		m_Toolbar.GetRect(pToolbar->iItem, &rc);
		m_Toolbar.ClientToScreen(&rc);
		pMenu->TrackPopupMenu(TPM_RIGHTALIGN | TPM_VERTICAL, rc.right, rc.bottom, this, &rc);
	}
}

// The same as CFrameWnd::OnInitMenuPopup of MFC: a dialog does not update the items of its menus
void CGDBEditTypeRecordLinkValueActivateDlg::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
#line 767
	ASSERT(pPopupMenu != NULL);

	CCmdUI state;
	state.m_pMenu = pPopupMenu;
#line 772
	ASSERT(state.m_pOther == NULL);
	ASSERT(state.m_pParentMenu == NULL);

	// determine if menu is popup in top-level menu and set m_pOther to it if so (m_pParentMenu == NULL indicates that it is secondary popup)
	HMENU hParentMenu;
	if (AfxGetThreadState()->m_hTrackingMenu == pPopupMenu->m_hMenu)
		state.m_pParentMenu = pPopupMenu;	// parent == child for tracking popup
	else if ((hParentMenu = ::GetMenu(m_hWnd)) != NULL)
	{
		CWnd* pParent = this;
		if (pParent != NULL && (hParentMenu = ::GetMenu(pParent->m_hWnd)) != NULL)
		{
			int nIndexMax = ::GetMenuItemCount(hParentMenu);
			for (int nItem = 0; nItem < nIndexMax; nItem++)
			{
				if (::GetSubMenu(hParentMenu, nItem) == pPopupMenu->m_hMenu)
				{
					// when popup is found, m_pParentMenu is containing menu
					state.m_pParentMenu = CMenu::FromHandle(hParentMenu);
					break;
				}
			}
		}
	}

	state.m_nIndexMax = pPopupMenu->GetMenuItemCount();
	for (state.m_nIndex = 0; state.m_nIndex < state.m_nIndexMax; state.m_nIndex++)
	{
		state.m_nID = pPopupMenu->GetMenuItemID(state.m_nIndex);
		if (state.m_nID == 0)
			continue; // menu separator or invalid cmd - ignore it

#line 808
		ASSERT(state.m_pOther == NULL);
		ASSERT(state.m_pMenu != NULL);
		if (state.m_nID == (UINT)-1)
		{
			// possibly a popup menu, route to first item of that popup
			state.m_pSubMenu = pPopupMenu->GetSubMenu(state.m_nIndex);
			if (state.m_pSubMenu == NULL || (state.m_nID = state.m_pSubMenu->GetMenuItemID(0)) == 0 || state.m_nID == (UINT)-1)
				continue; // first item of popup can't be routed to
			state.DoUpdate(this, TRUE); // popups are never auto disabled
		}
		else
		{
			// normal menu item, auto enable/disable according to the command handler
			state.m_pSubMenu = NULL;
			state.DoUpdate(this, FALSE);
		}

		// adjust for menu deletions and additions
		UINT nCount = pPopupMenu->GetMenuItemCount();
		if (nCount < state.m_nIndexMax)
		{
			state.m_nIndex -= (state.m_nIndexMax - nCount);
			while (state.m_nIndex < nCount && pPopupMenu->GetMenuItemID(state.m_nIndex) == state.m_nID)
				state.m_nIndex++;
		}
		state.m_nIndexMax = nCount;
	}
	g_Menu.OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
}

LRESULT CGDBEditTypeRecordLinkValueActivateDlg::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
	g_Menu.OnUnInitMenuPopup(wParam, lParam);
	return 0;
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT pDrawItem)
{
	CDialog::OnDrawItem(nIDCtl, pDrawItem);
	g_Menu.OnDrawItem(nIDCtl, pDrawItem);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT pMeasureItem)
{
	g_Menu.OnMeasureItem(nIDCtl, pMeasureItem);
	CDialog::OnMeasureItem(nIDCtl, pMeasureItem);
}

int CGDBEditTypeRecordLinkValueActivateDlg::GetViewMode()
{
	if (m_bNewControls)
		return m_List.SendMessage(LVM_GETVIEW);
	return m_List.GetStyle() & LVS_TYPEMASK;
}

void CGDBEditTypeRecordLinkValueActivateDlg::SetViewMode(int nMode)
{
	if (m_bNewControls)
		m_List.SendMessage(LVM_SETVIEW, nMode);
	else
	{
		if (nMode == LV_VIEW_TILE)
			nMode = LVS_ICON;
		m_List.ModifyStyle(LVS_TYPEMASK, nMode);
	}
	UpdateViewButton();
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnUpdateTileMode(CCmdUI* pCmdUI)
{
	if (m_bNewControls)
	{
		pCmdUI->Enable(TRUE);
		pCmdUI->SetCheck(m_List.SendMessage(LVM_GETVIEW) == LV_VIEW_TILE);
	}
	else
		pCmdUI->Enable(FALSE);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnUpdateIconMode(CCmdUI* pCmdUI)
{
	if (m_bNewControls)
		pCmdUI->SetCheck(m_List.SendMessage(LVM_GETVIEW) == LV_VIEW_ICON);
	else
		pCmdUI->SetCheck((m_List.GetStyle() & LVS_TYPEMASK) == LV_VIEW_ICON);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnUpdateListMode(CCmdUI* pCmdUI)
{
	if (m_bNewControls)
		pCmdUI->SetCheck(m_List.SendMessage(LVM_GETVIEW) == LV_VIEW_LIST);
	else
		pCmdUI->SetCheck((m_List.GetStyle() & LVS_TYPEMASK) == LV_VIEW_LIST);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnUpdateDetailsMode(CCmdUI* pCmdUI)
{
	if (m_bNewControls)
		pCmdUI->SetCheck(m_List.SendMessage(LVM_GETVIEW) == LV_VIEW_DETAILS);
	else
		pCmdUI->SetCheck((m_List.GetStyle() & LVS_TYPEMASK) == LV_VIEW_DETAILS);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnClear()
{
	EndDialog(RESULT_NONE);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnListDeleteItem(NMHDR* pNotify, LRESULT* pResult)
{
	*pResult = 0;
	SItem* pItem = (SItem*)m_List.GetItemData(((NMLISTVIEW*)pNotify)->iItem);
	if (pItem)
		delete pItem;
}

void CGDBEditTypeRecordLinkValueActivateDlg::GetItemName(SItem* pItem, std::wstring& sName)
{
	switch (pItem->GetType())
	{
	case SItem::CATEGORY:
		sName = pItem->GetCategory()->GetName();
		break;
	case SItem::RECORD:
		sName = pItem->GetRecord()->GetName();
		break;
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::GetItemComment(SItem* pItem, std::wstring& sComment)
{
	switch (pItem->GetType())
	{
	case SItem::CATEGORY:
		sComment = pItem->GetCategory()->GetComment();
		break;
	case SItem::RECORD:
		sComment = pItem->GetRecord()->GetComment();
		break;
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::SetTileColumns(int nItem)
{
	if (m_bNewControls && nItem != -1)
	{
		LVTILEINFO Info;
		Info.cbSize = sizeof(Info);
		Info.iItem = nItem;
		Info.cColumns = LTARRAYSIZE(s_aTileColumns);
		Info.puColumns = s_aTileColumns;
		m_List.SendMessage(LVM_SETTILEINFO, 0, (LPARAM)&Info);
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1252, m_Path);
	DDX_Control(pDX, 258, m_Tree);
	DDX_Control(pDX, 1251, m_List);
	DDX_Control(pDX, 1254, m_SizeGrip);
	DDX_Control(pDX, 1256, m_Toolbar);
	DDX_Control(pDX, 3, m_Clear);
	DDX_Control(pDX, IDOK, m_OK);
	DDX_Control(pDX, IDCANCEL, m_Cancel);
}

void CGDBEditTypeRecordLinkValueActivateDlg::InitToolbar()
{
	TBBUTTON Buttons[] =
	{
		{ 0, 0x80da, 0, TBSTYLE_BUTTON, 0, 0 },
		{ 1, 0x80d1, TBSTATE_ENABLED, TBSTYLE_DROPDOWN, 0, 0 }
	};
	m_Toolbar.SetButtonStructSize(sizeof(TBBUTTON));
	m_Toolbar.SetExtendedStyle(TBSTYLE_EX_DRAWDDARROWS);
	m_Toolbar.SetBitmapSize(CSize(16, 15));
	HANDLE hBitmap = ::LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(264), IMAGE_BITMAP, 0, 0, 0);
	CBitmap Bitmap;
	Bitmap.Attach(hBitmap);
	m_ToolbarImages.Create(16, 15, ILC_COLOR24 | ILC_MASK, 2, 0);
	m_ToolbarImages.Add(&Bitmap, RGB(255, 0, 255));
	m_Toolbar.SetImageList(&m_ToolbarImages);
	::DeleteObject(Bitmap.Detach());
	m_Toolbar.AddButtons(2, Buttons);
	m_Toolbar.AutoSize();
	m_Toolbar.BuildImages(0);
	m_Toolbar.SetExtendedStyle(m_Toolbar.GetExtendedStyle() & ~TBSTYLE_EX_HIDECLIPPEDBUTTONS);
	m_Toolbar.ModifyStyle(TBSTYLE_WRAPABLE, TBSTYLE_TOOLTIPS, SWP_FRAMECHANGED);
}

void CGDBEditTypeRecordLinkValueActivateDlg::RepositionControls(int cx, int cy)
{
	CRect rcToolbar;
	if (::IsWindow(m_SizeGrip.GetSafeHwnd()))
	{
		CRect rc;
		m_SizeGrip.GetWindowRect(&rc);
		m_SizeGrip.SetWindowPos(NULL, cx - rc.Width(), cy - rc.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_SizeGrip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}
	if (::IsWindow(m_Toolbar.GetSafeHwnd()))
	{
		CRect rc;
		m_Toolbar.GetItemRect(1, &rc);
		m_Toolbar.GetWindowRect(&rcToolbar);
		ScreenToClient(&rcToolbar);
		rcToolbar.left = rcToolbar.right - rc.right;
		m_Toolbar.SetWindowPos(NULL, cx - rcToolbar.Width() - 8, rcToolbar.top, rcToolbar.Width(), rcToolbar.Height(), SWP_NOZORDER);
	}
	CRect rcPath;
	if (::IsWindow(m_Path.GetSafeHwnd()))
	{
		m_Path.GetWindowRect(&rcPath);
		ScreenToClient(&rcPath);
		m_Path.SetWindowPos(NULL, 8, rcPath.top, cx - rcToolbar.Width() - 18, rcPath.Height(), SWP_NOZORDER);
	}
	if (m_pSplitter)
	{
		CRect rc;
		rc.left = 8;
		rc.right = cx - 8;
		rc.top = rcPath.bottom + 4;
		rc.bottom = cy - 47;
		m_pSplitter->RecalcLayout(&rc, NULL);
	}
	if (::IsWindow(m_Clear.GetSafeHwnd()))
	{
		CRect rc;
		m_Clear.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Clear.SetWindowPos(NULL, 8, cy - rc.Height() - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_OK.GetSafeHwnd()))
	{
		CRect rc;
		m_OK.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_OK.SetWindowPos(NULL, cx - rc.Width() - 92, cy - rc.Height() - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_Cancel.GetSafeHwnd()))
	{
		CRect rc;
		m_Cancel.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Cancel.SetWindowPos(NULL, cx - rc.Width() - 8, cy - rc.Height() - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);
	pRect->right = max(pRect->left + 300, pRect->right);
	pRect->bottom = max(pRect->top + 200, pRect->bottom);
}

void CGDBEditTypeRecordLinkValueActivateDlg::SaveColumns()
{
	if (GetViewMode() == LV_VIEW_DETAILS)
	{
		theApp.WriteProfileInt(L"Dialogs\\RecordLink", L"ColumnName", m_List.GetColumnWidth(0));
		theApp.WriteProfileInt(L"Dialogs\\RecordLink", L"ColumnComment", m_List.GetColumnWidth(1));
	}
}

// Shows the image of the next view mode on the button
void CGDBEditTypeRecordLinkValueActivateDlg::UpdateViewButton()
{
	TBBUTTONINFO Info = { 0 };
	int aImages[] = { 2, 4, 3, 3, 1 };
	int nMode = GetViewMode();
	if (nMode >= LV_VIEW_ICON && nMode <= LV_VIEW_TILE)
	{
		Info.cbSize = sizeof(Info);
		Info.dwMask = TBIF_IMAGE;
		Info.iImage = aImages[nMode];
		m_Toolbar.SetButtonInfo(0x80d1, &Info);
	}
}

// Shows the open or the closed image of an item
void CGDBEditTypeRecordLinkValueActivateDlg::UpdateTreeParent(HTREEITEM hTree)
{
#line 1021
	LTASSERT(hTree, "CGDBEditTypeRecordLinkValueActivateDlg::UpdateTreeParent");
	if (!hTree)
		return;
	CGDBEditCategory* pCategory = (CGDBEditCategory*)m_Tree.GetItemData(hTree);
	if (m_Tree.GetItemState(hTree, TVIS_EXPANDED) & TVIS_EXPANDED)
	{
		if (!pCategory)
			m_Tree.SetItemImage(hTree, GetTreeImage(3), GetTreeImage(3));
		else if (pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM)
			m_Tree.SetItemImage(hTree, GetTreeImage(5), GetTreeImage(5));
		else
			m_Tree.SetItemImage(hTree, GetTreeImage(1), GetTreeImage(1));
	}
	else
	{
		if (!pCategory)
			m_Tree.SetItemImage(hTree, GetTreeImage(2), GetTreeImage(2));
		else if (pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM)
			m_Tree.SetItemImage(hTree, GetTreeImage(4), GetTreeImage(4));
		else
			m_Tree.SetItemImage(hTree, GetTreeImage(0), GetTreeImage(0));
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnTreeItemExpanded(NMHDR* pNotify, LRESULT* pResult)
{
	*pResult = 0;
	UpdateTreeParent(((NMTREEVIEW*)pNotify)->itemNew.hItem);
}

HTREEITEM CGDBEditTypeRecordLinkValueActivateDlg::FindCategory(CGDBEditCategory* pCategory, HTREEITEM hItem)
{
	if (hItem != TVI_ROOT && (CGDBEditCategory*)m_Tree.GetItemData(hItem) == pCategory)
		return hItem;
	HTREEITEM hChild = m_Tree.GetChildItem(hItem);
	while (hChild)
	{
		HTREEITEM hFound = FindCategory(pCategory, hChild);
		if (hFound)
			return hFound;
		hChild = m_Tree.GetNextSiblingItem(hChild);
	}
	return NULL;
}

BOOL CGDBEditTypeRecordLinkValueActivateDlg::OnToolTip(UINT nID, NMHDR* pNotify, LRESULT* pResult)
{
	*pResult = 0;
	TOOLTIPTEXT* pText = (TOOLTIPTEXT*)pNotify;
	CString sText;
	sText.LoadString(pNotify->idFrom);
	int nPos = sText.Find(L'\n');
	if (nPos != -1)
		sText = sText.Mid(nPos + 1);
	LTStrCpy(pText->szText, sText, LTARRAYSIZE(pText->szText));
	return TRUE;
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnPathEditChange()
{
	for (int i = 0; i < m_List.GetItemCount(); ++i)
		m_List.SetItemState(i, 0, LVIS_SELECTED);
}

// Removes the arrow of the sorted column
void CGDBEditTypeRecordLinkValueActivateDlg::ClearSort()
{
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	switch (m_nSort)
	{
	case SORT_NAME:
	case SORT_NAME_REVERSE:
		m_List.GetHeaderCtrl()->SetItem(0, &Item);
		break;
	case SORT_COMMENT:
	case SORT_COMMENT_REVERSE:
		m_List.GetHeaderCtrl()->SetItem(1, &Item);
		break;
	}
	m_List.SendMessage(LVM_SETSELECTEDCOLUMN, (WPARAM)-1);
}

// The categories are always together: before the records, or after them in the reverse order
int CALLBACK CGDBEditTypeRecordLinkValueActivateDlg::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	SItem* pItem1 = (SItem*)lParam1;
	SItem* pItem2 = (SItem*)lParam2;
	CGDBEditTypeRecordLinkValueActivateDlg* pDialog = (CGDBEditTypeRecordLinkValueActivateDlg*)lParamSort;
	switch (pDialog->m_nSort)
	{
	case SORT_NAME:
		{
			if (pItem1->GetType() == pItem2->GetType())
			{
				std::wstring s1;
				GetItemName(pItem1, s1);
				std::wstring s2;
				GetItemName(pItem2, s2);
				return LTStrICmp(s1.c_str(), s2.c_str());
			}
			return pItem1->GetType() ? 1 : -1;
		}
	case SORT_NAME_REVERSE:
		{
			if (pItem1->GetType() == pItem2->GetType())
			{
				std::wstring s1;
				GetItemName(pItem1, s1);
				std::wstring s2;
				GetItemName(pItem2, s2);
				return LTStrICmp(s2.c_str(), s1.c_str());
			}
			return pItem1->GetType() ? -1 : 1;
		}
	case SORT_COMMENT:
		{
			if (pItem1->GetType() == pItem2->GetType())
			{
				std::wstring s1;
				GetItemComment(pItem1, s1);
				std::wstring s2;
				GetItemComment(pItem2, s2);
				return LTStrICmp(s1.c_str(), s2.c_str());
			}
			return pItem1->GetType() ? 1 : -1;
		}
	case SORT_COMMENT_REVERSE:
		{
			if (pItem1->GetType() == pItem2->GetType())
			{
				std::wstring s1;
				GetItemComment(pItem1, s1);
				std::wstring s2;
				GetItemComment(pItem2, s2);
				return LTStrICmp(s2.c_str(), s1.c_str());
			}
			return pItem1->GetType() ? -1 : 1;
		}
	}
	return 0;
}

// The last records are remembered for each attribute of each schema
void CGDBEditTypeRecordLinkValueActivateDlg::SaveRecordMRU(CGDBEditRecord* pRecord)
{
#line 1452
	LTASSERT(pRecord, "CGDBEditTypeRecordLinkValueActivateDlg::SaveRecordMRU");
	if (!pRecord)
		return;
#line 1456
	LTASSERT(m_pRecordLink, "CGDBEditTypeRecordLinkValueActivateDlg::SaveRecordMRU");
	if (!m_pRecordLink)
		return;
	CGDBEditRecord* pRecordParent = m_pRecordLink->GetParentRecord();
#line 1461
	LTASSERT(pRecordParent, "CGDBEditTypeRecordLinkValueActivateDlg::SaveRecordMRU");
	if (!pRecordParent)
		return;
	CGDBEditCategory* pCategory = pRecordParent->GetParent();
#line 1466
	LTASSERT(pCategory, "CGDBEditTypeRecordLinkValueActivateDlg::SaveRecordMRU");
	if (!pCategory)
		return;
	CGDBEditSchema* pSchema = pCategory->GetSchema();
#line 1471
	LTASSERT(pSchema, "CGDBEditTypeRecordLinkValueActivateDlg::SaveRecordMRU");
	if (!pSchema)
		return;
	std::wstring sPath;
	theApp.m_GDBEditMgr.GetVirtualRecordPath(pRecord, sPath);
	CString sName;
	sName.Format(L"%s@%s", pSchema->GetName(), m_pRecordLink->GetName());
	std::wstring sValue = sPath;
	for (int i = 0; i < 4; ++i)
	{
		CString sKey;
		sKey.Format(L"%s_%d", sName, i);
		std::wstring sPrevious;
		if (theApp.m_GDBEditMgr.m_Settings.IsKey(L"RecordLinkMRU", sKey))
			theApp.m_GDBEditMgr.m_Settings.ReadString(L"RecordLinkMRU", sKey, sPrevious);
		theApp.m_GDBEditMgr.m_Settings.WriteString(L"RecordLinkMRU", sKey, sValue.c_str());
		if (sPrevious.empty())
			break;
		if (LTStrIEquals(sPrevious.c_str(), sPath.c_str()))
			break;
		sValue = sPrevious;
	}
	theApp.m_GDBEditMgr.SaveSettings();
}

void CGDBEditTypeRecordLinkValueActivateDlg::LoadRecordMRU()
{
#line 1512
	LTASSERT(m_pRecordLink, "CGDBEditTypeRecordLinkValueActivateDlg::LoadRecordMRU");
	if (!m_pRecordLink)
		return;
	CGDBEditRecord* pRecordParent = m_pRecordLink->GetParentRecord();
#line 1517
	LTASSERT(pRecordParent, "CGDBEditTypeRecordLinkValueActivateDlg::LoadRecordMRU");
	if (!pRecordParent)
		return;
	CGDBEditCategory* pCategory = pRecordParent->GetParent();
#line 1522
	LTASSERT(pCategory, "CGDBEditTypeRecordLinkValueActivateDlg::LoadRecordMRU");
	if (!pCategory)
		return;
	CGDBEditSchema* pSchema = pCategory->GetSchema();
#line 1527
	LTASSERT(pSchema, "CGDBEditTypeRecordLinkValueActivateDlg::LoadRecordMRU");
	if (!pSchema)
		return;
	CString sName;
	sName.Format(L"%s@%s", pSchema->GetName(), m_pRecordLink->GetName());
	for (int i = 0; i < 4; ++i)
	{
		CString sKey;
		sKey.Format(L"%s_%d", sName, i);
		if (!theApp.m_GDBEditMgr.m_Settings.IsKey(L"RecordLinkMRU", sKey))
			break;
		std::wstring sPath;
		theApp.m_GDBEditMgr.m_Settings.ReadString(L"RecordLinkMRU", sKey, sPath);
		if (theApp.m_GDBEditMgr.FindRecord(sPath.c_str(), NULL))
			m_Path.AddString(sPath.c_str());
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnListItemChanged(NMHDR* pNotify, LRESULT* pResult)
{
	NMLISTVIEW* pList = (NMLISTVIEW*)pNotify;
	*pResult = 0;
	SItem* pItem = (SItem*)pList->lParam;
	if (pItem && pItem->GetType() == SItem::RECORD)
	{
		if ((pList->uNewState & LVIS_SELECTED) != (pList->uOldState & LVIS_SELECTED))
		{
			if ((pList->uNewState & LVIS_SELECTED) == LVIS_SELECTED)
				m_pRecord = pItem->GetRecord();
			else
				m_pRecord = NULL;
		}
		if (m_pRecord)
		{
			std::wstring sPath;
			theApp.m_GDBEditMgr.GetRecordPath(m_pRecord, sPath);
			m_Path.SetWindowText(sPath.c_str());
		}
		else
			m_Path.SetWindowText(L"");
		m_OK.EnableWindow(m_pRecord != NULL);
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::InitTree()
{
	if (theApp.GetProfileInt(L"Tree Control", L"Track.Select", 1))
		m_Tree.ModifyStyle(0, TVS_TRACKSELECT, SWP_FRAMECHANGED);
	else
		m_Tree.ModifyStyle(TVS_TRACKSELECT, 0, SWP_FRAMECHANGED);
	if (theApp.GetProfileInt(L"Tree Control", L"Single.Click.Expand", 0))
		m_Tree.ModifyStyle(0, TVS_SINGLEEXPAND, SWP_FRAMECHANGED);
	else
		m_Tree.ModifyStyle(TVS_SINGLEEXPAND, 0, SWP_FRAMECHANGED);
	m_Tree.SetImageList(&((CGDBEditTreeView*)((CMainFrame*)AfxGetMainWnd())->m_pTreeView)->m_Images, TVSIL_NORMAL);
}

void CGDBEditTypeRecordLinkValueActivateDlg::CreateListImages()
{
	m_SmallImages.Create(16, 16, ILC_COLOR32 | ILC_MASK, 4, 0);
	m_SmallImages.SetBkColor(CLR_NONE);
	m_SmallImages.Add((HICON)::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(138), IMAGE_ICON, 16, 16, LR_CREATEDIBSECTION));
	m_SmallImages.Add((HICON)::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(137), IMAGE_ICON, 16, 16, LR_CREATEDIBSECTION));
	m_SmallImages.Add((HICON)::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(136), IMAGE_ICON, 16, 16, LR_CREATEDIBSECTION));
	m_SmallImages.Add((HICON)::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(134), IMAGE_ICON, 16, 16, LR_CREATEDIBSECTION));
	m_LargeImages.Create(32, 32, ILC_COLOR32 | ILC_MASK, 4, 0);
	m_LargeImages.SetBkColor(CLR_NONE);
	m_LargeImages.Add((HICON)::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(138), IMAGE_ICON, 32, 32, LR_CREATEDIBSECTION));
	m_LargeImages.Add((HICON)::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(137), IMAGE_ICON, 32, 32, LR_CREATEDIBSECTION));
	m_LargeImages.Add((HICON)::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(136), IMAGE_ICON, 32, 32, LR_CREATEDIBSECTION));
	m_LargeImages.Add((HICON)::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(134), IMAGE_ICON, 32, 32, LR_CREATEDIBSECTION));
	m_List.SetImageList(&m_LargeImages, LVSIL_NORMAL);
	m_List.SetImageList(&m_SmallImages, LVSIL_SMALL);
}

HTREEITEM CGDBEditTypeRecordLinkValueActivateDlg::InsertCategory(HTREEITEM hParent, CGDBEditCategory* pCategory)
{
	HTREEITEM hItem = m_Tree.GetChildItem(hParent);
	while (hItem)
	{
		if (pCategory == (CGDBEditCategory*)m_Tree.GetItemData(hItem))
			return hItem;
		hItem = m_Tree.GetNextSiblingItem(hItem);
	}
	int nImage = GetTreeImage(0);
	if (pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM)
		nImage = GetTreeImage(4);
	hItem = m_Tree.InsertItem(pCategory->GetName(), nImage, nImage, hParent, TVI_LAST);
	m_Tree.SetItemData(hItem, (DWORD_PTR)pCategory);
	m_Tree.Expand(hParent, TVE_EXPAND);
	UpdateTreeParent(hParent);
	return hItem;
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

void CGDBEditTypeRecordLinkValueActivateDlg::RestoreWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	rc.left = theApp.GetProfileInt(L"Dialogs\\RecordLink", L"Window.Left", rc.left);
	rc.right = theApp.GetProfileInt(L"Dialogs\\RecordLink", L"Window.Right", rc.right);
	rc.top = theApp.GetProfileInt(L"Dialogs\\RecordLink", L"Window.Top", rc.top);
	rc.bottom = theApp.GetProfileInt(L"Dialogs\\RecordLink", L"Window.Bottom", rc.bottom);
	SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	if (m_pSplitter)
	{
		float fRatio = theApp.GetProfileFloat(L"Dialogs\\RecordLink", L"Splitter", m_pSplitter->GetRatio());
		m_pSplitter->SetRatio(fRatio);
	}
	if (theApp.GetProfileInt(L"Dialogs\\RecordLink", L"Zoomed", FALSE))
		ShowWindow(SW_MAXIMIZE);
	int nMode = theApp.GetProfileInt(L"Dialogs\\RecordLink", L"ViewMode", LV_VIEW_TILE);
	if (nMode < LV_VIEW_ICON || nMode > LV_VIEW_TILE)
		nMode = LV_VIEW_TILE;
	if (m_bNewControls)
		m_List.SendMessage(LVM_SETVIEW, nMode);
	else
	{
		if (nMode == LV_VIEW_TILE)
			nMode = LVS_REPORT;
		m_List.ModifyStyle(LVS_TYPEMASK, nMode);
	}
	UpdateViewButton();
}

void CGDBEditTypeRecordLinkValueActivateDlg::SaveWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	if (!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(L"Dialogs\\RecordLink", L"Window.Left", rc.left);
		theApp.WriteProfileInt(L"Dialogs\\RecordLink", L"Window.Right", rc.right);
		theApp.WriteProfileInt(L"Dialogs\\RecordLink", L"Window.Top", rc.top);
		theApp.WriteProfileInt(L"Dialogs\\RecordLink", L"Window.Bottom", rc.bottom);
	}
	if (!IsIconic())
		theApp.WriteProfileInt(L"Dialogs\\RecordLink", L"Zoomed", IsZoomed() == TRUE);
	if (m_pSplitter)
		theApp.WriteProfileFloat(L"Dialogs\\RecordLink", L"Splitter", m_pSplitter->GetRatio());
	theApp.WriteProfileInt(L"Dialogs\\RecordLink", L"ViewMode", GetViewMode());
	SaveColumns();
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnCycleMode()
{
	int aModes[] = { LV_VIEW_LIST, LV_VIEW_TILE, LV_VIEW_LIST, LV_VIEW_DETAILS, LV_VIEW_ICON };
	int nMode = GetViewMode();
	if (nMode >= LV_VIEW_ICON && nMode <= LV_VIEW_TILE)
	{
		SaveColumns();
		if (m_bNewControls)
			m_List.SendMessage(LVM_SETVIEW, aModes[nMode]);
		else
		{
			int nNext = aModes[nMode];
			if (nNext == LV_VIEW_TILE)
				nNext = LVS_ICON;
			m_List.ModifyStyle(LVS_TYPEMASK, nNext);
		}
		UpdateViewButton();
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnTileMode()
{
	SaveColumns();
	if (m_bNewControls)
		m_List.SendMessage(LVM_SETVIEW, LV_VIEW_TILE);
	UpdateViewButton();
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnIconMode()
{
	SaveColumns();
	SetViewMode(LV_VIEW_ICON);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnListMode()
{
	SaveColumns();
	SetViewMode(LV_VIEW_LIST);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnDetailsMode()
{
	SetViewMode(LV_VIEW_DETAILS);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnOK()
{
	CString sPath;
	m_Path.GetWindowText(sPath);
	const wchar_t* szPath = sPath;
	m_pRecord = theApp.m_GDBEditMgr.FindRecord(szPath, NULL);
	if (!m_pRecord)
	{
		CString sError;
		sError.Format(L"The following record does not exist and cannot be used as a RecordLink value:\n\n%s", (const wchar_t*)sPath);
		MessageBox(sError, L"Invalid Record", MB_ICONERROR);
		return;
	}
	SaveRecordMRU(m_pRecord);
	CDialog::OnOK();
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnHeaderClick(NMHDR* pNotify, LRESULT* pResult)
{
	NMHEADER* pHeader = (NMHEADER*)pNotify;
	*pResult = 0;
	ClearSort();
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	switch (pHeader->iItem)
	{
	case 0:
		if (m_nSort == SORT_NAME)
		{
			m_nSort = SORT_NAME_REVERSE;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_NAME;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 1:
		if (m_nSort == SORT_COMMENT)
		{
			m_nSort = SORT_COMMENT_REVERSE;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_COMMENT;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}
	m_List.SortItems(CompareItems, (DWORD_PTR)this);
	m_List.GetHeaderCtrl()->SetItem(pHeader->iItem, &Item);
	m_List.SendMessage(LVM_SETSELECTEDCOLUMN, pHeader->iItem);
}

void CGDBEditTypeRecordLinkValueActivateDlg::InitList()
{
	CreateListImages();
	int nName = theApp.GetProfileInt(L"Dialogs\\RecordLink", L"ColumnName", 200);
	int nComment = theApp.GetProfileInt(L"Dialogs\\RecordLink", L"ColumnComment", 200);
	m_List.InsertColumn(0, L"Name", LVCFMT_LEFT, nName);
	m_List.InsertColumn(1, L"Comment", LVCFMT_LEFT, nComment);
	m_List.SetExtendedStyle(m_List.GetExtendedStyle() | LVS_EX_LABELTIP);
	if (m_bNewControls)
	{
		LVTILEVIEWINFO Info;
		Info.cbSize = sizeof(Info);
		Info.dwMask = LVTVIM_COLUMNS;
		Info.dwFlags = LVTVIF_AUTOSIZE;
		Info.cLines = 1;
		m_List.SendMessage(LVM_SETTILEVIEWINFO, 0, (LPARAM)&Info);
	}
}

// Shows a category (NULL: the root) and selects a record in it
void CGDBEditTypeRecordLinkValueActivateDlg::PopulateList(CGDBEditCategory* pCategory, CGDBEditRecord* pRecord)
{
	m_List.DeleteAllItems();
	ClearSort();
	int nSelected = -1;
	if (!pRecord)
		pRecord = m_pRecord;
	if (!pCategory)
	{
		HTREEITEM hItem = m_Tree.GetChildItem(m_hRoot);
		while (hItem)
		{
			CGDBEditCategory* pChild = (CGDBEditCategory*)m_Tree.GetItemData(hItem);
			if (pChild)
			{
				int nItem;
				if (pChild->m_dwFlags & CATEGORY_FLAG_SYSTEM)
				{
					const wchar_t* szName = pChild->GetName();
					nItem = m_List.InsertItem(m_List.GetItemCount(), szName, 1);
				}
				else
				{
					const wchar_t* szName = pChild->GetName();
					nItem = m_List.InsertItem(m_List.GetItemCount(), szName, 3);
				}
				m_List.SetItemText(nItem, 1, pChild->GetComment());
				m_List.SetItemData(nItem, (DWORD_PTR)new SItem(SItem::CATEGORY, pChild));
				SetTileColumns(nItem);
			}
			hItem = m_Tree.GetNextSiblingItem(hItem);
		}
	}
	else
	{
		for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		{
			CGDBEditCategory* pChild = pCategory->m_aCategories[i];
			if (pChild)
			{
				CGDBEditTypeRecordLinkData::TCategories::iterator it = std::find(m_pCategoryList->begin(), m_pCategoryList->end(), pChild);
				if (it == m_pCategoryList->end())
					continue;
				int nItem;
				if (pChild->m_dwFlags & CATEGORY_FLAG_SYSTEM)
				{
					const wchar_t* szName = pChild->GetName();
					nItem = m_List.InsertItem(m_List.GetItemCount(), szName, 1);
				}
				else
				{
					const wchar_t* szName = pChild->GetName();
					nItem = m_List.InsertItem(m_List.GetItemCount(), szName, 3);
				}
				m_List.SetItemText(nItem, 1, pChild->GetComment());
				m_List.SetItemData(nItem, (DWORD_PTR)new SItem(SItem::CATEGORY, pChild));
				SetTileColumns(nItem);
			}
		}
		for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
		{
			if (pCategory->m_aRecords[i])
			{
				const wchar_t* szName = pCategory->m_aRecords[i]->GetName();
				int nItem = m_List.InsertItem(m_List.GetItemCount(), szName, 0);
				m_List.SetItemText(nItem, 1, pCategory->m_aRecords[i]->GetComment());
				m_List.SetItemData(nItem, (DWORD_PTR)new SItem(SItem::RECORD, pCategory->m_aRecords[i]));
				SetTileColumns(nItem);
				if (pRecord == pCategory->m_aRecords[i])
				{
					m_List.SetItemState(nItem, LVIS_SELECTED, LVIS_SELECTED);
					nSelected = nItem;
					std::wstring sPath;
					theApp.m_GDBEditMgr.GetRecordPath(pRecord, sPath);
					m_Path.SetWindowText(sPath.c_str());
					m_OK.EnableWindow(TRUE);
				}
			}
		}
		if (nSelected != -1)
			m_List.EnsureVisible(nSelected, FALSE);
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnDestroy()
{
	CDialog::OnDestroy();
	SaveWindowPosition();
	if (m_pSplitter)
	{
		delete m_pSplitter;
		m_pSplitter = NULL;
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnTreeSelChanged(NMHDR* pNotify, LRESULT* pResult)
{
	*pResult = 0;
	CGDBEditCategory* pCategory = (CGDBEditCategory*)((NMTREEVIEW*)pNotify)->itemNew.lParam;
	m_pRecord = NULL;
	m_pCategory = pCategory;
	m_Toolbar.EnableButton(0x80da, pCategory != NULL);
	PopulateList(pCategory, NULL);
}

void CGDBEditTypeRecordLinkValueActivateDlg::SelectCategory(CGDBEditCategory* pCategory)
{
	HTREEITEM hItem = FindCategory(pCategory, TVI_ROOT);
	if (hItem)
		m_Tree.SelectItem(hItem);
	PopulateList(pCategory, NULL);
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnUpOneLevel()
{
	if (m_pCategory)
	{
		CGDBEditCategory* pCategory = m_pCategory->m_pParent;
		HTREEITEM hItem = FindCategory(pCategory, TVI_ROOT);
		if (hItem)
			m_Tree.SelectItem(hItem);
		m_pCategory = pCategory;
		PopulateList(pCategory, NULL);
		m_Toolbar.EnableButton(0x80da, pCategory != NULL);
	}
}

bool CGDBEditTypeRecordLinkValueActivateDlg::SelectRecord(CGDBEditRecord* pRecord, HTREEITEM hItem)
{
	if (hItem != TVI_ROOT)
	{
		CGDBEditCategory* pCategory = (CGDBEditCategory*)m_Tree.GetItemData(hItem);
		if (pCategory)
		{
			for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
			{
				if (pCategory->m_aRecords[i] == pRecord)
				{
					m_Tree.SelectItem(hItem);
					PopulateList(pCategory, pRecord);
					return true;
				}
			}
		}
	}
	HTREEITEM hChild = m_Tree.GetChildItem(hItem);
	while (hChild)
	{
		if (SelectRecord(pRecord, hChild))
			return true;
		hChild = m_Tree.GetNextSiblingItem(hChild);
	}
	return false;
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnListItemActivate(NMHDR* pNotify, LRESULT* pResult)
{
	*pResult = 0;
	SItem* pItem = (SItem*)m_List.GetItemData(((NMLISTVIEW*)pNotify)->iItem);
	if (pItem)
	{
		switch (pItem->GetType())
		{
		case SItem::CATEGORY:
			SelectCategory(pItem->GetCategory());
			break;
		case SItem::RECORD:
			m_pRecord = pItem->GetRecord();
			SaveRecordMRU(m_pRecord);
			EndDialog(IDOK);
			break;
		}
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::OnPathSelChange()
{
	CString sPath;
	int nItem = m_Path.GetCurSel();
	if (nItem == CB_ERR)
		return;
	m_Path.GetLBText(nItem, sPath);
	const wchar_t* szPath = sPath;
	CGDBEditRecord* pRecord = theApp.m_GDBEditMgr.FindRecord(szPath, NULL);
	SelectRecord(pRecord, TVI_ROOT);
}

// Adds a category with all its parents
void CGDBEditTypeRecordLinkValueActivateDlg::InsertPath(const wchar_t* szPath)
{
	std::vector<std::wstring> aNames;
	std::wstring sName;
	uint32 nLength = LTStrLen(szPath);
	for (uint32 i = 0; i < nLength; ++i)
	{
		wchar_t ch = szPath[i];
		switch (ch)
		{
		case L'/':
		case L'\\':
			aNames.push_back(sName);
			sName.resize(0);
			break;
		default:
			sName.push_back(ch);
			break;
		}
	}
	aNames.push_back(sName);
	HTREEITEM hItem = m_hRoot;
	std::wstring sPath;
	for (uint32 i = 0; i < aNames.size(); ++i)
	{
		if (!sPath.empty())
			sPath += L"/";
		sPath += aNames[i];
		hItem = InsertCategory(hItem, theApp.m_GDBEditMgr.FindCategory(sPath.c_str(), NULL));
	}
}

void CGDBEditTypeRecordLinkValueActivateDlg::PopulateTree()
{
#line 357
	LTASSERT(m_pCategoryList, "CGDBEditTypeRecordLinkValueActivateDlg::PopulateTree");
	if (!m_pCategoryList)
		return;
	const wchar_t* szDatabase = theApp.m_GDBEditMgr.GetDatabaseName();
	m_hRoot = m_Tree.InsertItem(szDatabase, GetTreeImage(3), GetTreeImage(3), TVI_ROOT, TVI_LAST);
	m_Tree.SetItemState(m_hRoot, 0xF0, 0xF0);
	std::wstring sPath;
	HWND hToolbar = m_Toolbar.m_hWnd;
	m_pCategory = NULL;
	::SendMessage(hToolbar, TB_ENABLEBUTTON, 0x80da, FALSE);
	for (uint32 i = 0; i < m_pCategoryList->size(); ++i)
	{
		CGDBEditCategory* pCategory = (*m_pCategoryList)[i];
		if (!pCategory)
			continue;
		sPath.resize(0);
		theApp.m_GDBEditMgr.GetCategoryPath(pCategory, sPath);
		const wchar_t* szPath = sPath.c_str();
		InsertPath(szPath);
	}
}

BOOL CGDBEditTypeRecordLinkValueActivateDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_pCategory = NULL;
	m_pSplitter = CreateSimpleSplitter(&m_Tree, &m_List, SSS_VERT | SSS_NOEDGE | SSS_CLIPCHILDREN);
	m_pSplitter->SetSize(4);
	m_pSplitter->SetRatio(0.3f);
	m_Tree.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_List.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_SizeGrip.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_OK.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Cancel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Clear.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	InitToolbar();
	InitTree();
	InitList();
	m_ViewMenu.LoadMenu(263);
	CRect rc;
	GetClientRect(&rc);
	RepositionControls(rc.Width(), rc.Height());
	RestoreWindowPosition();
	PopulateTree();
	std::wstring sPath;
	theApp.m_GDBEditMgr.GetRecordPath(m_pRecord, sPath);
	m_Path.AddString(sPath.c_str());
	LoadRecordMRU();
	if (!SelectRecord(m_pRecord, TVI_ROOT))
	{
		m_Tree.SelectItem(m_hRoot);
		PopulateList(NULL, NULL);
	}
	return TRUE;
}
