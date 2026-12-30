//------------------------------------------------------------------
// SimpleSplitterVert.cpp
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

IMPLEMENT_DYNAMIC(CSimpleSplitterVert, CSimpleSplitter)

CSimpleSplitterVert::CSimpleSplitterVert()
{
	m_hCursor = LoadCursor(AfxGetResourceHandle(), MAKEINTRESOURCE(7001));
	if(!m_hCursor)
		m_hCursor = LoadCursor(NULL, IDC_SIZEWE);
}

CSimpleSplitterVert::~CSimpleSplitterVert()
{
}

BEGIN_MESSAGE_MAP(CSimpleSplitterVert, CSimpleSplitter)
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
END_MESSAGE_MAP()

void CSimpleSplitterVert::RecalcLayout(CRect* pRect, HDWP hDWP)
{
	CRect rcLT;
	CRect rcRB;
	CRect rcSplitter;
	DWORD dwRB;
	CWnd* pWndParent;
	WORD wNewWidth;

	if(!m_pWndLeftTop || !m_pWndRightBottom)
		return;

	pWndParent = m_pWndLeftTop->GetParent();
	if(pRect)
	{
		rcLT.left = pRect->left;
		rcLT.top = pRect->top;
		rcLT.bottom = pRect->bottom;
		rcRB.right = pRect->right;
		rcRB.top = pRect->top;
		rcRB.bottom = pRect->bottom;
		wNewWidth = (WORD)(pRect->Width() * m_fRatio);
	}
	else
	{
		m_pWndLeftTop->GetWindowRect(&rcLT);
		m_pWndRightBottom->GetWindowRect(&rcRB);
		pWndParent->ScreenToClient(&rcLT);
		pWndParent->ScreenToClient(&rcRB);
		wNewWidth = (WORD)((max(rcLT.right, rcRB.right) - min(rcLT.left, rcRB.left)) * m_fRatio);
	}

	rcLT.right = rcLT.left + wNewWidth;

	rcSplitter.left = rcLT.right;
	rcSplitter.top = rcLT.top;
	rcSplitter.right = rcSplitter.left + m_nSize;
	rcSplitter.bottom = rcSplitter.top + rcLT.Height();

	dwRB = (rcRB.right > rcSplitter.right) ? rcRB.right - rcSplitter.right : 0;
	if(hDWP)
		DeferWindowPos(hDWP, m_pWndRightBottom->GetSafeHwnd(), NULL, rcSplitter.right, rcLT.top, dwRB, rcLT.Height(), SWP_NOZORDER);
	else
		m_pWndRightBottom->SetWindowPos(NULL, rcSplitter.right, rcLT.top, dwRB, rcLT.Height(), SWP_NOZORDER);

	if(hDWP)
		DeferWindowPos(hDWP, m_pWndLeftTop->GetSafeHwnd(), NULL, rcLT.left, rcLT.top, rcLT.Width(), rcLT.Height(), SWP_NOZORDER);
	else
		m_pWndLeftTop->SetWindowPos(NULL, rcLT.left, rcLT.top, rcLT.Width(), rcLT.Height(), SWP_NOZORDER);

	if(hDWP)
		DeferWindowPos(hDWP, GetSafeHwnd(), NULL, rcSplitter.left, rcSplitter.top, rcSplitter.Width(), rcSplitter.Height(), SWP_NOZORDER);
	else
		SetWindowPos(NULL, rcSplitter.left, rcSplitter.top, rcSplitter.Width(), rcSplitter.Height(), SWP_NOZORDER);
}

void CSimpleSplitterVert::OnLButtonDown(UINT nFlags, CPoint point)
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
		rcClip.left		= rcLT.left + m_nMinSizeLeftTop;
		rcClip.top		= min(rcLT.top, rcRB.top);
		rcClip.right	= rcRB.right - m_nMinSizeRightBottom;
		rcClip.bottom	= max(rcLT.bottom, rcRB.bottom);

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

void CSimpleSplitterVert::OnLButtonUp(UINT nFlags, CPoint point)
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

void CSimpleSplitterVert::OnMouseMove(UINT nFlags, CPoint point)
{
	if(TestFlag(FLAG_DRAGGING))
	{
		CRect rcWindow;
		CPoint ptCursor;

		m_rcLast = m_rcNew;

		GetWindowRect(&rcWindow);
		GetCursorPos(&ptCursor);

		m_rcNew.left		= ptCursor.x - m_ptClick.x;
		m_rcNew.right	= m_rcNew.left + m_nSize;
		m_rcNew.top		= rcWindow.top;
		m_rcNew.bottom	= rcWindow.bottom;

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

void CSimpleSplitterVert::DragSplitterUpdate()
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
	m_pWndLeftTop->SetWindowPos(NULL, 0, 0, rcSplitter.left - rcLT.left, rcLT.Height(), SWP_NOMOVE | SWP_NOZORDER);
	m_pWndRightBottom->SetWindowPos(NULL, rcSplitter.right, rcRB.top, rcRB.right - rcSplitter.right, rcRB.Height(), SWP_NOZORDER);

	// the share of the first window
	m_pWndLeftTop->GetWindowRect(&rcLT);
	m_pWndRightBottom->GetWindowRect(&rcRB);

	m_fRatio = min(1.0f, max(0.0f, (float)rcLT.Width() / (max(rcLT.right, rcRB.right) - min(rcLT.left, rcRB.left))));

	if(m_pSplitterMgr)
		m_pSplitterMgr->Update();

	if(TestStyle(SSS_NOTIFYPARENT))
		GetParent()->SendMessage(SSM_MOVED, 0, (LPARAM)this);
}
