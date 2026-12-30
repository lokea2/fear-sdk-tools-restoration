//------------------------------------------------------------------
// SimpleSplitterHorz.cpp
//
// (restored from SimpleSplitterA.lib of the FEAR SDK, see SimpleSplitter.h)
//------------------------------------------------------------------
#include "stdafx.h"
#include "SimpleSplitter.h"
#include "SimpleSplitterMgr.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

IMPLEMENT_DYNAMIC(CSimpleSplitterHorz, CSimpleSplitter)

CSimpleSplitterHorz::CSimpleSplitterHorz()
{
	m_hCursor = LoadCursor(AfxGetResourceHandle(), MAKEINTRESOURCE(7000));
	if(!m_hCursor)
		m_hCursor = LoadCursor(NULL, IDC_SIZENS);
}

CSimpleSplitterHorz::~CSimpleSplitterHorz()
{
}

BEGIN_MESSAGE_MAP(CSimpleSplitterHorz, CSimpleSplitter)
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
END_MESSAGE_MAP()

void CSimpleSplitterHorz::RecalcLayout(CRect* pRect, HDWP hDWP)
{
	CRect rcLT;
	CRect rcRB;
	CRect rcSplitter;
	DWORD dwRB;
	CWnd* pWndParent;
	WORD wNewHeight;

	if(!m_pWndLeftTop || !m_pWndRightBottom)
		return;

	pWndParent = m_pWndLeftTop->GetParent();
	if(pRect)
	{
		rcLT.left = pRect->left;
		rcLT.right = pRect->right;
		rcLT.top = pRect->top;
		rcRB.left = pRect->left;
		rcRB.right = pRect->right;
		rcRB.bottom = pRect->bottom;
		wNewHeight = (WORD)(pRect->Height() * m_fRatio);
	}
	else
	{
		m_pWndLeftTop->GetWindowRect(&rcLT);
		m_pWndRightBottom->GetWindowRect(&rcRB);
		pWndParent->ScreenToClient(&rcLT);
		pWndParent->ScreenToClient(&rcRB);
		wNewHeight = (WORD)((max(rcLT.bottom, rcRB.bottom) - min(rcLT.top, rcRB.top)) * m_fRatio);
	}

	rcLT.bottom = rcLT.top + wNewHeight;

	rcSplitter.left = rcLT.left;
	rcSplitter.top = rcLT.bottom;
	rcSplitter.right = rcSplitter.left + rcLT.Width();
	rcSplitter.bottom = rcSplitter.top + m_nSize;

	if(hDWP)
		DeferWindowPos(hDWP, m_pWndLeftTop->GetSafeHwnd(), NULL, rcLT.left, rcLT.top, rcLT.Width(), rcLT.Height(), SWP_NOZORDER);
	else
		m_pWndLeftTop->SetWindowPos(NULL, rcLT.left, rcLT.top, rcLT.Width(), rcLT.Height(), SWP_NOZORDER);

	dwRB = (rcRB.bottom > rcSplitter.bottom) ? rcRB.bottom - rcSplitter.bottom : 0;
	if(hDWP)
		DeferWindowPos(hDWP, m_pWndRightBottom->GetSafeHwnd(), NULL, rcLT.left, rcSplitter.bottom, rcLT.Width(), dwRB, SWP_NOZORDER);
	else
		m_pWndRightBottom->SetWindowPos(NULL, rcLT.left, rcSplitter.bottom, rcLT.Width(), dwRB, SWP_NOZORDER);

	if(hDWP)
		DeferWindowPos(hDWP, GetSafeHwnd(), NULL, rcSplitter.left, rcSplitter.top, rcSplitter.Width(), rcSplitter.Height(), SWP_NOZORDER);
	else
		SetWindowPos(NULL, rcSplitter.left, rcSplitter.top, rcSplitter.Width(), rcSplitter.Height(), SWP_NOZORDER);
}

void CSimpleSplitterHorz::OnLButtonDown(UINT nFlags, CPoint point)
{
	if(m_pWndLeftTop && m_pWndRightBottom)
	{
		CWnd* pWndParent = m_pWndLeftTop->GetParent();

		CRect rcLT;
		CRect rcRB;
		m_pWndLeftTop->GetWindowRect(&rcLT);
		m_pWndRightBottom->GetWindowRect(&rcRB);

		// the cursor has to stay in the windows
		CRect rcClip;
		rcClip.left		= rcLT.left;
		rcClip.top		= rcLT.top + m_nMinSizeLeftTop + point.y;
		rcClip.right	= rcRB.right;
		rcClip.bottom	= rcRB.bottom - m_nMinSizeRightBottom - m_nSize + point.y + 1;

		m_ptClick = point;
		m_rcLast.SetRectEmpty();
		m_rcNew.SetRectEmpty();

		if(TestStyle(SSS_CLIPCHILDREN))
		{
			m_dwParentStyle = GetWindowLong(pWndParent->GetSafeHwnd(), GWL_STYLE);
			SetWindowLong(pWndParent->GetSafeHwnd(), GWL_STYLE, m_dwParentStyle | WS_CLIPCHILDREN);
			pWndParent->SetWindowPos(NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_FRAMECHANGED);
		}

		m_pSplitHandler->Begin(m_rcNew, m_rcLast);

		ClipCursor(&rcClip);
		SetFlag(FLAG_DRAGGING);
		SetCapture();

		if(TestStyle(SSS_NOTIFYPARENT))
			GetParent()->SendMessage(SSM_BEGINTRACK, 0, (LPARAM)this);
	}
	else
	{
		CWnd::OnLButtonDown(nFlags, point);
	}
}

void CSimpleSplitterHorz::OnLButtonUp(UINT nFlags, CPoint point)
{
	if(TestFlag(FLAG_DRAGGING))
	{
		CWnd* pWndParent = m_pWndLeftTop->GetParent();

		m_rcLast = m_rcNew;
		m_pSplitHandler->End(m_rcNew, m_rcLast);

		if(TestStyle(SSS_CLIPCHILDREN))
		{
			SetWindowLong(pWndParent->GetSafeHwnd(), GWL_STYLE, m_dwParentStyle);
			m_pWndLeftTop->GetParent();
		}

		DragSplitterUpdate();
		ClearFlag(FLAG_DRAGGING);
		ReleaseCapture();
		ClipCursor(NULL);

		if(TestStyle(SSS_NOTIFYPARENT))
			GetParent()->SendMessage(SSM_ENDTRACK, 0, (LPARAM)this);
	}
	else
	{
		CWnd::OnLButtonUp(nFlags, point);
	}
}

void CSimpleSplitterHorz::OnMouseMove(UINT nFlags, CPoint point)
{
	if(TestFlag(FLAG_DRAGGING))
	{
		CRect rcWindow;
		CPoint ptCursor;

		m_rcLast = m_rcNew;

		GetWindowRect(&rcWindow);
		GetCursorPos(&ptCursor);

		m_rcNew.left		= rcWindow.left;
		m_rcNew.top		= ptCursor.y - m_ptClick.y;
		m_rcNew.right	= rcWindow.right;
		m_rcNew.bottom	= m_rcNew.top + m_nSize;

		switch(m_pSplitHandler->Drag(m_rcNew, m_rcLast))
		{
		case SPLITRETURN_UPDATE:
			DragSplitterUpdate();
			break;
		}
	}
	else
	{
		CWnd::OnMouseMove(nFlags, point);
	}
}

void CSimpleSplitterHorz::DragSplitterUpdate()
{
	if(m_rcNew.IsRectEmpty())
		return;

	CWnd* pWndParent = m_pWndLeftTop->GetParent();

	CRect rcSplitter = m_rcNew;
	pWndParent->ScreenToClient(&rcSplitter);

	CRect rcLT;
	CRect rcRB;
	m_pWndLeftTop->GetWindowRect(&rcLT);
	m_pWndRightBottom->GetWindowRect(&rcRB);
	pWndParent->ScreenToClient(&rcLT);
	pWndParent->ScreenToClient(&rcRB);

	MoveWindow(&rcSplitter);
	m_pWndLeftTop->SetWindowPos(NULL, 0, 0, rcLT.Width(), rcSplitter.top - rcLT.top, SWP_NOMOVE | SWP_NOZORDER);
	m_pWndRightBottom->SetWindowPos(NULL, rcRB.left, rcSplitter.bottom, rcRB.Width(), rcRB.bottom - rcSplitter.bottom, SWP_NOZORDER);

	// the share of the first window
	m_pWndLeftTop->GetWindowRect(&rcLT);
	m_pWndRightBottom->GetWindowRect(&rcRB);

	m_fRatio = min(1.0f, max(0.0f, (float)rcLT.Height() / (max(rcLT.bottom, rcRB.bottom) - min(rcLT.top, rcRB.top))));

	if(m_pSplitterMgr)
		m_pSplitterMgr->Update();

	if(TestStyle(SSS_NOTIFYPARENT))
		GetParent()->SendMessage(SSM_MOVED, 0, (LPARAM)this);
}
