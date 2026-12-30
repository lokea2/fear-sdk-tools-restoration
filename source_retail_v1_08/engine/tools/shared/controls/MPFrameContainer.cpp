//------------------------------------------------------------------
// MPFrameContainer.cpp
//
// The frames
//------------------------------------------------------------------
#include "bdefs.h"
#include "mpframecontainer.h"
#include "simplesplitter.h"
#include <afxpriv.h>

IMPLEMENT_DYNAMIC(CMPFrameContainer, CWnd)

BEGIN_MESSAGE_MAP(CMPFrameContainer, CWnd)
	ON_WM_SIZE()
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
END_MESSAGE_MAP()

CMPFrameContainer::CMPFrameContainer() :
	m_pLayout(NULL),
	m_rcMargins(4, 4, 4, 4),
	m_pTabItem(NULL)
{
	m_eType				= eControl_Container;
}




CMPFrameContainer::~CMPFrameContainer()
{
	for(uint32 nControl = 0; nControl < m_Controls.size(); nControl++)
	{
		m_Controls[nControl]->Release();
	}

	if(IsWindow(GetSafeHwnd()))
		DestroyWindow();

	if(m_pLayout)
	{
		m_pLayout->Release();
		m_pLayout = NULL;
	}
}



























bool CMPFrameContainer::InsertControl(CMPFrameControl* pControl, uint32 nControl)
{
	if(!pControl)
	{
		LTASSERT(pControl, "Invalid control pointer");
		return false;
	}

	if(m_Controls.size() < nControl)
		return false;

	pControl->SetContainer(this);
	m_Controls.insert(m_Controls.begin() + nControl, pControl);

	if(GetLayout())
		GetLayout()->OnInsertControl(nControl);

	return true;
}

bool CMPFrameContainer::RemoveControlAt(uint32 nControl)
{
	if(m_Controls.size() <= nControl)
		return false;

	if(m_Controls[nControl])
		m_Controls[nControl]->SetContainer(NULL);

	m_Controls.erase(m_Controls.begin() + nControl);

	if(GetLayout())
		GetLayout()->OnRemoveControl(nControl);

	return true;
}

bool CMPFrameContainer::RemoveControl(CMPFrameControl* pControl)
{
	for(uint32 nControl = 0; nControl < m_Controls.size(); nControl++)
	{
		if(m_Controls[nControl] == pControl)
			return RemoveControlAt(nControl);
	}

	return false;
}

CMPFrameControl* CMPFrameContainer::GetControl(uint32 nControl)
{
	if(m_Controls.size() <= nControl)
		return NULL;

	return m_Controls[nControl];
}

void CMPFrameContainer::SetLayout(CMPFrameLayout* pLayout)
{
	if(m_pLayout)
	{
		if(m_pLayout != pLayout)
			m_pLayout->Release();
		m_pLayout = pLayout;
	}
	else
	{
		m_pLayout = pLayout;
	}
}

void CMPFrameContainer::SetRect(CRect rcControl)
{
	SetWindowPos(NULL, rcControl.left, rcControl.top, rcControl.Width(), rcControl.Height(), SWP_NOZORDER);

	if(GetLayout())
		GetLayout()->Arrange();
}

void CMPFrameContainer::GetRect(RECT* pRect)
{
	::GetWindowRect(m_hWnd, pRect);

	if(GetParent())
		GetParent()->ScreenToClient(pRect);

	SIZE szMin = { 0, 0 };
	GetMinSize(&szMin, false);

	pRect->right	= pRect->left + szMin.cx;
	pRect->bottom	= pRect->top + szMin.cy;
}

void CMPFrameContainer::GetMinSize(SIZE* pSize, bool bLayout)
{
	CRect rcLayout;
	m_pLayout->GetSize(&rcLayout, bLayout);

	pSize->cx = LTMAX(pSize->cx, rcLayout.right - rcLayout.left);
	pSize->cy = LTMAX(pSize->cy, rcLayout.bottom - rcLayout.top);

	pSize->cx += m_rcMargins.left + m_rcMargins.right;
	pSize->cy += m_rcMargins.top + m_rcMargins.bottom;
}

void CMPFrameContainer::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);

	if(GetLayout())
		GetLayout()->Arrange();
}

//the owner of the frames handles all the messages
BOOL CMPFrameContainer::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	CWnd* pParent = GetParent();
	if(pParent)
		return pParent->OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);

	return CDialog::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}

BOOL CMPFrameContainer::PreTranslateMessage(MSG* pMsg)
{
	CWnd* pParent = GetParent();
	if(pParent)
		return pParent->PreTranslateMessage(pMsg);

	return CDialog::PreTranslateMessage(pMsg);
}

BOOL CMPFrameContainer::OnEraseBkgnd(CDC* pDC)
{
	return CWnd::OnEraseBkgnd(pDC);
}

void CMPFrameContainer::OnPaint()
{
	CPaintDC dc(this);
}

IMPLEMENT_DYNAMIC(CMPFrameSplitContainer, CMPFrameContainer)

BEGIN_MESSAGE_MAP(CMPFrameSplitContainer, CMPFrameContainer)
END_MESSAGE_MAP()

CMPFrameSplitContainer::CMPFrameSplitContainer(int nID) :
	m_pContainerA(NULL),
	m_pContainerB(NULL),
	m_pSplitter(NULL),
	m_nID(nID)
{
	m_eType = eControl_SplitContainer;
}

CMPFrameSplitContainer::~CMPFrameSplitContainer()
{
	if(m_pContainerA)
	{
		m_pContainerA->Release();
		m_pContainerA = NULL;
	}

	if(m_pContainerB)
	{
		m_pContainerB->Release();
		m_pContainerB = NULL;
	}

	if(m_pSplitter)
	{
		DestroySimpleSplitter(m_pSplitter);
		m_pSplitter = NULL;
	}
}

void CMPFrameSplitContainer::SetRect(CRect rcControl)
{
	CMPFrameContainer::SetRect(rcControl);

	CRect rcClient = rcControl;
	::OffsetRect(&rcClient, -rcControl.left, -rcControl.top);

	if(m_pSplitter)
		m_pSplitter->RecalcLayout(&rcClient, NULL);
}

IMPLEMENT_DYNAMIC(CMPFrameTabContainer, CMPFrameContainer)

BEGIN_MESSAGE_MAP(CMPFrameTabContainer, CMPFrameContainer)
	ON_NOTIFY_EX_RANGE(TCN_SELCHANGE, 0, 0xFFFF, OnSelChange)
END_MESSAGE_MAP()

CMPFrameTabContainer::CMPFrameTabContainer(UINT nID) :
	m_nID(nID)
{
	m_eType = eControl_TabContainer;
}

CMPFrameTabContainer::~CMPFrameTabContainer()
{
	for(uint32 nTab = 0; nTab < m_Tabs.size(); nTab++)
	{
		m_Tabs[nTab]->Release();
	}
}

CMPFrameContainer* CMPFrameTabContainer::GetTab(uint32 nTab)
{
	if(nTab >= m_Tabs.size())
		return NULL;

	return m_Tabs[nTab];
}

void CMPFrameTabContainer::SetRect(CRect rcControl)
{
	CMPFrameContainer::SetRect(rcControl);

	if(::IsWindow(m_TabCtrl.GetSafeHwnd()))
	{
		RECT rcTab;
		m_TabCtrl.GetWindowRect(&rcTab);
		ScreenToClient(&rcTab);
		m_TabCtrl.AdjustRect(FALSE, &rcTab);

		for(uint32 nTab = 0; nTab < m_Tabs.size(); nTab++)
		{
			CMPFrameContainer* pTab = m_Tabs[nTab];
			if(pTab)
				pTab->SetRect(rcTab);
		}
	}
}

void CMPFrameTabContainer::ShowTab(uint32 nTab)
{
	if(nTab < m_Tabs.size())
	{
		m_Tabs[nTab]->ShowWindow(SW_SHOW);

		for(uint32 nCurr = 0; nCurr < m_Tabs.size(); nCurr++)
		{
			if(nCurr != nTab)
				m_Tabs[nCurr]->ShowWindow(SW_HIDE);
		}
	}
}

BOOL CMPFrameTabContainer::OnSelChange(UINT nID, NMHDR* pNotify, LRESULT* pResult)
{
	if(nID == m_nID)
	{
		CTabCtrl* pTabCtrl = (CTabCtrl*)GetDlgItem(nID);
		if(pTabCtrl)
			ShowTab(pTabCtrl->GetCurSel());
	}

	return FALSE;
}

BOOL CMPFrameTabContainer::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	//we have to see when the user changes the tab
	if(GetParent() && (HIWORD(nCode) == WM_NOTIFY))
	{
		AFX_NOTIFY* pNotify = (AFX_NOTIFY*)pExtra;
		if(pNotify && pNotify->pNMHDR && (pNotify->pNMHDR->code == TCN_SELCHANGE))
			CDialog::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
	}

	return CMPFrameContainer::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}
