#include "stdafx.h"
#include "RecordFrame.h"
#include "ThemeMgr.h"
#include "GDBEdit.h"
#include "GDBEditDoc.h"
#include "GDBEditHtmlView.h"
#include "ValidateDlg.h"

IMPLEMENT_DYNCREATE(CRecordFrame, CBaseFrame)
BEGIN_MESSAGE_MAP(CRecordFrame,CBaseFrame)
    ON_WM_CREATE()
    ON_COMMAND(32907,OnValidateRecord)
    ON_NOTIFY(TBN_DROPDOWN,AFX_IDW_TOOLBAR,OnToolBarDropDown)
    ON_WM_DESTROY()
    ON_WM_CLOSE()
END_MESSAGE_MAP()
std::vector<CRecordFrame*> CRecordFrame::m_Frames;
CRecordFrame::CRecordFrame()
{
    m_pListView = NULL;
    m_pHtmlView = NULL;
    m_pSplitter = NULL;
    m_Frames.push_back(this);
}
CRecordFrame::~CRecordFrame()
{
    if(m_pSplitter)
    {
        delete m_pSplitter;
        m_pSplitter = NULL;
    }
    std::vector<CRecordFrame*>::iterator it = std::find(m_Frames.begin(),m_Frames.end(),this);
    if(it != m_Frames.end())
        m_Frames.erase(it);
}
BOOL CRecordFrame::PreCreateWindow(CREATESTRUCT& cs)
{
    if(!CFrameWnd::PreCreateWindow(cs))
        return FALSE;
    cs.style &= ~FWS_ADDTOTITLE;
    cs.dwExStyle &= ~(WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE);
    return TRUE;
}
bool CRecordFrame::CreateSplitter()
{
    m_pSplitter = CreateSimpleSplitter(m_pListView,m_pHtmlView,37);
    m_pSplitter->SetSize(4);
    m_pSplitter->SetRatio(0.8f);
    return true;
}
BOOL CRecordFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext)
{
    CFrameWnd::OnCreateClient(lpcs,pContext);
    m_pListView = (CView*)GetDlgItem(AFX_IDW_PANE_FIRST);
    if(!m_pListView)
        return FALSE;
    if(!CreateHtmlView(pContext))
        return FALSE;
    if(!CreateSplitter())
        return FALSE;
    return TRUE;
}

bool CRecordFrame::CreateStatusBar()
{
    static UINT Indicators[]={ID_SEPARATOR,ID_INDICATOR_CAPS,ID_INDICATOR_NUM,137};
    if(!m_wndStatusBar.Create(this,WS_CHILD|WS_VISIBLE|CBRS_BOTTOM,AFX_IDW_STATUS_BAR) ||
        !m_wndStatusBar.SetIndicators(Indicators,4))
        return false;
    CThemeMgr::DisableTheme(&m_wndStatusBar);
    return true;
}
bool CRecordFrame::CreateToolBar()
{
    if(!m_wndToolBar.CreateEx(this,TBSTYLE_FLAT|TBSTYLE_TRANSPARENT,WS_CHILD|WS_VISIBLE|CBRS_TOP|CBRS_GRIPPER|CBRS_TOOLTIPS|CBRS_FLYBY|CBRS_SIZE_DYNAMIC,CRect(0,1,0,1),AFX_IDW_TOOLBAR) ||
        !m_wndToolBar.LoadToolBar(188))
        return false;
    m_wndToolBar.SetWindowText(L"Standard - Record");
    m_wndToolBar.BuildImages(0);
    m_wndToolBar.GetToolBarCtrl().SetExtendedStyle(m_wndToolBar.GetToolBarCtrl().GetExtendedStyle()|TBSTYLE_EX_DRAWDDARROWS);
    m_wndToolBar.SetButtonStyle(m_wndToolBar.CommandToIndex(32796),m_wndToolBar.GetButtonStyle(m_wndToolBar.CommandToIndex(32796))|TBBS_DROPDOWN);
    m_wndToolBar.SetButtonStyle(m_wndToolBar.CommandToIndex(32814),m_wndToolBar.GetButtonStyle(m_wndToolBar.CommandToIndex(32814))|TBBS_DROPDOWN);
    m_wndToolBar.EnableDocking(CBRS_ALIGN_TOP|CBRS_ALIGN_BOTTOM);
    EnableDocking(CBRS_ALIGN_ANY);
    DockControlBar(&m_wndToolBar);
    LoadBarState(L"ControlBars\\RecordBarState");
    return true;
}
int CRecordFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if(CBaseFrame::OnCreate(lpCreateStruct)==-1)
        return -1;
    if(!CreateStatusBar())
        return -1;
    if(!CreateToolBar())
        return -1;
    ((CGDBEditHtmlView*)m_pHtmlView)->Navigate2(L"about:blank");
    RecalcLayout();
    return 0;
}
void CRecordFrame::OnClose()
{
    SaveBarState(L"ControlBars\\RecordBarState");
    CBaseFrame::OnClose();
}
void CRecordFrame::OnDestroy()
{
    CBaseFrame::OnDestroy();
}
bool CRecordFrame::CloseAll()
{
    for(int i = (int)m_Frames.size()-1; i >= 0; --i)
        m_Frames[i]->OnClose();
    return true;
}
void CRecordFrame::OnToolBarDropDown(NMHDR* pNMHDR,LRESULT* pResult)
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
void CRecordFrame::OnValidateRecord()
{
    CGDBEditDoc* pDoc = (CGDBEditDoc*)GetActiveDocument();
    if(!pDoc)
        return;
    CGDBEditRecord* pRecord = pDoc->GetRecord();
    if(!pRecord)
        return;
    CValidationCore Core;
    Core.m_nBuild = theApp.m_GDBEditMgr.m_nBuild;
    pRecord->Validate(&Core);
    if(!Core.m_Results.empty())
    {
        CValidateDlg dlg;
        dlg.DoModal(&Core,theApp.m_GDBEditMgr.m_nBuild);
    }
    else
    {
        CString sText;
        sText.LoadString(135);
        MessageBox(sText,L"No Errors Detected",MB_ICONINFORMATION);
    }
}
