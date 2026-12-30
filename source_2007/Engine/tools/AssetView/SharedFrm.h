// SharedFrm.h : interface of the CSharedFrame class
// A frame window with the things that every tool needs: the owner drawn menus, the toolbars with their images, the
// status bar and the place of the window in the registry.
// (CSharedFrame is the name in the runtime class, the names of most of the methods are ours)

#ifndef __SHAREDFRM_H__
#define __SHAREDFRM_H__

class CMPToolbar;

class CSharedFrame : public CFrameWnd
{
	DECLARE_DYNCREATE(CSharedFrame)

public:

	CSharedFrame();
	virtual ~CSharedFrame();

	virtual BOOL	PreTranslateMessage(MSG* pMsg);
	virtual void	RecalcLayout(BOOL bNotify = TRUE);

	//sets the text of a pane and makes the pane as wide as the text
	void			SetStatusBarText(UINT nID, LPCTSTR szText);

protected:

	virtual BOOL	PreCreateWindow(CREATESTRUCT& cs);

	//the position is in the section "General" of the registry
	virtual void	RestoreWindowPosition();
	virtual void	SaveWindowPosition();

	//called with the room that the bars leave for the view
	virtual void	OnLayoutLeftOver(LPRECT pRect)		{}

	void			RepositionBars(UINT nIDFirst, UINT nIDLast, UINT nIDLeftOver, UINT nFlags, LPRECT lpRectParam, LPCRECT lpRectClient, BOOL bStretch);

	//creates a toolbar and the images for it and for the menus, -1 if it fails
	int				CreateToolbar(CMPToolbar* pToolBar, CImageList* pImages, LPCTSTR szName, UINT nID, WORD nToolBar, WORD nBitmap, COLORREF crMask);

	afx_msg void	OnClose();
	afx_msg void	OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
	afx_msg LRESULT	OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam);
	afx_msg void	OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
	afx_msg void	OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct);
	afx_msg void	OnDestroy();
	afx_msg void	OnSysCommand(UINT nID, LPARAM lParam);

	afx_msg BOOL	OnToolbarCheck(UINT nID);
	afx_msg void	OnUpdateToolbarCheck(CCmdUI* pCmdUI);

	DECLARE_MESSAGE_MAP()

	CStatusBar		m_wndStatusBar;
	bool			m_bAccelerators;		//false while the keys belong to somebody else
	CImageList		m_StandardImages;
};

#endif  // __SHAREDFRM_H__
