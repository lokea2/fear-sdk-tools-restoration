//------------------------------------------------------------------
// MPFrameContainer.h
//
// The frames: a simple one, one with a splitter and one with tabs
//------------------------------------------------------------------
#ifndef __MPFRAMECONTAINER_H__
#define __MPFRAMECONTAINER_H__

#include <vector>
#include "mpframecontrol.h"
#include "mpframelayout.h"

class CSimpleSplitter;

class CMPFrameContainer : public CDialog, public CMPFrameControl
{
	DECLARE_DYNAMIC(CMPFrameContainer)

public:

	CMPFrameContainer();
	virtual ~CMPFrameContainer();

	virtual BOOL	OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
	virtual BOOL	PreTranslateMessage(MSG* pMsg);

	//the controls. The container owns them.
	virtual bool	AddControl(CMPFrameControl* pControl)							{ return InsertControl(pControl, m_Controls.size()); }
	virtual bool	InsertControl(CMPFrameControl* pControl, uint32 nControl);
	virtual bool	RemoveControlAt(uint32 nControl);
	virtual bool	RemoveControl(CMPFrameControl* pControl);
	virtual CMPFrameControl*	GetControl(uint32 nControl);
	virtual uint32	GetNumControls()												{ return m_Controls.size(); }

	//the layout arranges the controls
	virtual void	SetLayout(CMPFrameLayout* pLayout);
	virtual CMPFrameLayout*	GetLayout()												{ return m_pLayout; }

	virtual void	GetContainerRect(RECT* pRect)									{ ::GetClientRect(m_hWnd, pRect); }

	//the window of the tab that the container is in
	virtual void	SetTabItem(CWnd* pTabItem)										{ m_pTabItem = pTabItem; }
	virtual CWnd*	GetTabItem()													{ return m_pTabItem; }

	//the space around the controls
	virtual void	SetMargins(int nLeft, int nTop, int nRight, int nBottom)		{ m_rcMargins.left = nLeft; m_rcMargins.top = nTop; m_rcMargins.right = nRight; m_rcMargins.bottom = nBottom; }
	virtual void	GetMargins(RECT* pRect)											{ *pRect = m_rcMargins; }

	//CMPFrameControl
	virtual void	SetSize(int nWidth, int nHeight)								{}
	virtual void	SetPos(int nX, int nY)											{}
	virtual void	SetRect(CRect rcControl);
	virtual void	GetRect(RECT* pRect);
	virtual void	GetMinSize(SIZE* pSize, bool bLayout);
	virtual void	Release()														{ delete this; }

protected:

	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg BOOL	OnEraseBkgnd(CDC* pDC);
	afx_msg void	OnPaint();

	DECLARE_MESSAGE_MAP()

	std::vector<CMPFrameControl*>	m_Controls;
	CMPFrameLayout*					m_pLayout;
	CRect							m_rcMargins;
	CWnd*							m_pTabItem;
};

//two containers with a splitter between them
class CMPFrameSplitContainer : public CMPFrameContainer
{
	DECLARE_DYNAMIC(CMPFrameSplitContainer)

public:

	CMPFrameSplitContainer(int nID);
	virtual ~CMPFrameSplitContainer();

	virtual void	SetRect(CRect rcControl);
	virtual void	Release()														{ delete this; }

	CMPFrameContainer*	GetContainerA()												{ return m_pContainerA; }
	CMPFrameContainer*	GetContainerB()												{ return m_pContainerB; }
	CSimpleSplitter*	GetSplitter()												{ return m_pSplitter; }
	int					GetID()														{ return m_nID; }

	friend class CMPFrameMgr;

protected:

	DECLARE_MESSAGE_MAP()

	CMPFrameContainer*	m_pContainerA;
	CMPFrameContainer*	m_pContainerB;
	CSimpleSplitter*	m_pSplitter;
	int					m_nID;
};

//a tab control with a container for every tab
class CMPFrameTabContainer : public CMPFrameContainer
{
	DECLARE_DYNAMIC(CMPFrameTabContainer)

public:

	CMPFrameTabContainer(UINT nID);
	virtual ~CMPFrameTabContainer();

	virtual BOOL	OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);

	virtual void	SetRect(CRect rcControl);
	virtual void	Release()														{ delete this; }

	CTabCtrl*			GetTabCtrl()												{ return &m_TabCtrl; }
	uint32				GetNumTabs()												{ return m_Tabs.size(); }
	CMPFrameContainer*	GetTab(uint32 nTab);
	void				ShowTab(uint32 nTab);

	friend class CMPFrameMgr;

protected:

	afx_msg BOOL	OnSelChange(UINT nID, NMHDR* pNotify, LRESULT* pResult);

	DECLARE_MESSAGE_MAP()

	CTabCtrl						m_TabCtrl;
	UINT							m_nID;
	std::vector<CMPFrameContainer*>	m_Tabs;
};

#endif
