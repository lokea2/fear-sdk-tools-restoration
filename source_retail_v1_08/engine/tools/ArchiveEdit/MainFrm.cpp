#include "stdafx.h"
#include "resource.h"
#include <afxpriv.h>
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "ArchiveListView.h"
#include "ArchiveTreeView.h"
#include "ArchiveProgress.h"
#include "MainFrm.h"
#include "MPMenu.h"
#include "ThemeMgr.h"
#include "FileFilter.h"
#include "SimpleSplitter.h"
#include "resourceextensions.h"

#ifndef WM_UNINITMENUPOPUP
#define WM_UNINITMENUPOPUP	0x0125
#endif

// of MFC, not in its headers
void AFXAPI AfxCancelModes(HWND hWndRcvr);

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ON_COMMAND(ID_ARCHIVE_SAVE, OnFileSave)
	ON_UPDATE_COMMAND_UI(ID_ARCHIVE_SAVE, OnUpdateFileSave)
	ON_COMMAND(ID_ARCHIVE_SAVE_AS, OnFileSaveAs)
	ON_UPDATE_COMMAND_UI(ID_ARCHIVE_SAVE_AS, OnUpdateFileSaveAs)
	ON_WM_CREATE()
	ON_WM_DESTROY()
	ON_WM_CLOSE()
	ON_WM_INITMENUPOPUP()
	ON_MESSAGE(WM_UNINITMENUPOPUP, OnUnInitMenuPopup)
	ON_WM_DRAWITEM()
	ON_WM_MEASUREITEM()
	ON_WM_DROPFILES()
	ON_MESSAGE(WM_UPDATE_TITLE, OnUpdateTitle)
	ON_COMMAND(ID_VIEW_TILES, OnViewTiles)
	ON_UPDATE_COMMAND_UI(ID_VIEW_TILES, OnUpdateViewTiles)
	ON_COMMAND(ID_VIEW_ICONS, OnViewIcons)
	ON_UPDATE_COMMAND_UI(ID_VIEW_ICONS, OnUpdateViewIcons)
	ON_COMMAND(ID_VIEW_LIST, OnViewList)
	ON_UPDATE_COMMAND_UI(ID_VIEW_LIST, OnUpdateViewList)
	ON_COMMAND(ID_VIEW_DETAILS, OnViewDetails)
	ON_UPDATE_COMMAND_UI(ID_VIEW_DETAILS, OnUpdateViewDetails)
	ON_COMMAND(ID_ARRANGE_NAME, OnArrangeName)
	ON_UPDATE_COMMAND_UI(ID_ARRANGE_NAME, OnUpdateArrangeName)
	ON_COMMAND(ID_ARRANGE_TYPE, OnArrangeType)
	ON_UPDATE_COMMAND_UI(ID_ARRANGE_TYPE, OnUpdateArrangeType)
	ON_COMMAND(ID_ARRANGE_PACKED, OnArrangeCompressed)
	ON_UPDATE_COMMAND_UI(ID_ARRANGE_PACKED, OnUpdateArrangeCompressed)
	ON_COMMAND(ID_ARRANGE_SIZE, OnArrangeUncompressed)
	ON_UPDATE_COMMAND_UI(ID_ARRANGE_SIZE, OnUpdateArrangeUncompressed)
	ON_COMMAND(ID_ARRANGE_RATIO, OnArrangeRatio)
	ON_UPDATE_COMMAND_UI(ID_ARRANGE_RATIO, OnUpdateArrangeRatio)
	ON_COMMAND(ID_VIEW_CYCLE, OnViewCycle)
	ON_COMMAND(ID_REGISTER_FILES, OnRegisterFiles)
	ON_MESSAGE(WM_EXTRACT_BEGIN, OnExtractBegin)
	ON_MESSAGE(WM_EXTRACT_END, OnExtractEnd)
	ON_NOTIFY(TBN_DROPDOWN, AFX_IDW_TOOLBAR, OnViewDropDown)
END_MESSAGE_MAP()

static UINT indicators[] =
{
	ID_SEPARATOR,
	ID_INDICATOR_SIZE,
	ID_INDICATOR_FILES,
};

CMainFrame::CMainFrame()
	: m_ProgressDlg(NULL, NULL, NULL)
{
	m_pTreeView = NULL;
	m_pListView = NULL;
	m_pSplitter = NULL;
	m_bAccelerators = true;
}

CMainFrame::~CMainFrame()
{
	if(m_pSplitter)
	{
		delete m_pSplitter;
		m_pSplitter = NULL;
	}
}

bool CMainFrame::CreateListView(CCreateContext* pContext)
{
	m_pListView = (CArchiveListView*)RUNTIME_CLASS(CArchiveListView)->CreateObject();
	if(!m_pListView)
		return false;

	if(!m_pListView->Create(NULL, NULL, AFX_WS_DEFAULT_VIEW, CRect(0, 0, 0, 0), this, AFX_IDW_PANE_FIRST, pContext))
	{
		if(m_pListView)
			delete m_pListView;
		return false;
	}

	return true;
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	if(!CFrameWnd::PreCreateWindow(cs))
		return FALSE;

	cs.style &= ~(WS_VISIBLE | FWS_ADDTOTITLE);
	cs.dwExStyle &= ~(WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE);
	return TRUE;
}

void CMainFrame::OnClose()
{
	SaveBarState(_T("ControlBars\\MainBarState"));
	CFrameWnd::OnClose();
}

void CMainFrame::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
	CFrameWnd::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
	g_Menu.OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
}

LRESULT CMainFrame::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
	g_Menu.OnUnInitMenuPopup(wParam, lParam);
	return 0;
}

void CMainFrame::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	CFrameWnd::OnDrawItem(nIDCtl, lpDrawItemStruct);
	g_Menu.OnDrawItem(nIDCtl, lpDrawItemStruct);
}

void CMainFrame::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct)
{
	g_Menu.OnMeasureItem(nIDCtl, lpMeasureItemStruct);
	CFrameWnd::OnMeasureItem(nIDCtl, lpMeasureItemStruct);
}

void CMainFrame::OnFileOpen()
{
	std::wstring sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_Archive, eFileFilter_All);

	CFileDialog FileDialog(TRUE, RESEXT_UNICODE(RESEXT_ARCHIVE), NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, sFilter.c_str(), this);
	switch(FileDialog.DoModal())
	{
	case IDOK:
		{
			theApp.PumpMessages();
			theApp.OpenDocumentFile(FileDialog.GetPathName());
		}
		break;
	}
}

void CMainFrame::OnUpdateFileSave(CCmdUI* pCmdUI)
{
	CDocument* pDoc = GetActiveDocument();
	if(pDoc && pDoc->IsModified())
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}

void CMainFrame::OnFileSaveAs()
{
	CDocument* pDoc = GetActiveDocument();
	if(!pDoc)
		return;

	std::wstring sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_Archive, eFileFilter_All);

	CFileDialog FileDialog(FALSE, RESEXT_UNICODE(RESEXT_ARCHIVE), NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, sFilter.c_str(), this);
	switch(FileDialog.DoModal())
	{
	case IDOK:
		{
			theApp.PumpMessages();
			if(pDoc->DoSave(FileDialog.GetPathName(), TRUE))
				theApp.AddToRecentFileList(FileDialog.GetPathName());
		}
		break;
	}
}

void CMainFrame::OnUpdateFileSaveAs(CCmdUI* pCmdUI)
{
	if(!GetActiveDocument())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CMainFrame::OnDropFiles(HDROP hDropInfo)
{
	CFrameWnd::OnDropFiles(hDropInfo);
}

LRESULT CMainFrame::OnExtractEnd(WPARAM wParam, LPARAM lParam)
{
	m_ProgressDlg.EndDialog(0);

	CArchiveEditDoc* pDoc = (CArchiveEditDoc*)wParam;
	pDoc->GetArchiveTree()->Unadvise(m_dwProgressCookie);

	if(m_pProgress)
	{
		delete m_pProgress;
		m_pProgress = NULL;
	}

	return 0;
}

HRESULT CMainFrame::CancelExtract(bool bCancel, void* pUser)
{
	CArchiveEditDoc* pDoc = (CArchiveEditDoc*)pUser;
	if(pDoc && pDoc->GetArchiveTree())
		pDoc->GetArchiveTree()->SetCancel(bCancel ? VARIANT_TRUE : VARIANT_FALSE);

	return S_OK;
}

void CMainFrame::OnArrangeName()
{
	if(m_pListView)
		m_pListView->OnArrangeName();
}

void CMainFrame::OnUpdateArrangeName(CCmdUI* pCmdUI)
{
	if(m_pListView)
		m_pListView->OnUpdateArrangeName(pCmdUI);
}

void CMainFrame::OnArrangeType()
{
	if(m_pListView)
		m_pListView->OnArrangeType();
}

void CMainFrame::OnUpdateArrangeType(CCmdUI* pCmdUI)
{
	if(m_pListView)
		m_pListView->OnUpdateArrangeType(pCmdUI);
}

void CMainFrame::OnArrangeCompressed()
{
	if(m_pListView)
		m_pListView->OnArrangeCompressed();
}

void CMainFrame::OnUpdateArrangeCompressed(CCmdUI* pCmdUI)
{
	if(m_pListView)
		m_pListView->OnUpdateArrangeCompressed(pCmdUI);
}

void CMainFrame::OnArrangeUncompressed()
{
	if(m_pListView)
		m_pListView->OnArrangeUncompressed();
}

void CMainFrame::OnUpdateArrangeUncompressed(CCmdUI* pCmdUI)
{
	if(m_pListView)
		m_pListView->OnUpdateArrangeUncompressed(pCmdUI);
}

void CMainFrame::OnArrangeRatio()
{
	if(m_pListView)
		m_pListView->OnArrangeRatio();
}

void CMainFrame::OnUpdateArrangeRatio(CCmdUI* pCmdUI)
{
	if(m_pListView)
		m_pListView->OnUpdateArrangeRatio(pCmdUI);
}

void CMainFrame::OnRegisterFiles()
{
	theApp.RegisterFileTypes(true);
}

BOOL CMainFrame::PreTranslateMessage(MSG* pMsg)
{
	if(pMsg->message == WM_LBUTTONDOWN || pMsg->message == WM_NCLBUTTONDOWN)
		AfxCancelModes(pMsg->hwnd);

	if(CWnd::PreTranslateMessage(pMsg))
		return TRUE;

	// not while a name is edited
	if(m_bAccelerators && pMsg->message >= WM_KEYFIRST && pMsg->message <= WM_KEYLAST)
	{
		HACCEL hAccel = GetDefaultAccelerator();
		return hAccel != NULL && ::TranslateAccelerator(m_hWnd, hAccel, pMsg);
	}

	return FALSE;
}

// nothing: the application shows the frame itself
void CMainFrame::ActivateFrame(int nCmdShow)
{
}

LRESULT CMainFrame::OnUpdateTitle(WPARAM wParam, LPARAM lParam)
{
	OnUpdateFrameTitle(TRUE);
	return 0;
}

bool CMainFrame::CreateTreeView(CCreateContext* pContext)
{
	m_pTreeView = (CArchiveTreeView*)RUNTIME_CLASS(CArchiveTreeView)->CreateObject();
	if(!m_pTreeView)
		return false;

	if(!m_pTreeView->Create(NULL, NULL, AFX_WS_DEFAULT_VIEW, CRect(0, 0, 0, 0), this, AFX_IDW_PANE_FIRST + 1, pContext))
	{
		if(m_pTreeView)
			delete m_pTreeView;
		return false;
	}

	m_pTreeView->ModifyStyle(0, TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT | TVS_EDITLABELS | TVS_SHOWSELALWAYS | TVS_TRACKSELECT | TVS_INFOTIP, SWP_FRAMECHANGED);
	m_pTreeView->ModifyStyleEx(WS_EX_CLIENTEDGE, WS_EX_STATICEDGE, SWP_FRAMECHANGED);
	return true;
}

void CMainFrame::SaveWindowPosition()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	if(!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(_T("General"), _T("Window.Left"), rcWindow.left);
		theApp.WriteProfileInt(_T("General"), _T("Window.Right"), rcWindow.right);
		theApp.WriteProfileInt(_T("General"), _T("Window.Top"), rcWindow.top);
		theApp.WriteProfileInt(_T("General"), _T("Window.Bottom"), rcWindow.bottom);
	}

	if(!IsIconic())
		theApp.WriteProfileInt(_T("General"), _T("Zoomed"), IsZoomed() == TRUE);

	if(m_pSplitter)
		theApp.WriteProfileFloat(_T("General"), _T("Splitter.TreeList"), m_pSplitter->GetRatio());
}

void CMainFrame::RestoreWindowPosition()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	rcWindow.left = theApp.GetProfileInt(_T("General"), _T("Window.Left"), rcWindow.left);
	rcWindow.right = theApp.GetProfileInt(_T("General"), _T("Window.Right"), rcWindow.right);
	rcWindow.top = theApp.GetProfileInt(_T("General"), _T("Window.Top"), rcWindow.top);
	rcWindow.bottom = theApp.GetProfileInt(_T("General"), _T("Window.Bottom"), rcWindow.bottom);
	SetWindowPos(NULL, rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(), SWP_NOZORDER);

	if(theApp.GetProfileInt(_T("General"), _T("Zoomed"), FALSE))
		theApp.m_nCmdShow = SW_SHOWMAXIMIZED;
}

void CMainFrame::OnDestroy()
{
	SaveWindowPosition();
	CFrameWnd::OnDestroy();
}

void CMainFrame::OnFileSave()
{
	CDocument* pDoc = GetActiveDocument();
	if(!pDoc)
		return;

	if(pDoc->GetPathName().IsEmpty())
		OnFileSaveAs();
	else
		pDoc->DoSave(pDoc->GetPathName(), TRUE);
}

LRESULT CMainFrame::OnExtractBegin(WPARAM wParam, LPARAM lParam)
{
	CArchiveEditDoc* pDoc = (CArchiveEditDoc*)wParam;
	if(!pDoc)
		return E_POINTER;

	if(!pDoc->GetArchiveTree())
		return E_FAIL;

	pDoc->GetArchiveTree()->ClearCancel();

	m_ProgressDlg.m_sTitle = _T("Extract");
	m_ProgressDlg.m_Context.m_bCancel = false;
	CProgressExDlg* pProgressDlg = &m_ProgressDlg;
	pProgressDlg->SetCancelFn(CancelExtract, pDoc);

	m_pProgress = new CArchiveExEvents(&m_ProgressDlg.m_Context);
	HRESULT hResult = pDoc->GetArchiveTree()->Advise(m_pProgress, &m_dwProgressCookie);
	if(FAILED(hResult))
		return hResult;

	pProgressDlg->DoModal();
	return 0;
}

void CMainFrame::OnUpdateViewTiles(CCmdUI* pCmdUI)
{
	if(!m_pListView)
		return;

	if(m_pListView->m_bComCtl6)
	{
		pCmdUI->Enable(TRUE);
		pCmdUI->SetCheck(m_pListView->SendMessage(LVM_GETVIEW) == LV_VIEW_TILE);
	}
	else
		pCmdUI->Enable(FALSE);
}

void CMainFrame::OnUpdateViewIcons(CCmdUI* pCmdUI)
{
	if(!m_pListView)
		return;

	if(m_pListView->m_bComCtl6)
		pCmdUI->SetCheck(m_pListView->SendMessage(LVM_GETVIEW) == LV_VIEW_ICON);
	else
		pCmdUI->SetCheck((m_pListView->GetStyle() & LVS_TYPEMASK) == LV_VIEW_ICON);
}

void CMainFrame::OnUpdateViewList(CCmdUI* pCmdUI)
{
	if(!m_pListView)
		return;

	if(m_pListView->m_bComCtl6)
		pCmdUI->SetCheck(m_pListView->SendMessage(LVM_GETVIEW) == LV_VIEW_LIST);
	else
		pCmdUI->SetCheck((m_pListView->GetStyle() & LVS_TYPEMASK) == LV_VIEW_LIST);
}

void CMainFrame::OnUpdateViewDetails(CCmdUI* pCmdUI)
{
	if(!m_pListView)
		return;

	if(m_pListView->m_bComCtl6)
		pCmdUI->SetCheck(m_pListView->SendMessage(LVM_GETVIEW) == LV_VIEW_DETAILS);
	else
		pCmdUI->SetCheck((m_pListView->GetStyle() & LVS_TYPEMASK) == LV_VIEW_DETAILS);
}

void CMainFrame::OnViewDropDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMTOOLBAR* pToolBar = (NMTOOLBAR*)pNMHDR;
	*pResult = TBDDRET_DEFAULT;

	switch(pToolBar->iItem)
	{
	case ID_VIEW_CYCLE:
		{
			CMenu* pPopup = m_ViewMenu.GetSubMenu(0);
			CRect rcButton;
			m_wndToolBar.GetToolBarCtrl().GetRect(pToolBar->iItem, &rcButton);
			m_wndToolBar.ClientToScreen(&rcButton);
			pPopup->TrackPopupMenu(TPM_VERTICAL, rcButton.left, rcButton.bottom, this, &rcButton);
		}
		break;
	}
}

void CMainFrame::UpdateViewButton()
{
	TBBUTTONINFO ButtonInfo = { 0 };

	// the pictures for LV_VIEW_ICON ... LV_VIEW_TILE
	int nImages[] = { 11, 13, 12, 12, 10 };

	if(!m_pListView)
		return;

	int nMode = m_pListView->GetViewMode();
	if(nMode >= LV_VIEW_ICON && nMode <= LV_VIEW_TILE)
	{
		ButtonInfo.cbSize = sizeof(ButtonInfo);
		ButtonInfo.dwMask = TBIF_IMAGE;
		ButtonInfo.iImage = nImages[nMode];
		m_wndToolBar.GetToolBarCtrl().SetButtonInfo(ID_VIEW_CYCLE, &ButtonInfo);
	}
}

void CMainFrame::OnUpdateFrameTitle(BOOL bAddToTitle)
{
	CString sTitle = GetTitle();

	CDocument* pDoc = GetActiveDocument();
	if(pDoc && bAddToTitle)
	{
		sTitle += _T(" [");
		sTitle += pDoc->GetTitle();
		if(pDoc->IsModified())
			sTitle += _T("*]");
		else
			sTitle += _T("]");
	}

	SetWindowText(sTitle);
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if(CFrameWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	if(!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 1, 0, 1)) || !m_wndToolBar.LoadToolBar(IDR_MAINFRAME))
		return -1;
	m_wndToolBar.SetWindowText(_T("Standard"));
	m_wndToolBar.GetToolBarCtrl().SetExtendedStyle(m_wndToolBar.GetToolBarCtrl().GetExtendedStyle() | TBSTYLE_EX_DRAWDDARROWS);
	m_wndToolBar.SetButtonStyle(m_wndToolBar.CommandToIndex(ID_VIEW_CYCLE), m_wndToolBar.GetButtonStyle(m_wndToolBar.CommandToIndex(ID_VIEW_CYCLE)) | TBSTYLE_DROPDOWN);

	// never shown, it gives the pictures of the menu
	if(!m_wndViewBar.CreateEx(this, TBSTYLE_FLAT | TBSTYLE_TRANSPARENT, WS_CHILD | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 1, 0, 1), IDR_VIEWS) || !m_wndViewBar.LoadToolBar(IDR_VIEWS))
		return 0;
	m_wndViewBar.SetWindowText(_T("View"));

	if(!m_wndStatusBar.Create(this) || !m_wndStatusBar.SetIndicators(indicators, sizeof(indicators) / sizeof(UINT)))
		return -1;
	m_wndStatusBar.ModifyStyle(0, SBARS_TOOLTIPS, SWP_FRAMECHANGED);
	m_wndStatusBar.SetPaneInfo(1, ID_INDICATOR_SIZE, SBPS_NORMAL, 100);
	m_wndStatusBar.SetPaneInfo(2, ID_INDICATOR_FILES, SBPS_NORMAL, 100);

	EnableDocking(CBRS_ALIGN_ANY);

	HBITMAP hToolBarBitmap = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDB_TOOLBAR), IMAGE_BITMAP, 0, 0, 0);
	CBitmap ToolBarBitmap;
	ToolBarBitmap.Attach(hToolBarBitmap);
	m_ToolBarImages.Create(16, 16, ILC_COLOR24 | ILC_MASK, 14, 0);
	m_ToolBarImages.Add(&ToolBarBitmap, RGB(255, 0, 255));
	ToolBarBitmap.Detach();
	DeleteObject(hToolBarBitmap);
	m_wndToolBar.GetToolBarCtrl().SetImageList(&m_ToolBarImages);
	m_wndToolBar.BuildImages(0);
	m_wndToolBar.EnableDocking(CBRS_ALIGN_TOP | CBRS_ALIGN_BOTTOM);
	DockControlBar(&m_wndToolBar);

	HBITMAP hViewBarBitmap = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_VIEWS), IMAGE_BITMAP, 0, 0, 0);
	CBitmap ViewBarBitmap;
	ViewBarBitmap.Attach(hViewBarBitmap);
	m_ViewBarImages.Create(16, 16, ILC_COLOR24 | ILC_MASK, 4, 0);
	m_ViewBarImages.Add(&ViewBarBitmap, RGB(255, 0, 255));
	m_wndViewBar.GetToolBarCtrl().SetImageList(&m_ViewBarImages);
	m_wndViewBar.BuildImages(0);
	ViewBarBitmap.Detach();
	DeleteObject(hViewBarBitmap);

	g_Menu.AddToolBar(&m_wndToolBar);
	g_Menu.AddToolBar(&m_wndViewBar);
	m_ViewMenu.LoadMenu(IDR_VIEWS);

	RestoreWindowPosition();
	LoadBarState(_T("ControlBars\\MainBarState"));

	m_DropTarget.Register(this);
	UpdateViewButton();
	return 0;
}

BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext)
{
	if(!CreateTreeView(pContext))
		return FALSE;
	if(!CreateListView(pContext))
		return FALSE;

	m_pSplitter = CreateSimpleSplitter(m_pTreeView, m_pListView, SSS_VERT | SSS_NOEDGE | SSS_NOTIFYPARENT);
	m_pSplitter->SetSize(4);
	float fRatio = theApp.GetProfileFloat(_T("General"), _T("Splitter.TreeList"), 0.3f);
	m_pSplitter->SetRatio(fRatio);
	return TRUE;
}

void CMainFrame::OnViewTiles()
{
	if(!m_pListView)
		return;

	m_pListView->SaveViewMode();
	if(m_pListView->m_bComCtl6)
		m_pListView->SendMessage(LVM_SETVIEW, LV_VIEW_TILE);
	UpdateViewButton();
}

void CMainFrame::OnViewIcons()
{
	if(!m_pListView)
		return;

	m_pListView->SaveViewMode();
	m_pListView->SetViewMode(LV_VIEW_ICON);
	UpdateViewButton();
}

void CMainFrame::OnViewList()
{
	if(!m_pListView)
		return;

	m_pListView->SaveViewMode();
	m_pListView->SetViewMode(LV_VIEW_LIST);
	UpdateViewButton();
}

void CMainFrame::OnViewDetails()
{
	if(!m_pListView)
		return;

	m_pListView->SaveViewMode();
	m_pListView->SetViewMode(LV_VIEW_DETAILS);
	UpdateViewButton();
}

void CMainFrame::OnViewCycle()
{
	// what follows LV_VIEW_ICON ... LV_VIEW_TILE
	int nNext[] = { LV_VIEW_LIST, LV_VIEW_TILE, LV_VIEW_LIST, LV_VIEW_DETAILS, LV_VIEW_ICON };

	if(!m_pListView)
		return;

	int nMode = m_pListView->GetViewMode();
	if(nMode >= LV_VIEW_ICON && nMode <= LV_VIEW_TILE)
	{
		m_pListView->SaveViewMode();
		if(m_pListView->m_bComCtl6)
		{
			m_pListView->SendMessage(LVM_SETVIEW, nNext[nMode]);
		}
		else
		{
			int nStyle = nNext[nMode];
			if(nStyle == LV_VIEW_TILE)
				nStyle = LV_VIEW_ICON;
			m_pListView->ModifyStyle(LVS_TYPEMASK, nStyle);
		}
		UpdateViewButton();
	}
}

// CWnd::RepositionBars, but the pane is shared by the two views and the splitter
void CMainFrame::RepositionViews(UINT nIDFirst, UINT nIDLast, UINT nIDLeftOver, UINT nFlags, LPRECT lpRectParam, LPCRECT lpRectClient, BOOL bStretch)
{
	AFX_SIZEPARENTPARAMS layout;
	HWND hWndLeftOver = NULL;

	layout.bStretch = bStretch;
	layout.sizeTotal.cx = layout.sizeTotal.cy = 0;
	if(lpRectClient != NULL)
		layout.rect = *lpRectClient;
	else
		GetClientRect(&layout.rect);

	if((nFlags & ~reposNoPosLeftOver) != reposQuery)
		layout.hDWP = ::BeginDeferWindowPos(8);
	else
		layout.hDWP = NULL;

	for(HWND hWndChild = ::GetTopWindow(m_hWnd); hWndChild != NULL; hWndChild = ::GetNextWindow(hWndChild, GW_HWNDNEXT))
	{
		UINT nIDC = (UINT)(WORD)::GetDlgCtrlID(hWndChild);
		CWnd* pWnd = CWnd::FromHandlePermanent(hWndChild);
		if(nIDC == nIDLeftOver)
			hWndLeftOver = hWndChild;
		else if(nIDC >= nIDFirst && nIDC <= nIDLast && pWnd != NULL)
			::SendMessage(hWndChild, WM_SIZEPARENT, 0, (LPARAM)&layout);
	}

	if((nFlags & ~reposNoPosLeftOver) == reposQuery)
	{
		if(bStretch)
			::CopyRect(lpRectParam, &layout.rect);
		else
		{
			lpRectParam->left = lpRectParam->top = 0;
			lpRectParam->right = layout.sizeTotal.cx;
			lpRectParam->bottom = layout.sizeTotal.cy;
		}
		return;
	}

	if(nIDLeftOver != 0 && hWndLeftOver != NULL)
	{
		CWnd* pLeftOver = CWnd::FromHandle(hWndLeftOver);
		if((nFlags & ~reposNoPosLeftOver) == reposExtra)
		{
			layout.rect.left += lpRectParam->left;
			layout.rect.top += lpRectParam->top;
			layout.rect.right -= lpRectParam->right;
			layout.rect.bottom -= lpRectParam->bottom;
		}

		if(m_pSplitter)
		{
			CRect rcViews;
			CopyRect(&rcViews, &layout.rect);
			if(CThemeMgr::IsAppThemed())
				rcViews.bottom++;
			m_pSplitter->RecalcLayout(&rcViews, NULL);

			CRect rcTree;
			m_pTreeView->GetWindowRect(&rcTree);
			ScreenToClient(&rcTree);
			layout.rect.left = rcTree.right + m_pSplitter->GetSize();
		}

		if((nFlags & reposNoPosLeftOver) != reposNoPosLeftOver)
			pLeftOver->CalcWindowRect(&layout.rect);
	}

	if(layout.hDWP)
		::EndDeferWindowPos(layout.hDWP);
}

// CFrameWnd::RecalcLayout with RepositionViews
void CMainFrame::RecalcLayout(BOOL bNotify)
{
	if(m_bInRecalcLayout)
		return;

	m_bInRecalcLayout = TRUE;
	m_nIdleFlags &= ~(idleLayout | idleNotify);

	if(GetStyle() & FWS_SNAPTOBARS)
	{
		CRect rect(0, 0, 32767, 32767);
		RepositionViews(0, 0xffff, AFX_IDW_PANE_FIRST, reposQuery, &rect, &rect, FALSE);
		RepositionViews(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder, &rect, TRUE);
		CalcWindowRect(&rect);
		SetWindowPos(NULL, 0, 0, rect.Width(), rect.Height(), SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOZORDER);
	}
	else
		RepositionViews(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder, NULL, TRUE);

	m_bInRecalcLayout = FALSE;
}
