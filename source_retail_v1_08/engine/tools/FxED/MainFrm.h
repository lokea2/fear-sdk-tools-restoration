// MainFrm.h : interface of the CMainFrame class
//
/////////////////////////////////////////////////////////////////////////////

#if !defined(AFX_MAINFRM_H__A74036A8_6F17_11D2_8245_0060084EFFD8__INCLUDED_)
#define AFX_MAINFRM_H__A74036A8_6F17_11D2_8245_0060084EFFD8__INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000

// Includes....

#include "SpellDlgBar.h"
#include "MPToolbar.h"

class CMainFrame : public CMDIFrameWnd
{
	DECLARE_DYNAMIC(CMainFrame)
public:
	CMainFrame();

	public :

		// Member Functions

		bool						DockControlBarLeftOf(CControlBar *pBar, CControlBar *pLeftOf);

		// Accessors

		CSpellDlgBar*				GetSpellDlgBar() { return &m_dlgBar; }
		CEffectListDlg*				GetEffectListDlg() { return m_dlgBar.GetEffectListDlg(); }
		CPrefabListDlg*				GetPrefabListDlg() { return m_dlgBar.GetPrefabListDlg(); }

	private :

		// Member Variables

		CSpellDlgBar				m_dlgBar;

public:

	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual ~CMainFrame();

#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:  // control bar embedded members
	CStatusBar  m_wndStatusBar;
	CMPToolbar	m_wndToolBar;
	CImageList	m_ToolBarImages;
	CMPToolbar	m_wndSourceControlBar;
	CImageList	m_SourceControlImages;

// Generated message map functions
protected:
	//{{AFX_MSG(CMainFrame)
	afx_msg void OnClose();
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
	afx_msg LRESULT OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam);
	afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
	afx_msg void OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct);
	afx_msg BOOL OnViewBar(UINT nID);
	afx_msg void OnUpdateViewBar(CCmdUI* pCmdUI);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

#endif // !defined(AFX_MAINFRM_H__A74036A8_6F17_11D2_8245_0060084EFFD8__INCLUDED_)
