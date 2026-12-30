#include "stdafx.h"
#include "GDBEdit.h"
#include "MainFrm.h"
#include "MPMenu.h"
#include "ThemeMgr.h"
#include "BuildDlg.h"
#include "SourceControlSearchDlg.h"
#include "CompareRecordsDlg.h"
#include "DeferredAttribDlg.h"
#include "DeferredModifiedDlg.h"
#include "FindReplaceDlg.h"
#include "FindTextDlg.h"
#include "SettingsBaseDlg.h"
#include "SettingsGeneralDlg.h"
#include "SettingsBuildDlg.h"
#include "SettingsDatabaseDlg.h"
#include "GDBEditDoc.h"
#include "GDBEditListView.h"
#include "GDBEditTreeView.h"
#include "GDBEditHtmlView.h"
#include "FileFilter.h"
extern CMPMenu g_Menu;
#include <afxpriv.h>

void AFXAPI AfxCancelModes(HWND hWndRcvr);

IMPLEMENT_DYNCREATE(CMainFrame, CBaseFrame)
BEGIN_MESSAGE_MAP(CMainFrame,CBaseFrame)
    ON_WM_CREATE()
    ON_COMMAND(ID_FILE_OPEN,OnFileOpen)
    ON_WM_CLOSE()
    ON_WM_ERASEBKGND()
    ON_MESSAGE(SSM_MOVED,OnSplitterMoved)
    ON_COMMAND(32771,OnUnused)
    ON_COMMAND(32773,OnUnused)
    ON_COMMAND(32774,OnUnused)
    ON_COMMAND(32956,OnCompile)
    ON_UPDATE_COMMAND_UI(32956,OnUpdateDatabaseOpen)
    ON_COMMAND(32958,OnCompileForGame)
    ON_UPDATE_COMMAND_UI(32958,OnUpdateDatabaseOpen)
    ON_COMMAND(33000,OnCompileOverrides)
    ON_UPDATE_COMMAND_UI(33000,OnUpdateDatabaseOpen)
    ON_COMMAND(32779,OnSettings)
    ON_COMMAND_EX(32967,OnToolbarCheck)
    ON_UPDATE_COMMAND_UI(32967,OnUpdateToolbarCheck)
    ON_COMMAND(33002,OnSaveDependencies)
    ON_UPDATE_COMMAND_UI(33002,OnUpdateDatabaseOpen)
    ON_COMMAND(32892,OnValidate)
    ON_UPDATE_COMMAND_UI(32892,OnUpdateDatabaseOpen)
    ON_NOTIFY(TBN_DROPDOWN,AFX_IDW_TOOLBAR,OnToolBarDropDown)
    ON_COMMAND(32911,OnFindReplace)
    ON_UPDATE_COMMAND_UI(32911,OnUpdateDatabaseOpen)
    ON_COMMAND(32917,OnFindText)
    ON_UPDATE_COMMAND_UI(32917,OnUpdateDatabaseOpen)
    ON_COMMAND(32920,OnCompareRecords)
    ON_UPDATE_COMMAND_UI(32920,OnUpdateDatabaseOpen)
    ON_COMMAND(32949,OnDeferredAttributes)
    ON_UPDATE_COMMAND_UI(32949,OnUpdateDatabaseOpen)
    ON_COMMAND(32959,OnModifiedAttributes)
    ON_UPDATE_COMMAND_UI(32959,OnUpdateDatabaseOpen)
    ON_WM_DESTROY()
    ON_WM_INITMENUPOPUP()
    ON_COMMAND(32844,OnSubmitAll)
    ON_UPDATE_COMMAND_UI(32844,OnUpdateSourceControl)
    ON_COMMAND(32845,OnUndoCheckOutAll)
    ON_UPDATE_COMMAND_UI(32845,OnUpdateSourceControl)
    ON_COMMAND(32955,OnSourceControlSearch)
    ON_UPDATE_COMMAND_UI(32955,OnUpdateSourceControl)
    ON_COMMAND(32842,OnGetLatest)
    ON_UPDATE_COMMAND_UI(32842,OnUpdateGetLatest)
    ON_COMMAND(32939,OnSync)
    ON_UPDATE_COMMAND_UI(32939,OnUpdateSync)
    ON_COMMAND(32997,OnRefresh)
    ON_UPDATE_COMMAND_UI(32997,OnUpdateDatabaseOpen)
END_MESSAGE_MAP()
CMainFrame::CMainFrame()
{
    m_dwFlags = 0;
    m_dwViewMode = 5;
    m_pTreeSplitter = NULL;
    m_pListSplitter = NULL;
    m_pHtmlView = NULL;
    m_pListView = NULL;
    m_pTreeView = NULL;
}
CMainFrame::~CMainFrame()
{
    if(m_pTreeSplitter)
    {
        delete m_pTreeSplitter;
        m_pTreeSplitter = NULL;
    }
    if(m_pListSplitter)
    {
        delete m_pListSplitter;
        m_pListSplitter = NULL;
    }
}
BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
    if(!CFrameWnd::PreCreateWindow(cs))
        return FALSE;
    cs.style &= ~(WS_VISIBLE | FWS_ADDTOTITLE);
    cs.dwExStyle &= ~(WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE);
    return TRUE;
}
BOOL CMainFrame::PreTranslateMessage(MSG* pMsg)
{
    if(pMsg->message == WM_LBUTTONDOWN || pMsg->message == WM_NCLBUTTONDOWN)
        AfxCancelModes(pMsg->hwnd);
    if(CWnd::PreTranslateMessage(pMsg))
        return TRUE;
    if(m_dwFlags & MAINFRAME_EDIT_LABEL)
        return FALSE;
    if(pMsg->message >= WM_KEYFIRST && pMsg->message <= 0x0109)	// WM_KEYLAST of the later platform SDK
    {
        HACCEL hAccel = GetDefaultAccelerator();
        if(hAccel && TranslateAccelerator(m_hWnd,hAccel,pMsg))
            return TRUE;
    }
    return FALSE;
}
bool CMainFrame::CreateTreeView(CCreateContext* pContext)
{
    m_pTreeView = (CView*)RUNTIME_CLASS(CGDBEditTreeView)->CreateObject();
    if(!m_pTreeView)
        return false;
    if(!m_pTreeView->Create(NULL,NULL,WS_CHILD | WS_VISIBLE | WS_BORDER,CRect(0,0,0,0),this,AFX_IDW_PANE_FIRST+2,pContext))
    {
        delete m_pTreeView;
        return false;
    }
    m_pTreeView->ModifyStyle(0,0xA2B,SWP_FRAMECHANGED);
    CThemeMgr::DisableTheme(m_pTreeView);
    return true;
}
bool CMainFrame::CreateSplitters()
{
    m_pTreeSplitter = CreateSimpleSplitter(m_pTreeView,m_pListView,70);
    m_pTreeSplitter->SetSize(4);
    float fRatio = theApp.GetProfileFloat(L"General", L"Splitter.TreeView", 0.3f);
    m_pTreeSplitter->SetRatio(fRatio);
    m_pListSplitter = CreateSimpleSplitter(m_pListView,m_pHtmlView,37);
    m_pListSplitter->SetSize(4);
    fRatio = theApp.GetProfileFloat(L"General", L"Splitter.ListView", 0.8f);
    m_pListSplitter->SetRatio(fRatio);
    RecalcLayout();
    return true;
}
BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext)
{
    CFrameWnd::OnCreateClient(lpcs,pContext);
    m_pListView = (CView*)GetDlgItem(AFX_IDW_PANE_FIRST);
    if(!m_pListView)
        return FALSE;
    m_pListView->ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    if(!CreateHtmlView(pContext))
        return FALSE;
    if(!CreateTreeView(pContext))
        return FALSE;
    CreateSplitters();
    return TRUE;
}
void CMainFrame::SaveWindowPosition()
{
    CRect rcWindow;
    GetWindowRect(&rcWindow);
    if(!IsZoomed() && !IsIconic())
    {
        theApp.WriteProfileInt(L"General", L"Window.Left", rcWindow.left);
        theApp.WriteProfileInt(L"General", L"Window.Right", rcWindow.right);
        theApp.WriteProfileInt(L"General", L"Window.Top", rcWindow.top);
        theApp.WriteProfileInt(L"General", L"Window.Bottom", rcWindow.bottom);
    }
    if(!IsIconic())
        theApp.WriteProfileInt(L"General", L"Zoomed", IsZoomed() == TRUE);
    if(m_pTreeSplitter)
        theApp.WriteProfileFloat(L"General", L"Splitter.TreeView", m_pTreeSplitter->GetRatio());
    if(m_pListSplitter)
        theApp.WriteProfileFloat(L"General", L"Splitter.ListView", m_pListSplitter->GetRatio());
}
void CMainFrame::RestoreWindowPosition()
{
    CRect rcWindow;
    GetWindowRect(&rcWindow);
    rcWindow.left = theApp.GetProfileInt(L"General", L"Window.Left", rcWindow.left);
    rcWindow.right = theApp.GetProfileInt(L"General", L"Window.Right", rcWindow.right);
    rcWindow.top = theApp.GetProfileInt(L"General", L"Window.Top", rcWindow.top);
    rcWindow.bottom = theApp.GetProfileInt(L"General", L"Window.Bottom", rcWindow.bottom);
    SetWindowPos(NULL,rcWindow.left,rcWindow.top,rcWindow.Width(),rcWindow.Height(),SWP_NOZORDER);
    if(!theApp.m_bSilent)
    {
        if(theApp.GetProfileInt(L"General", L"Zoomed", FALSE))
            AfxGetApp()->m_nCmdShow = SW_SHOWMAXIMIZED;
        else
            AfxGetApp()->m_nCmdShow = SW_SHOW;
    }
}

bool CMainFrame::CreateStatusBar()
{
    static UINT Indicators[] = {ID_SEPARATOR,ID_INDICATOR_CAPS,ID_INDICATOR_NUM,137};
    if(!m_wndStatusBar.CreateEx(this,0,WS_CHILD|WS_VISIBLE|CBRS_BOTTOM,AFX_IDW_STATUS_BAR) ||
        !m_wndStatusBar.SetIndicators(Indicators,4))
        return false;
    CThemeMgr::DisableTheme(&m_wndStatusBar);
    return true;
}
bool CMainFrame::DockControlBarLeftOf(CControlBar* pBar,CControlBar* pLeftOf)
{
    RecalcLayout();
    CRect rcBar;
    pLeftOf->GetWindowRect(&rcBar);
    rcBar.OffsetRect(1,0);
    DWORD dwStyle = pLeftOf->GetBarStyle();
    UINT nDockBarID = 0;
    if(dwStyle & CBRS_ALIGN_TOP)
        nDockBarID = AFX_IDW_DOCKBAR_TOP;
    else if(dwStyle & CBRS_ALIGN_BOTTOM)
        nDockBarID = AFX_IDW_DOCKBAR_BOTTOM;
    else if(dwStyle & CBRS_ALIGN_LEFT)
        nDockBarID = AFX_IDW_DOCKBAR_LEFT;
    else if(dwStyle & CBRS_ALIGN_RIGHT)
        nDockBarID = AFX_IDW_DOCKBAR_RIGHT;
    DockControlBar(pBar,nDockBarID,&rcBar);
    return true;
}
bool CMainFrame::CreateToolBars()
{
    DWORD dwCtrlStyle = TBSTYLE_FLAT | TBSTYLE_TRANSPARENT;
    DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC;
    if(!m_wndToolBar.CreateEx(this,dwCtrlStyle,dwStyle,CRect(0,1,0,1),AFX_IDW_TOOLBAR) ||
        !m_wndToolBar.LoadToolBar(128))
        return false;
    m_wndToolBar.SetWindowText(L"Standard");
    if(!m_wndSourceToolbar.CreateEx(this,dwCtrlStyle,dwStyle,CRect(0,1,0,1),32967) ||
        !m_wndSourceToolbar.LoadToolBar(253))
        return false;
    m_wndSourceToolbar.SetWindowText(L"Source Control");
    if(!m_wndViewToolbar.CreateEx(this,dwCtrlStyle,dwStyle & ~WS_VISIBLE,CRect(0,1,0,1),32968) ||
        !m_wndViewToolbar.LoadToolBar(264))
        return false;
    m_wndViewToolbar.SetWindowText(L"View");
    HBITMAP hStandard=(HBITMAP)LoadImage(AfxGetInstanceHandle(),MAKEINTRESOURCE(255),IMAGE_BITMAP,0,0,0);
    HBITMAP hSource=(HBITMAP)LoadImage(AfxGetInstanceHandle(),MAKEINTRESOURCE(256),IMAGE_BITMAP,0,0,0);
    HBITMAP hView=(HBITMAP)LoadImage(AfxGetInstanceHandle(),MAKEINTRESOURCE(259),IMAGE_BITMAP,0,0,0);
    CBitmap StandardBitmap;
    StandardBitmap.Attach(hStandard);
    CBitmap SourceBitmap;
    SourceBitmap.Attach(hSource);
    CBitmap ViewBitmap;
    ViewBitmap.Attach(hView);
    m_StandardImages.Create(16,16,ILC_COLOR24|ILC_MASK,13,0);
    m_StandardImages.Add(&StandardBitmap,RGB(255,0,255));
    m_SourceImages.Create(16,16,ILC_COLOR24|ILC_MASK,12,0);
    m_SourceImages.Add(&SourceBitmap,RGB(255,0,255));
    m_ViewImages.Create(16,16,ILC_COLOR24|ILC_MASK,4,0);
    m_ViewImages.Add(&ViewBitmap,RGB(255,0,255));
    m_wndToolBar.GetToolBarCtrl().SetImageList(&m_StandardImages);
    m_wndToolBar.BuildImages(0);
    m_wndSourceToolbar.GetToolBarCtrl().SetImageList(&m_SourceImages);
    m_wndSourceToolbar.BuildImages(0);
    m_wndViewToolbar.GetToolBarCtrl().SetImageList(&m_ViewImages);
    m_wndViewToolbar.BuildImages(0);
    DeleteObject(StandardBitmap.Detach());
    DeleteObject(SourceBitmap.Detach());
    DeleteObject(ViewBitmap.Detach());
    m_wndToolBar.GetToolBarCtrl().SetExtendedStyle(m_wndToolBar.GetToolBarCtrl().GetExtendedStyle()|TBSTYLE_EX_DRAWDDARROWS);
    m_wndToolBar.SetButtonStyle(m_wndToolBar.CommandToIndex(32796),m_wndToolBar.GetButtonStyle(m_wndToolBar.CommandToIndex(32796))|TBBS_DROPDOWN);
    m_wndToolBar.SetButtonStyle(m_wndToolBar.CommandToIndex(32814),m_wndToolBar.GetButtonStyle(m_wndToolBar.CommandToIndex(32814))|TBBS_DROPDOWN);
    m_wndToolBar.EnableDocking(CBRS_ALIGN_TOP|CBRS_ALIGN_BOTTOM);
    m_wndSourceToolbar.EnableDocking(CBRS_ALIGN_ANY);
    EnableDocking(CBRS_ALIGN_ANY);
    DockControlBar(&m_wndToolBar);
    DockControlBarLeftOf(&m_wndSourceToolbar,&m_wndToolBar);
    g_Menu.AddToolBar(&m_wndToolBar);
    g_Menu.AddToolBar(&m_wndSourceToolbar);
    g_Menu.AddToolBar(&m_wndViewToolbar);
    return true;
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if(CBaseFrame::OnCreate(lpCreateStruct)==-1)
        return -1;
    if(!CreateStatusBar())
        return -1;
    if(!CreateToolBars())
        return -1;
    if(!CreateViews())
        return -1;
    m_ValidateDlg.Create(187,this);
    RestoreWindowPosition();
    LoadBarState(L"ControlBars\\MainBarState");
    return 0;
}
void CMainFrame::OnClose()
{
    theApp.m_dwFlags |= OPTION_QUIET_CLOSE;
    if(theApp.m_GDBEditMgr.m_bModified == true || !g_UndoMgr.m_UndoList.empty())
    {
        switch(((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Save changes to this database?",L"Save Changes",MB_YESNOCANCEL | MB_ICONQUESTION))
        {
        case IDCANCEL:
            return;
        case IDYES:
            OnSaveDatabase();
            break;
        }
    }
    SaveBarState(L"ControlBars\\MainBarState");
    GetActiveDocument()->SetModifiedFlag(FALSE);
    CBaseFrame::OnClose();
}
void CMainFrame::OnSourceControlSearch()
{
    CSourceControlSearchDlg dlg;
    dlg.DoModal();
}
void CMainFrame::OnDestroy()
{
    CBaseFrame::OnDestroy();
    SaveWindowPosition();
}
BOOL CMainFrame::OnEraseBkgnd(CDC* pDC)
{
    return CBaseFrame::OnEraseBkgnd(pDC);
}
LRESULT CMainFrame::OnSplitterMoved(WPARAM wParam,LPARAM lParam)
{
    if((CSimpleSplitter*)lParam == m_pTreeSplitter)
        m_pListSplitter->RecalcLayout(NULL,NULL);
    return 0;
}
void CMainFrame::OnUnused()
{
}

bool CMainFrame::OpenDatabase(LPCTSTR szFileName)
{
    theApp.m_dwFlags|=OPTION_REFRESHING|OPTION_IN_SETTINGS;
    if(!theApp.m_GDBEditMgr.Close())
    {
        theApp.m_dwFlags&=~(OPTION_REFRESHING|OPTION_IN_SETTINGS);
        return false;
    }
    theApp.m_GDBEditMgr.Open(szFileName);
    theApp.m_dwFlags&=~(OPTION_REFRESHING|OPTION_IN_SETTINGS);
    int nBuild=theApp.m_GDBEditMgr.m_nBuild;
    if(nBuild!=theApp.m_GDBEditMgr.m_Settings.ReadInteger(L"Database",L"Active.Build"))
        theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_BUILD_CHANGED,NULL);
    return true;
}

// Shows a record in the main window
bool CMainFrame::SelectRecord(CGDBEditRecord* pRecord,bool bMainFrame)
{
    if(!pRecord)
        return false;
    if(!theApp.m_pMainTemplate)
        return false;
    CGDBEditDoc* pRecordDoc = pRecord->m_pDocument;
    if(pRecordDoc)
    {
        if(pRecordDoc != GetActiveDocument())
        {
            CDocument* pOldDoc = GetActiveDocument();
            if(pOldDoc)
            {
                if(theApp.m_pMainTemplate->GetFirstDocPosition())
                    theApp.m_pMainTemplate->RemoveDocument(pOldDoc);
                ((CGDBEditListView*)m_pListView)->OnUpdate(NULL,3,NULL);
                pOldDoc->RemoveView(m_pListView);
                ((CGDBEditTreeView*)m_pTreeView)->OnUpdate(NULL,3,NULL);
                pOldDoc->RemoveView(m_pTreeView);
                ((CGDBEditHtmlView*)m_pHtmlView)->OnUpdate(NULL,3,NULL);
                pOldDoc->RemoveView(m_pHtmlView);
            }
            CGDBEditDoc* pDoc = pRecord->m_pDocument;
            pDoc->AddView(m_pListView);
            pDoc->AddView(m_pTreeView);
            pDoc->AddView(m_pHtmlView);
            if(!pDoc->OnNewDocument(pRecord))
                return false;
            if(pDoc->GetRecord())
                pDoc->GetRecord()->CreateViews((CGDBEditListView*)m_pListView);
        }
    }
    else
    {
        CDocument* pOldDoc = GetActiveDocument();
        if(pOldDoc)
        {
            if(theApp.m_pMainTemplate->GetFirstDocPosition())
                theApp.m_pMainTemplate->RemoveDocument(pOldDoc);
            ((CGDBEditListView*)m_pListView)->OnUpdate(NULL,3,NULL);
            pOldDoc->RemoveView(m_pListView);
            ((CGDBEditTreeView*)m_pTreeView)->OnUpdate(NULL,3,NULL);
            pOldDoc->RemoveView(m_pTreeView);
            ((CGDBEditHtmlView*)m_pHtmlView)->OnUpdate(NULL,3,NULL);
            pOldDoc->RemoveView(m_pHtmlView);
        }
        CGDBEditDoc* pDoc = (CGDBEditDoc*)theApp.m_pMainTemplate->CreateNewDocument();
        if(pDoc)
        {
            pDoc->AddView(m_pListView);
            pDoc->AddView(m_pTreeView);
            pDoc->AddView(m_pHtmlView);
            if(!pDoc->OnNewDocument(pRecord))
                return false;
        }
    }
    std::wstring sPath;
    theApp.m_GDBEditMgr.GetRecordPath(pRecord,sPath);
    wchar_t szTitle[300];
    const wchar_t* szPath=sPath.c_str();
    const wchar_t* szName=theApp.m_GDBEditMgr.GetDatabaseName();
    LTSNPrintF(szTitle,LTARRAYSIZE(szTitle),L"%s - GDBEdit - [%s]",szName,szPath);
    AfxGetMainWnd()->SetWindowText(szTitle);
    UpdateScrollBar();
    return true;
}

// Shows a record in a window of its own
bool CMainFrame::OpenRecord(CGDBEditRecord* pRecord,bool bMainFrame)
{
    if(!pRecord)
        return false;
    if(!theApp.m_pRecordTemplate)
        return false;
    CFrameWnd* pFrame;
    CGDBEditDoc* pDocument = pRecord->m_pDocument;
    if(pDocument)
    {
        POSITION pos = pDocument->GetFirstViewPosition();
        CView* pView;
        while(pos)
        {
            pView = pRecord->m_pDocument->GetNextView(pos);
            if(pView->GetParentFrame() != this)
                break;
        }
        if(pos && pView)
        {
            CString sText;
            sText.LoadString(136);
            switch(MessageBox(sText,L"Duplicate Record Instances",MB_YESNOCANCEL | MB_ICONQUESTION))
            {
            case IDNO:
                ::OpenIcon(pView->GetParentFrame()->m_hWnd);
                ::SetForegroundWindow(pView->GetParentFrame()->m_hWnd);
            case IDCANCEL:
                return true;
            }
        }
        CGDBEditDoc* pDoc = pRecord->m_pDocument;
        if(!pDoc)
            return true;
        pFrame = theApp.m_pRecordTemplate->CreateNewFrame(pDoc,NULL);
        if(!pFrame)
            return true;
        if(!pDoc->OnNewDocument(pRecord))
        {
            pFrame->DestroyWindow();
            return false;
        }
        theApp.m_pRecordTemplate->InitialUpdateFrame(pFrame,pDoc,TRUE);
    }
    else
    {
        CGDBEditDoc* pDoc = (CGDBEditDoc*)theApp.m_pRecordTemplate->CreateNewDocument();
        if(!pDoc)
            return true;
        pFrame = theApp.m_pRecordTemplate->CreateNewFrame(pDoc,NULL);
        if(!pFrame)
            return true;
        if(!pDoc->OnNewDocument(pRecord))
        {
            pFrame->DestroyWindow();
            return false;
        }
        theApp.m_pRecordTemplate->InitialUpdateFrame(pFrame,pDoc,TRUE);
    }
    std::wstring sPath;
    theApp.m_GDBEditMgr.GetRecordPath(pRecord,sPath);
    wchar_t szTitle[300];
    const wchar_t* szPath = sPath.c_str();
    const wchar_t* szDatabase = theApp.m_GDBEditMgr.GetDatabaseName();
    LTSNPrintF(szTitle,LTARRAYSIZE(szTitle),L"%s - Record - [%s]",szDatabase,szPath);
    pFrame->SetWindowText(szTitle);
    ((CGDBEditListView*)((CBaseFrame*)pFrame)->m_pListView)->m_List.UpdateScrollBar();
    return true;
}
void CMainFrame::OnFileOpen()
{
    std::wstring sFilter;
    BuildFileFilter(sFilter,2,eFileFilter_GameDatabase,eFileFilter_All);
    CFileDialog dlg(TRUE,L"Gamdb00s",NULL,OFN_ENABLESIZING | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,sFilter.c_str(),this);
    switch(dlg.DoModal())
    {
    case IDOK:
        theApp.OpenDocumentFile(dlg.GetPathName());
        break;
    }
}
void CMainFrame::OnSaveDependencies()
{
    std::wstring sFilter;
    BuildFileFilter(sFilter,2,eFileFilter_GameDatabaseDependency,eFileFilter_All);
    CFileDialog dlg(FALSE,L"Gamdb00dc",NULL,OFN_ENABLESIZING | OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY,sFilter.c_str(),this);
    switch(dlg.DoModal())
    {
    case IDOK:
        theApp.m_GDBEditMgr.SaveDependencies(dlg.GetPathName());
        break;
    }
}
void CMainFrame::OnCompile()
{
    CBuildDlg dlg;
    if(dlg.DoModal(0,-1,NULL) == IDOK)
    {
        uint32 nBuild = dlg.m_nBuild;
        const wchar_t* szFile = dlg.m_sFile;
        bool bFailed = !theApp.m_GDBEditMgr.Build(dlg.m_dwFlags,szFile,nBuild);
        if(bFailed)
            MessageBox(L"There were one or more errors encountered. Failed to compile the database.",L"Compile Error",MB_ICONERROR);
    }
}
void CMainFrame::OnCompileForGame()
{
    CBuildDlg dlg;
    if(dlg.DoModal(7,-1,NULL) == IDOK)
    {
        uint32 nBuild = dlg.m_nBuild;
        const wchar_t* szFile = dlg.m_sFile;
        bool bFailed = !theApp.m_GDBEditMgr.Build(dlg.m_dwFlags,szFile,nBuild);
        if(bFailed)
            MessageBox(L"There were one or more errors encountered. Failed to compile the database.",L"Compile Error",MB_ICONERROR);
    }
}
void CMainFrame::OnCompileOverrides()
{
    if(!theApp.m_GDBEditMgr.SaveOverrides(NULL,NULL,theApp.m_GDBEditMgr.m_nBuild))
        MessageBox(L"There were one or more errors encountered. Failed to compile the override ouput.",L"Compile Error",MB_ICONERROR);
}
void CMainFrame::ShowSettings(int nPage)
{
    CSettingsBaseDlg Sheet(L"Settings");
    CSettingsGeneralDlg GeneralDlg;
    CSettingsBuildDlg BuildDlg;
    CSettingsDatabaseDlg DatabaseDlg;
    Sheet.AddPage(&GeneralDlg);
    Sheet.AddPage(&BuildDlg);
    if(theApp.m_GDBEditMgr.GetDatabaseName()[0])
        Sheet.AddPage(&DatabaseDlg);
    uint32 nBuild = theApp.m_GDBEditMgr.m_nBuild;
    theApp.m_dwFlags |= OPTION_IN_SETTINGS;
    Sheet.SetActivePage(nPage);
    Sheet.DoModal();
    theApp.m_dwFlags &= ~OPTION_IN_SETTINGS;
    if(nBuild != theApp.m_GDBEditMgr.m_nBuild)
        theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_BUILD_CHANGED,NULL);
}
void CMainFrame::OnSettings()
{
    ShowSettings(0);
}
void CMainFrame::OnValidate()
{
    m_ValidateDlg.m_nBuild = theApp.m_GDBEditMgr.m_nBuild;
    m_ValidateDlg.UpdateWindow();
    m_ValidateDlg.ShowWindow(SW_SHOW);
}
void CMainFrame::OnToolBarDropDown(NMHDR* pNMHDR,LRESULT* pResult)
{
    NMTOOLBAR* pToolBar = (NMTOOLBAR*)pNMHDR;
    *pResult = 0;
    CMenu* pMenu;
    switch(pToolBar->iItem)
    {
    case 32796:
        pMenu = GetMenu()->GetSubMenu(1)->GetSubMenu(0);
        break;
    case 32814:
        pMenu = GetMenu()->GetSubMenu(1)->GetSubMenu(1);
        break;
    default:
        return;
    }
    CRect rcButton;
    m_wndToolBar.GetToolBarCtrl().GetRect(pToolBar->iItem,&rcButton);
    m_wndToolBar.ClientToScreen(&rcButton);
    pMenu->TrackPopupMenu(TPM_VERTICAL,rcButton.left,rcButton.bottom,this,&rcButton);
}
BOOL CMainFrame::OnToolbarCheck(UINT nID)
{
    CControlBar* pBar = GetControlBar(nID);
    if(pBar)
    {
        ShowControlBar(pBar,(pBar->GetStyle() & WS_VISIBLE) == 0,FALSE);
        return TRUE;
    }
    return FALSE;
}
void CMainFrame::OnUpdateToolbarCheck(CCmdUI* pCmdUI)
{
    CControlBar* pBar = GetControlBar(pCmdUI->m_nID);
    if(pBar)
    {
        pCmdUI->SetCheck((pBar->GetStyle() & WS_VISIBLE) != 0);
        return;
    }
    pCmdUI->ContinueRouting();
}
void CMainFrame::OnFindReplace()
{
    CFindReplaceDlg dlg;
    dlg.DoModal();
}
void CMainFrame::OnFindText()
{
    CFindTextDlg dlg;
    dlg.DoModal();
}
void CMainFrame::OnCompareRecords()
{
    CCompareRecordsDlg dlg;
    dlg.DoModal();
}
void CMainFrame::OnDeferredAttributes()
{
    CDeferredAttribDlg dlg;
    dlg.DoModal();
}
void CMainFrame::OnModifiedAttributes()
{
    CDeferredModifiedDlg dlg;
    {
        CWaitCursor Wait;
        dlg.Collect(0,true);
    }
    dlg.DoModal();
}
void CMainFrame::OnInitMenuPopup(CMenu* pPopupMenu,UINT nIndex,BOOL bSysMenu)
{
    CBaseFrame::OnInitMenuPopup(pPopupMenu,nIndex,bSysMenu);
    if(GetMenu()->GetSubMenu(0) == pPopupMenu)
    {
        if(theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
            GetMenu()->GetSubMenu(0)->EnableMenuItem(8,MF_BYPOSITION | MF_ENABLED);
        else
            GetMenu()->GetSubMenu(0)->EnableMenuItem(8,MF_BYPOSITION | MF_GRAYED);
    }
}
void CMainFrame::OnSubmitAll()
{
    if(theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
        theApp.m_GDBEditMgr.GetSourceControl().SubmitAll();
}
void CMainFrame::OnUndoCheckOutAll()
{
    if(theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
        theApp.m_GDBEditMgr.GetSourceControl().UndoCheckOutAll();
}
void CMainFrame::OnUpdateSourceControl(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
        pCmdUI->Enable(FALSE);
}
void CMainFrame::OnGetLatest()
{
    if((theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && (theApp.m_GDBEditMgr.GetSourceControl().GetSupportFlags() & 0x20))
        theApp.m_GDBEditMgr.GetSourceControl().GetLatest((const wchar_t*)NULL);
}
void CMainFrame::OnUpdateGetLatest(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || !(theApp.m_GDBEditMgr.GetSourceControl().GetSupportFlags() & 0x20))
        pCmdUI->Enable(FALSE);
}
void CMainFrame::OnSync()
{
    if((theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && (theApp.m_GDBEditMgr.GetSourceControl().GetSupportFlags() & 0x40))
        theApp.m_GDBEditMgr.GetSourceControl().Sync(NULL,true);
}
void CMainFrame::OnUpdateSync(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || !(theApp.m_GDBEditMgr.GetSourceControl().GetSupportFlags() & 0x40))
        pCmdUI->Enable(FALSE);
}
void CMainFrame::OnRefresh()
{
    CWaitCursor Wait;
    theApp.m_GDBEditMgr.Refresh();
    if(m_pTreeView)
        ((CGDBEditTreeView*)m_pTreeView)->UpdateChildren(NULL);
}
