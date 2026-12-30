// MainFrm.h : interface of the CMainFrame class
//

#ifndef __MAINFRM_H__
#define __MAINFRM_H__

#include "SharedFrm.h"
#include "MainToolbar.h"
#include "FilterDlg.h"

class CAssetTreeView;
class CAssetListView;
class CSimpleSplitter;

class CMainFrame : public CSharedFrame
{
protected:
	CMainFrame();
	DECLARE_DYNCREATE(CMainFrame)

public:

	virtual ~CMainFrame();

	//shows the number of the resources
	void			UpdateStatusBar();

	//shows the sizes on another platform
	void			SetPlatform(LPCTSTR szPlatform);

protected:

	virtual BOOL	PreCreateWindow(CREATESTRUCT& cs);
	virtual BOOL	OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext);

	//CSharedFrame
	virtual void	RestoreWindowPosition();
	virtual void	SaveWindowPosition();
	virtual void	OnLayoutLeftOver(LPRECT pRect);

	bool			CreateTreeView(CCreateContext* pContext);
	bool			CreateListView(CCreateContext* pContext);

	afx_msg int		OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void	OnClose();
	afx_msg LRESULT	OnAppCommand(WPARAM wParam, LPARAM lParam);
	afx_msg void	OnFileOpen();
	afx_msg void	OnFileSave();
	afx_msg void	OnUpdateFileSave(CCmdUI* pCmdUI);
	afx_msg void	OnFileSaveAs();
	afx_msg void	OnUpdateFileSaveAs(CCmdUI* pCmdUI);
	afx_msg void	OnFilter();
	afx_msg void	OnUpdateHasFile(CCmdUI* pCmdUI);
	afx_msg void	OnFilterByFile();
	afx_msg void	OnClearFilter();
	afx_msg void	OnExportResults();
	afx_msg void	OnMoveResults();
	afx_msg void	OnGoBack();
	afx_msg void	OnGoForward();

	DECLARE_MESSAGE_MAP()

	CMainToolbar		m_wndToolBar;
	CFilterDlg			m_FilterDlg;

	CAssetTreeView*		m_pTreeView;
	CAssetListView*		m_pListView;
	CSimpleSplitter*	m_pSplitter;
};

#endif  // __MAINFRM_H__
