#ifndef __BASEFRAME_H__
#define __BASEFRAME_H__
#include "MPToolbar.h"
#include "UndoMgr.h"
#include "MPToolTipCtrl.h"
#include "GDBEditListView.h"

class CSimpleSplitter;
extern CUndoMgr g_UndoMgr; // reconstructed global name

class CBaseFrame : public CFrameWnd
{
    DECLARE_DYNCREATE(CBaseFrame)
public:
    CBaseFrame();
    virtual ~CBaseFrame();
    HRESULT ShowHtml(const CString& sHtml);
    HRESULT ClearHtml();
    void UpdateScrollBar() { ((CGDBEditListView*)m_pListView)->m_List.UpdateScrollBar(); }
    void OnSaveDatabase();
    int MessageBox(LPCTSTR szText, LPCTSTR szCaption = NULL, UINT nType = MB_OK);
    virtual BOOL PreTranslateMessage(MSG* pMsg);
protected:
    void UpdateUndoMenu();
    void UpdateRedoMenu();
    bool CreateHtmlView(CCreateContext* pContext);
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg void OnClose();
    afx_msg void OnSize(UINT nType,int cx,int cy);
    afx_msg void OnMove(int x,int y);
    bool CreateViews();
    static int OnDatabaseNotify(uint32 nMsg, void* pData, void* pUser);
    afx_msg void OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized);
    afx_msg void OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct);
    afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
    afx_msg LRESULT OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSaveDatabaseAs();
    afx_msg void OnUpdateDatabaseOpen(CCmdUI* pCmdUI);
    afx_msg void OnToggleAllBuilds();
    afx_msg void OnRedrawRecords();
    afx_msg void OnUndo(UINT nID);
    afx_msg void OnUpdateUndo(CCmdUI* pCmdUI);
    afx_msg void OnRedo(UINT nID);
    afx_msg void OnUpdateRedo(CCmdUI* pCmdUI);
    afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
    DECLARE_MESSAGE_MAP()

    // Member names reconstructed.
    CMPToolbar m_wndToolBar;
    CStatusBar m_wndStatusBar;
    CMPToolTipCtrl m_BuildToolTip;
    CMenu* m_pUndoMenu;
    CMenu* m_pRedoMenu;
    CView* m_pHtmlView;
public:
    CView* m_pListView;
};
#endif
