#ifndef __MAINFRM_H__
#define __MAINFRM_H__

#include "MPToolbar.h"
#include "SoundToolbar.h"
#include "FilterToolbar.h"

// Reconstructed member names. The class name is from the runtime class.
class CMainFrame : public CFrameWnd
{
	DECLARE_DYNCREATE(CMainFrame)

protected:
	CMainFrame();

public:
	virtual ~CMainFrame();

	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

	// Shows a text in a pane of the status bar and makes the pane as wide as the text
	void SetStatusBarText(UINT nID, const wchar_t* szText);

	CSoundToolbar& GetSoundToolbar()	{ return m_wndSoundToolbar; }
	CFilterToolbar& GetFilterToolbar()	{ return m_wndFilterToolbar; }

protected:
	bool DockControlBarLeftOf(CControlBar* pBar, CControlBar* pLeftOf);
	void SaveWindowPosition();
	void RestoreWindowPosition();

	CImageList		m_StandardImages;
	CImageList		m_SoundImages;
	CImageList		m_FilterImages;
	CStatusBar		m_wndStatusBar;
	CMPToolbar		m_wndToolBar;
	CSoundToolbar	m_wndSoundToolbar;
	CFilterToolbar	m_wndFilterToolbar;

	afx_msg void OnFileOpen();
	afx_msg void OnFileSave();
	afx_msg void OnUpdateFileSave(CCmdUI* pCmdUI);
	afx_msg void OnFileSaveAs();
	afx_msg void OnUpdateDocument(CCmdUI* pCmdUI);
	afx_msg void OnFileCompile();
	afx_msg void OnUpdateLanguages(CCmdUI* pCmdUI);
	afx_msg void OnFileImport();
	afx_msg void OnUpdateFileImport(CCmdUI* pCmdUI);
	afx_msg void OnFileExport();
	afx_msg void OnFileDifference();
	afx_msg void OnFileSaveDependencies();
	afx_msg void OnDatabaseSettings();
	afx_msg BOOL OnToolbarCheck(UINT nID);
	afx_msg void OnUpdateToolbarCheck(CCmdUI* pCmdUI);
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
	afx_msg LRESULT OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam);
	afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
	afx_msg void OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct);
	afx_msg void OnMove(int x, int y);
	afx_msg void OnClose();
	DECLARE_MESSAGE_MAP()
};

#endif
