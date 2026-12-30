#ifndef __MAINFRM_H__
#define __MAINFRM_H__

#include "ProgressExDlg.h"
#include "MainFrameDropTarget.h"
#include "MPToolbar.h"

class CArchiveEditDoc;
class CArchiveTreeView;
class CArchiveListView;
class CSimpleSplitter;
class IArchiveEvents;

// The shell starts and ends copying files out of the archive; wParam is the document
#define WM_EXTRACT_BEGIN		(WM_APP + 70)
#define WM_EXTRACT_END			(WM_APP + 71)
// The document was changed or saved
#define WM_UPDATE_TITLE			(WM_APP + 130)

// Reconstructed member names. The class name is from the runtime class.
class CMainFrame : public CFrameWnd
{
	DECLARE_DYNCREATE(CMainFrame)

protected:
	CMainFrame();

public:
	virtual ~CMainFrame();

	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext);
	virtual void OnUpdateFrameTitle(BOOL bAddToTitle);
	virtual void RecalcLayout(BOOL bNotify = TRUE);
	virtual void ActivateFrame(int nCmdShow = -1);

protected:
	bool CreateTreeView(CCreateContext* pContext);
	bool CreateListView(CCreateContext* pContext);
	void SaveWindowPosition();
	void RestoreWindowPosition();
	void UpdateViewButton();
	void RepositionViews(UINT nIDFirst, UINT nIDLast, UINT nIDLeftOver, UINT nFlags, LPRECT lpRectParam, LPCRECT lpRectClient, BOOL bStretch);

	static HRESULT CancelExtract(bool bCancel, void* pUser);

	CMainFrameDropTarget	m_DropTarget;

	CArchiveTreeView*	m_pTreeView;
	CArchiveListView*	m_pListView;
	CSimpleSplitter*	m_pSplitter;

public:
	CProgressExDlg		m_ProgressDlg;

protected:
	IArchiveEvents*		m_pProgress;
	DWORD				m_dwProgressCookie;

	CMenu				m_ViewMenu;

public:
	bool				m_bAccelerators;	// off while a name is edited
	CStatusBar			m_wndStatusBar;

protected:
	CMPToolbar			m_wndToolBar;
	CMPToolbar			m_wndViewBar;
	CImageList			m_ToolBarImages;
	CImageList			m_ViewBarImages;

	afx_msg void OnFileOpen();
	afx_msg void OnFileSave();
	afx_msg void OnUpdateFileSave(CCmdUI* pCmdUI);
	afx_msg void OnFileSaveAs();
	afx_msg void OnUpdateFileSaveAs(CCmdUI* pCmdUI);
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnDestroy();
	afx_msg void OnClose();
	afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
	afx_msg LRESULT OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam);
	afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
	afx_msg void OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct);
	afx_msg void OnDropFiles(HDROP hDropInfo);
	afx_msg LRESULT OnUpdateTitle(WPARAM wParam, LPARAM lParam);
	afx_msg void OnViewTiles();
	afx_msg void OnUpdateViewTiles(CCmdUI* pCmdUI);
	afx_msg void OnViewIcons();
	afx_msg void OnUpdateViewIcons(CCmdUI* pCmdUI);
	afx_msg void OnViewList();
	afx_msg void OnUpdateViewList(CCmdUI* pCmdUI);
	afx_msg void OnViewDetails();
	afx_msg void OnUpdateViewDetails(CCmdUI* pCmdUI);
	afx_msg void OnArrangeName();
	afx_msg void OnUpdateArrangeName(CCmdUI* pCmdUI);
	afx_msg void OnArrangeType();
	afx_msg void OnUpdateArrangeType(CCmdUI* pCmdUI);
	afx_msg void OnArrangeCompressed();
	afx_msg void OnUpdateArrangeCompressed(CCmdUI* pCmdUI);
	afx_msg void OnArrangeUncompressed();
	afx_msg void OnUpdateArrangeUncompressed(CCmdUI* pCmdUI);
	afx_msg void OnArrangeRatio();
	afx_msg void OnUpdateArrangeRatio(CCmdUI* pCmdUI);
	afx_msg void OnViewCycle();
	afx_msg void OnRegisterFiles();
	afx_msg LRESULT OnExtractBegin(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnExtractEnd(WPARAM wParam, LPARAM lParam);
	afx_msg void OnViewDropDown(NMHDR* pNMHDR, LRESULT* pResult);
	DECLARE_MESSAGE_MAP()
};

#endif
