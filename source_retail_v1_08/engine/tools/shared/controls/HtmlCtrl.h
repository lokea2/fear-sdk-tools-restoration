// HtmlCtrl.h: a web browser that can be used as a control in dialogs and other windows
//
//////////////////////////////////////////////////////////////////////

#ifndef __HTMLCTRL_H__
#define __HTMLCTRL_H__

#include <afxhtml.h>
#include <mshtmhst.h>

class CHtmlCtrl : public CHtmlView
{
	DECLARE_DYNAMIC(CHtmlCtrl)

public:

	CHtmlCtrl();
	~CHtmlCtrl();

	//replaces a static control in the parent by the browser
	BOOL			CreateFromStatic(UINT nID, CWnd* pParent);

	//shows a page that is in memory. The memory is released afterwards if desired
	HRESULT			NavigateMemory(HGLOBAL hMem, BOOL bDeleteOnRelease);
	HRESULT			NavigateHTML(const char* pszHTML);
	HRESULT			NavigateHTML(const wchar_t* pszHTML);

	//determines if the browser shows its context menu
	void			EnableContextMenu(bool bEnable)			{ m_bContextMenu = bEnable; }

	//sets the DOCHOSTUIFLAG values
	void			SetHostFlags(DWORD dwFlags)				{ m_dwHostFlags = dwFlags; }

	//normally, CHtmlView destroys itself in PostNcDestroy, but we don't want to do that for a
	//control since a control is usually implemented as a member of the parent
	virtual void	PostNcDestroy()							{ }

	virtual void	OnInitialUpdate();

	virtual HRESULT	OnShowContextMenu(DWORD dwID, LPPOINT ppt, LPUNKNOWN pcmdtReserved, LPDISPATCH pdispReserved);
	virtual HRESULT	OnGetHostInfo(DOCHOSTUIINFO* pInfo);

protected:

	//copies a page into global memory
	HGLOBAL			CopyToGlobal(const char* pszHTML);
	HGLOBAL			CopyToGlobal(const wchar_t* pszHTML);

	bool			m_bContextMenu;
	DWORD			m_dwHostFlags;

	//overrides to bypass the document and frame dependencies of the view
	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void	OnDestroy();
	afx_msg int		OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT nMsg);
	afx_msg void	OnLButtonDblClk(UINT nFlags, CPoint point);
	DECLARE_MESSAGE_MAP()
};

#endif  // __HTMLCTRL_H__
