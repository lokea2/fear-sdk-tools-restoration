#ifndef __MAINFRM_H__
#define __MAINFRM_H__
#include "BaseFrame.h"
#include "SimpleSplitter.h"
#include "ValidateDlg.h"

class CGDBEditRecord;

// The name of an item is being edited: the keys are not for the menu (our name)
enum { MAINFRAME_EDIT_LABEL = 1 };

class CMainFrame : public CBaseFrame
{
    DECLARE_DYNCREATE(CMainFrame)
    DECLARE_MESSAGE_MAP()
public:
    CMainFrame();
    bool OpenDatabase(LPCTSTR szFileName);
    bool SelectRecord(CGDBEditRecord* pRecord,bool bMainFrame);
    bool OpenRecord(CGDBEditRecord* pRecord,bool bMainFrame);
    virtual ~CMainFrame();
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    virtual BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext);
    virtual void RecalcLayout(BOOL bNotify = TRUE);
protected:
    void RepositionBars(UINT nIDFirst, UINT nIDLast, UINT nIDLeftOver, UINT nFlags,
        LPRECT lpRectParam, LPCRECT lpRectClient, BOOL bStretch);
    void RestoreWindowPosition();
    void SaveWindowPosition();
    bool CreateTreeView(CCreateContext* pContext);
    bool CreateSplitters();
public:
    CValidateDlg m_ValidateDlg;
    DWORD m_dwFlags;
protected:
    CMPToolbar m_wndSourceToolbar, m_wndViewToolbar;
    CImageList m_StandardImages,m_SourceImages,m_ViewImages;
    CReBar m_wndReBar;
public:
    CView* m_pTreeView;
protected:
    CSimpleSplitter* m_pTreeSplitter;
    CSimpleSplitter* m_pListSplitter;
    DWORD m_dwViewMode;
    std::vector<std::wstring> m_RecentFiles;
    DWORD m_dwUnused;    // four bytes that no code uses (the size is in the runtime class)
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnClose();
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
    afx_msg LRESULT OnSplitterMoved(WPARAM wParam, LPARAM lParam);
    afx_msg void OnToolBarDropDown(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg BOOL OnToolbarCheck(UINT nID);
    afx_msg void OnUpdateToolbarCheck(CCmdUI* pCmdUI);
    afx_msg void OnFileOpen();
    afx_msg void OnUnused();
    afx_msg void OnCompile();
    afx_msg void OnCompileForGame();
    afx_msg void OnCompileOverrides();
    afx_msg void OnSaveDependencies();
    afx_msg void OnSettings();
    afx_msg void OnValidate();
    afx_msg void OnFindReplace();
    afx_msg void OnFindText();
    afx_msg void OnCompareRecords();
    afx_msg void OnDeferredAttributes();
    afx_msg void OnModifiedAttributes();
    afx_msg void OnRefresh();
    afx_msg void OnSubmitAll();
    afx_msg void OnUndoCheckOutAll();
    afx_msg void OnSourceControlSearch();
    afx_msg void OnUpdateSourceControl(CCmdUI* pCmdUI);
    afx_msg void OnGetLatest();
    afx_msg void OnUpdateGetLatest(CCmdUI* pCmdUI);
    afx_msg void OnSync();
    afx_msg void OnUpdateSync(CCmdUI* pCmdUI);
    void ShowSettings(int nPage);
    bool CreateStatusBar();
    bool CreateToolBars();
    bool DockControlBarLeftOf(CControlBar* pBar,CControlBar* pLeftOf);
};
#endif
