// MainFrm.cpp : implementation of the CMainFrame class
//

#include "stdafx.h"
#include "SpellEd.h"

#include "MainFrm.h"
#include "Splash.h"
#include "MPMenu.h"

extern CMPMenu g_Menu;

/////////////////////////////////////////////////////////////////////////////
// CMainFrame

IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CMDIFrameWnd)
	//{{AFX_MSG_MAP(CMainFrame)
	ON_WM_CLOSE()
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_WM_INITMENUPOPUP()
	ON_MESSAGE(WM_UNINITMENUPOPUP, OnUnInitMenuPopup)
	ON_WM_DRAWITEM()
	ON_WM_MEASUREITEM()
	ON_COMMAND_EX(ID_VIEW_SOURCECONTROL, OnViewBar)
	ON_UPDATE_COMMAND_UI(ID_VIEW_SOURCECONTROL, OnUpdateViewBar)
	ON_COMMAND_EX(ID_VIEW_STANDARD, OnViewBar)
	ON_UPDATE_COMMAND_UI(ID_VIEW_STANDARD, OnUpdateViewBar)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

static UINT indicators[] =
{
	ID_SEPARATOR,           // status line indicator
	ID_INDICATOR_CAPS,
	ID_INDICATOR_NUM,
	ID_INDICATOR_SCRL,
};

/////////////////////////////////////////////////////////////////////////////
// CMainFrame construction/destruction

CMainFrame::CMainFrame()
{
}

CMainFrame::~CMainFrame()
{
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CMDIFrameWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP |
		CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 1, 0, 1), ID_VIEW_STANDARD) ||
		!m_wndToolBar.LoadToolBar(IDR_MAINFRAME))
	{
		TRACE0("Failed to create toolbar\n");
		return -1;      // fail to create
	}
	m_wndToolBar.SetWindowText("Standard");

	if (!m_wndSourceControlBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP |
		CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 1, 0, 1), ID_VIEW_SOURCECONTROL) ||
		!m_wndSourceControlBar.LoadToolBar(IDR_SOURCECONTROL))
	{
		TRACE0("Failed to create toolbar\n");
		return -1;      // fail to create
	}
	m_wndSourceControlBar.SetWindowText("Source Control");

	if (!m_wndStatusBar.Create(this) ||
		!m_wndStatusBar.SetIndicators(indicators,
		  sizeof(indicators)/sizeof(UINT)))
	{
		TRACE0("Failed to create status bar\n");
		return -1;      // fail to create
	}

	EnableDocking(CBRS_ALIGN_ANY);

	HANDLE hToolBar = LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDB_TOOLBAR), IMAGE_BITMAP, 0, 0, 0);
	CBitmap bmToolBar;
	bmToolBar.Attach(hToolBar);
	m_ToolBarImages.Create(16, 16, ILC_COLOR24 | ILC_MASK, 12, 0);
	m_ToolBarImages.Add(&bmToolBar, RGB(255, 0, 255));
	m_wndToolBar.GetToolBarCtrl().SetImageList(&m_ToolBarImages);
	m_wndToolBar.BuildImages(0);
	m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
	DockControlBar(&m_wndToolBar);
	g_Menu.AddToolBar(&m_wndToolBar);

	HANDLE hSourceControl = LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_SOURCECONTROL), IMAGE_BITMAP, 0, 0, 0);
	CBitmap bmSourceControl;
	bmSourceControl.Attach(hSourceControl);
	m_SourceControlImages.Create(16, 16, ILC_COLOR24 | ILC_MASK, 12, 0);
	m_SourceControlImages.Add(&bmSourceControl, RGB(255, 0, 255));
	m_wndSourceControlBar.GetToolBarCtrl().SetImageList(&m_SourceControlImages);
	m_wndSourceControlBar.BuildImages(0);
	m_wndSourceControlBar.EnableDocking(CBRS_ALIGN_ANY);
	DockControlBarLeftOf(&m_wndSourceControlBar, &m_wndToolBar);
	g_Menu.AddToolBar(&m_wndSourceControlBar);

	// Create the dialog bar on the side

	m_dlgBar.Create(this, IDD_DLGBAR, WS_VISIBLE | WS_CLIPCHILDREN | CBRS_LEFT, 0x1234);
	m_dlgBar.Init();

	// CG: The following line was added by the Splash Screen component.
	CSplashWnd::ShowSplashScreen(this);
	return 0;
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	return CMDIFrameWnd::PreCreateWindow(cs);
}

// Docks a bar in the row of another one, after the example in the MFC documentation
bool CMainFrame::DockControlBarLeftOf(CControlBar *pBar, CControlBar *pLeftOf)
{
	CRect rect;
	DWORD dw;
	UINT n;

	// get MFC to adjust the dimensions of all docked ToolBars
	// so that GetWindowRect will be accurate
	RecalcLayout();
	pLeftOf->GetWindowRect(&rect);
	rect.OffsetRect(1, 0);
	dw = pLeftOf->GetBarStyle();
	n = 0;
	if (dw & CBRS_ALIGN_TOP)
		n = AFX_IDW_DOCKBAR_TOP;
	else if (dw & CBRS_ALIGN_BOTTOM)
		n = AFX_IDW_DOCKBAR_BOTTOM;
	else if (dw & CBRS_ALIGN_LEFT)
		n = AFX_IDW_DOCKBAR_LEFT;
	else if (dw & CBRS_ALIGN_RIGHT)
		n = AFX_IDW_DOCKBAR_RIGHT;

	// When we take the default parameters on rect, DockControlBar will dock
	// each Toolbar on a seperate line.  By calculating a rectangle, we
	// are simulating a Toolbar being dragged to that location and docked.
	DockControlBar(pBar, n, &rect);
	return true;
}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame diagnostics

#ifdef _DEBUG
void CMainFrame::AssertValid() const
{
	CMDIFrameWnd::AssertValid();
}

void CMainFrame::Dump(CDumpContext& dc) const
{
	CMDIFrameWnd::Dump(dc);
}

#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CMainFrame message handlers

void CMainFrame::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
	CMDIFrameWnd::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
	g_Menu.OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
}

LRESULT CMainFrame::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
	g_Menu.OnUnInitMenuPopup(wParam, lParam);
	return 0;
}

void CMainFrame::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	CMDIFrameWnd::OnDrawItem(nIDCtl, lpDrawItemStruct);
	g_Menu.OnDrawItem(nIDCtl, lpDrawItemStruct);
}

void CMainFrame::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct)
{
	g_Menu.OnMeasureItem(nIDCtl, lpMeasureItemStruct);
	CMDIFrameWnd::OnMeasureItem(nIDCtl, lpMeasureItemStruct);
}

void CMainFrame::OnSize(UINT nType, int cx, int cy) 
{
	CMDIFrameWnd::OnSize(nType, cx, cy);
	RecalcLayout();
}

BOOL CMainFrame::OnViewBar(UINT nID)
{
	CControlBar *pBar = GetControlBar(nID);
	if (pBar)
	{
		ShowControlBar(pBar, (pBar->GetStyle() & WS_VISIBLE) == 0, FALSE);
		return TRUE;
	}
	return FALSE;
}

void CMainFrame::OnUpdateViewBar(CCmdUI* pCmdUI)
{
	CControlBar *pBar = GetControlBar(pCmdUI->m_nID);
	if (pBar)
		pCmdUI->SetCheck((pBar->GetStyle() & WS_VISIBLE) != 0);
	else
		pCmdUI->ContinueRouting();
}

void CMainFrame::OnClose()
{
	int ret = MessageBox("Would you like to save your work before exiting?", "Save Work", MB_YESNOCANCEL | MB_ICONQUESTION);
	if (ret == IDCANCEL)
		return;

	if (ret == IDYES)
	{
		CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
		pApp->OnFileSave();
	}

	CMDIFrameWnd::OnClose();
}
