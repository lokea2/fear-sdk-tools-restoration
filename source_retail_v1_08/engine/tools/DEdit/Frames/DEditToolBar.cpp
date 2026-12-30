// A toolbar with the dotted gripper of the editor.

#include "bdefs.h"
#include "dedit.h"
#include "dedittoolbar.h"

IMPLEMENT_DYNAMIC(CDEditToolbar, CToolBar)

BEGIN_MESSAGE_MAP(CDEditToolbar, CToolBar)
	ON_WM_SETCURSOR()
END_MESSAGE_MAP()

CDEditToolbar::CDEditToolbar()
{
}

CDEditToolbar::~CDEditToolbar()
{
}

// The bars have no borders
void CDEditToolbar::DrawBorders(CDC* pDC, CRect& rect)
{
}

void CDEditToolbar::DrawGripper(CDC* pDC, const CRect& rect)
{
	HDC hDC = ::GetWindowDC(GetSafeHwnd());
	HGDIOBJ hOldPen = ::SelectObject(hDC, ::CreatePen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW)));

	m_rcGripper = rect;
	pDC->FillSolidRect(&rect, ::GetSysColor(COLOR_BTNFACE));

	if(IsHorzDocked())
	{
		m_rcGripper.right = m_rcGripper.left + 12;
		m_rcGripper.left += 4;
		m_rcGripper.top += 6;
		m_rcGripper.bottom -= 10;
		m_rcGripper.right -= 4;

		for(int nY = m_rcGripper.top; nY <= m_rcGripper.bottom; nY += 2)
		{
			::MoveToEx(hDC, m_rcGripper.left, nY, NULL);
			::LineTo(hDC, m_rcGripper.right, nY);
		}
	}
	else if(IsVertDocked())
	{
		m_rcGripper.bottom = m_rcGripper.top + 12;
		m_rcGripper.top += 4;
		m_rcGripper.left += 6;
		m_rcGripper.right -= 10;
		m_rcGripper.bottom -= 4;

		for(int nX = m_rcGripper.left; nX <= m_rcGripper.right; nX += 2)
		{
			::MoveToEx(hDC, nX, m_rcGripper.top, NULL);
			::LineTo(hDC, nX, m_rcGripper.bottom);
		}
	}

	::DeleteObject(::SelectObject(hDC, hOldPen));
	::ReleaseDC(GetSafeHwnd(), hDC);
}

BOOL CDEditToolbar::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if(!IsFloating())
	{
		CPoint ptCursor;
		::GetCursorPos(&ptCursor);
		ScreenToClient(&ptCursor);

		CRect rcWindow;
		GetWindowRect(&rcWindow);
		ScreenToClient(&rcWindow);

		ptCursor.x -= rcWindow.left;
		ptCursor.y -= rcWindow.top;

		CRect rcGripper = m_rcGripper;
		rcGripper.InflateRect(6, 6);
		if(rcGripper.PtInRect(ptCursor))
		{
			::SetCursor(::LoadCursor(NULL, IDC_SIZEALL));
			return TRUE;
		}
	}

	return CToolBar::OnSetCursor(pWnd, nHitTest, message);
}
