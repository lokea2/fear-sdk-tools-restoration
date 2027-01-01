#include "stdafx.h"
#include "BaseFrame.h"
#include "GDBEditHtmlView.h"
#include "GDBEdit.h"
#include "MPMenu.h"
#include "FileFilter.h"

extern CMPMenu g_Menu; // reconstructed global name
IMPLEMENT_DYNCREATE(CBaseFrame,CFrameWnd)

BEGIN_MESSAGE_MAP(CBaseFrame, CFrameWnd)
    ON_COMMAND(ID_HELP_FINDER, CFrameWnd::OnHelpFinder)
    ON_COMMAND(ID_HELP, CFrameWnd::OnHelp)
    ON_COMMAND(ID_CONTEXT_HELP, CFrameWnd::OnContextHelp)
    ON_COMMAND(ID_DEFAULT_HELP, CFrameWnd::OnHelpFinder)
    ON_WM_INITMENUPOPUP()
    ON_WM_MEASUREITEM()
    ON_WM_DRAWITEM()
    ON_MESSAGE(WM_UNINITMENUPOPUP, OnUnInitMenuPopup)
    ON_COMMAND(32848, OnSaveDatabase)
    ON_UPDATE_COMMAND_UI(32848, OnUpdateDatabaseOpen)
    ON_COMMAND(32850, OnSaveDatabaseAs)
    ON_UPDATE_COMMAND_UI(32850, OnUpdateDatabaseOpen)
    ON_COMMAND(32970, OnToggleAllBuilds)
    ON_COMMAND(32974, OnRedrawRecords)
    ON_COMMAND_RANGE(32796, 32813, OnUndo)
    ON_UPDATE_COMMAND_UI_RANGE(32796, 32813, OnUpdateUndo)
    ON_COMMAND_RANGE(32814, 32831, OnRedo)
    ON_UPDATE_COMMAND_UI_RANGE(32814, 32831, OnUpdateRedo)
    ON_WM_ACTIVATE()
    ON_WM_CLOSE()
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_SIZE()
    ON_WM_MOVE()
END_MESSAGE_MAP()
CBaseFrame::CBaseFrame()
{
    m_pHtmlView = NULL;
}
CBaseFrame::~CBaseFrame()
{
}

BOOL CBaseFrame::PreTranslateMessage(MSG* pMsg)
{
    return CFrameWnd::PreTranslateMessage(pMsg);
}
void CBaseFrame::UpdateUndoMenu()
{
#line 150
    LTASSERT(m_pUndoMenu, "CMainFrame::UpdateUndoMenu");
    for(int i=m_pUndoMenu->GetMenuItemCount()-1; i>=0; --i)
        m_pUndoMenu->DeleteMenu(i, MF_BYPOSITION);
    MENUITEMINFO mi;
    mi.cbSize = sizeof(mi);
    mi.fMask = MIIM_STRING | MIIM_ID;
    if(g_UndoMgr.GetUndoList().empty())
    {
        mi.fMask = MIIM_STRING | MIIM_ID | MIIM_STATE;
        mi.fState = MFS_DISABLED;
        mi.dwTypeData = L"[none]";
        mi.wID = 32832;
        m_pUndoMenu->InsertMenuItem(32832, &mi, FALSE);
    }
    else
    {
        int nCount = min(18, g_UndoMgr.GetUndoList().size());
        for(int i=0; i<nCount; ++i)
        {
            CString sText;
            const wchar_t* szPrefix = L"&";
            if(i >= 10)
                szPrefix = L"";
            sText.Format(L"%s%d %s", szPrefix, i+1, g_UndoMgr.GetUndoList()[g_UndoMgr.GetUndoList().size()-i-1]->GetName());
            sText.Replace(L'\t', L'\n');
            mi.dwTypeData = (LPWSTR)(LPCTSTR)sText;
            mi.wID = 32796 + i;
            m_pUndoMenu->InsertMenuItem(32796+i, &mi, FALSE);
        }
    }
}

void CBaseFrame::UpdateRedoMenu()
{
#line 193
    LTASSERT(m_pRedoMenu, "CMainFrame::UpdateRedoMenu");
    for(int i=m_pRedoMenu->GetMenuItemCount()-1; i>=0; --i)
        m_pRedoMenu->DeleteMenu(i, MF_BYPOSITION);
    MENUITEMINFO mi;
    mi.cbSize = sizeof(mi);
    mi.fMask = MIIM_STRING | MIIM_ID;
    if(g_UndoMgr.GetRedoList().empty())
    {
        mi.fMask = MIIM_STRING | MIIM_ID | MIIM_STATE;
        mi.fState = MFS_DISABLED;
        mi.dwTypeData = L"[none]";
        mi.wID = 32833;
        m_pRedoMenu->InsertMenuItem(32833, &mi, FALSE);
    }
    else
    {
        int nCount = min(18, g_UndoMgr.GetRedoList().size());
        for(int i=0; i<nCount; ++i)
        {
            CString sText;
            const wchar_t* szPrefix = L"&";
            if(i >= 10)
                szPrefix = L"";
            sText.Format(L"%s%d %s", szPrefix, i+1, g_UndoMgr.GetRedoList()[g_UndoMgr.GetRedoList().size()-i-1]->GetName());
            sText.Replace(L'\t', L'\n');
            mi.dwTypeData = (LPWSTR)(LPCTSTR)sText;
            mi.wID = 32814 + i;
            m_pRedoMenu->InsertMenuItem(32814+i, &mi, FALSE);
        }
    }
}

void CBaseFrame::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
    m_pUndoMenu = GetMenu()->GetSubMenu(1)->GetSubMenu(0);
    m_pRedoMenu = GetMenu()->GetSubMenu(1)->GetSubMenu(1);
    if(pPopupMenu == m_pUndoMenu)
        UpdateUndoMenu();
    else if(pPopupMenu == m_pRedoMenu)
        UpdateRedoMenu();
    CFrameWnd::OnInitMenuPopup(pPopupMenu,nIndex,bSysMenu);
    g_Menu.OnInitMenuPopup(pPopupMenu,nIndex,bSysMenu);
}

bool CBaseFrame::CreateHtmlView(CCreateContext* pContext)
{
    m_pHtmlView = (CView*)RUNTIME_CLASS(CGDBEditHtmlView)->CreateObject();
    if(!m_pHtmlView)
        return false;
    if(!m_pHtmlView->Create(NULL,NULL,WS_CHILD | WS_VISIBLE | WS_BORDER,CRect(0,0,0,0),this,AFX_IDW_PANE_FIRST+1,pContext))
    {
        delete m_pHtmlView;
        return false;
    }
    m_pHtmlView->ModifyStyle(WS_CLIPCHILDREN, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
    return true;
}

int CBaseFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if(CFrameWnd::OnCreate(lpCreateStruct)==-1)
        return -1;
    theApp.m_GDBEditMgr.AddNotify(OnDatabaseNotify,this);
    m_BuildToolTip.Create(this,TTS_BALLOON|TTS_ALWAYSTIP);
    return 0;
}
void CBaseFrame::OnDestroy()
{
    CFrameWnd::OnDestroy();
    theApp.m_GDBEditMgr.RemoveNotify(OnDatabaseNotify,this);
}
void CBaseFrame::OnClose()
{
    if(m_pListView)
        ((CGDBEditListView*)m_pListView)->m_List.EndEdit(false,true);
    CFrameWnd::OnClose();
}
void CBaseFrame::OnSize(UINT nType,int cx,int cy)
{
    CFrameWnd::OnSize(nType,cx,cy);
    if(m_BuildToolTip.m_bVisible)
    {
        CRect rc;
        m_wndStatusBar.GetStatusBarCtrl().GetRect(m_wndStatusBar.CommandToIndex(137),&rc);
        m_wndStatusBar.ClientToScreen(&rc);
        m_BuildToolTip.SendMessage(TTM_TRACKPOSITION,0,MAKELPARAM(rc.left+rc.Width()/2,rc.top+rc.Height()/2));
    }
}
void CBaseFrame::OnMove(int x,int y)
{
    Default();
    if(m_BuildToolTip.m_bVisible)
    {
        CRect rc;
        m_wndStatusBar.GetStatusBarCtrl().GetRect(m_wndStatusBar.CommandToIndex(137),&rc);
        m_wndStatusBar.ClientToScreen(&rc);
        m_BuildToolTip.SendMessage(TTM_TRACKPOSITION,0,MAKELPARAM(rc.left+rc.Width()/2,rc.top+rc.Height()/2));
    }
}

int CBaseFrame::MessageBox(LPCTSTR szText, LPCTSTR szCaption, UINT nType)
{
    if(theApp.m_bSilent)
        return 3;
    return CWnd::MessageBox(szText, szCaption, nType);
}

HRESULT CBaseFrame::ShowHtml(const CString& sHtml)
{
    return ((CGDBEditHtmlView*)m_pHtmlView)->NavigateHTML(sHtml);
}
HRESULT CBaseFrame::ClearHtml()
{
    ((CGDBEditHtmlView*)m_pHtmlView)->Navigate2(L"about:blank");
    return S_OK;
}

void CBaseFrame::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct)
{
    g_Menu.OnMeasureItem(nIDCtl, lpMeasureItemStruct);
    CFrameWnd::OnMeasureItem(nIDCtl, lpMeasureItemStruct);
}
void CBaseFrame::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
    CFrameWnd::OnDrawItem(nIDCtl, lpDrawItemStruct);
    g_Menu.OnDrawItem(nIDCtl, lpDrawItemStruct);
}
LRESULT CBaseFrame::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
    g_Menu.OnUnInitMenuPopup(wParam, lParam);
    return 0;
}
void CBaseFrame::OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized)
{
    CFrameWnd::OnActivate(nState, pWndOther, bMinimized);
    if(nState != WA_INACTIVE)
        theApp.m_GDBEditMgr.GetSourceControl().SetParentWindow(GetSafeHwnd());
}

// Shows the active build in the status bar
int CBaseFrame::OnDatabaseNotify(uint32 nMsg, void* pData, void* pUser)
{
    if(nMsg == GDBEDIT_NOTIFY_BUILD_CHANGED)
    {
        CString sText;
        sText.Format(L"Build %3d", theApp.m_GDBEditMgr.m_nBuild);
        CBaseFrame* pFrame = (CBaseFrame*)pUser;
        int nIndex = pFrame->m_wndStatusBar.CommandToIndex(137);
        pFrame->m_wndStatusBar.SetPaneText(nIndex, sText);
        if(!(theApp.m_dwFlags & OPTION_IN_SETTINGS))
        {
            CRect rc;
            pFrame->m_wndStatusBar.GetStatusBarCtrl().GetRect(nIndex, &rc);
            pFrame->m_wndStatusBar.ClientToScreen(&rc);
            if(!theApp.m_bSilent)
                pFrame->m_BuildToolTip.ShowTip(pFrame->GetSafeHwnd(), L"Active Build", L"The active build number has changed.", 1, rc.left+rc.Width()/2, rc.top+rc.Height()/2, 5000);
        }
    }
    return 0;
}
void CBaseFrame::OnSaveDatabase()
{
    theApp.m_GDBEditMgr.Save(NULL,false);
    GetActiveDocument()->SetModifiedFlag(FALSE);
}
void CBaseFrame::OnSaveDatabaseAs()
{
    std::wstring sFilter;
    BuildFileFilter(sFilter,2,eFileFilter_GameDatabase,eFileFilter_All);
    CFileDialog dlg(FALSE,L"Gamdb00s",NULL,OFN_ENABLESIZING | OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY,sFilter.c_str(),this);
    switch(dlg.DoModal())
    {
    case IDOK:
        if(theApp.m_GDBEditMgr.Save(dlg.GetPathName(),true))
        {
            GetActiveDocument()->SetModifiedFlag(FALSE);
            theApp.AddToRecentFileList(dlg.GetPathName());
        }
        break;
    }
}
void CBaseFrame::OnUpdateDatabaseOpen(CCmdUI* pCmdUI)
{
    if(theApp.m_GDBEditMgr.m_aCategories.empty())
        pCmdUI->Enable(FALSE);
    else
        pCmdUI->Enable(TRUE);
}
void CBaseFrame::OnUndo(UINT nID)
{
    int nCount = nID - 32796;
    if(nCount >= 0)
        g_UndoMgr.Undo(nCount + 1);
}
void CBaseFrame::OnRedo(UINT nID)
{
    int nCount = nID - 32814;
    if(nCount >= 0)
        g_UndoMgr.Redo(nCount + 1);
}
void CBaseFrame::OnRedrawRecords()
{
    theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHANGED,NULL);
}

// Shows the attributes of all builds or only of the active one
void CBaseFrame::OnToggleAllBuilds()
{
    theApp.m_dwFlags ^= OPTION_ALL_BUILDS;
    theApp.WriteProfileInt(L"Build",L"User.Interface",(theApp.m_dwFlags & OPTION_ALL_BUILDS) == OPTION_ALL_BUILDS ? TRUE : FALSE);
    theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHANGED,NULL);
    ((CGDBEditListView*)m_pListView)->m_List.Invalidate();
    if(theApp.m_dwFlags & OPTION_ALL_BUILDS)
        theApp.m_GDBEditMgr.SetBuild(theApp.m_GDBEditMgr.GetSettings().ReadInteger(L"Database",L"Active.Build"));
    else
        theApp.m_GDBEditMgr.SetBuild(theApp.m_GDBEditMgr.GetBuildNumber(NULL));
}
void CBaseFrame::OnUpdateUndo(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(g_UndoMgr.m_UndoList.size() != 0);
}
void CBaseFrame::OnUpdateRedo(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(g_UndoMgr.m_RedoList.size() != 0);
}
// Only returns true; the authors' name is unknown
bool CBaseFrame::CreateViews()
{
    return true;
}
