//------------------------------------------------------------------
// SimpleSplitter.cpp
//
// (restored from SimpleSplitterA.lib of the FEAR SDK, see SimpleSplitter.h)
//------------------------------------------------------------------
#include "stdafx.h"
#include "SimpleSplitter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

IMPLEMENT_DYNAMIC(CSimpleSplitter, CWnd)

CSimpleSplitter::CSimpleSplitter()
{
	m_dwStyle = 0;
	m_dwFlags = 0;
	m_pSplitterMgr = NULL;
	m_nMinSizeLeftTop = 0;
	m_nMinSizeRightBottom = 0;
	m_nSize = 4;
	m_fRatio = 0.5f;

	m_pBrush = new CBrush;
	m_pBrush->CreateSysColorBrush(COLOR_3DFACE);
	m_pSplitHandler = &m_SplitHandlerDefault;
}

CSimpleSplitter::~CSimpleSplitter()
{
	if(m_pBrush)
	{
		delete m_pBrush;
		m_pBrush = NULL;
	}
}

BEGIN_MESSAGE_MAP(CSimpleSplitter, CWnd)
	ON_WM_PAINT()
	ON_WM_SETCURSOR()
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CSimpleSplitter::Attach(CWnd* pWndLeftTop, CWnd* pWndRightBottom, DWORD dwStyle)
{
	CRect rcLT;
	CRect rcRB;
	CRect rcSplitter;
	CWnd* pWndParent;
	DWORD dwRB;

	// one window class for all splitters
	if(!m_sClassName.length())
	{
		LPCTSTR pszClassName = AfxRegisterWndClass(0, NULL, NULL, NULL);
		m_sClassName = std::basic_string<TCHAR>(pszClassName);
	}

	ASSERT(pWndLeftTop && pWndRightBottom);

	// one direction at most
	ASSERT((dwStyle & SSS_DIRECTION) != SSS_DIRECTION);

	// both windows need the same parent
	if(pWndLeftTop->GetParent() != pWndRightBottom->GetParent())
		return FALSE;

	m_dwStyle = dwStyle;

	pWndParent = pWndLeftTop->GetParent();
	m_pWndLeftTop = pWndLeftTop;
	m_pWndRightBottom = pWndRightBottom;

	m_pWndLeftTop->GetWindowRect(&rcLT);
	m_pWndRightBottom->GetWindowRect(&rcRB);
	pWndParent->ScreenToClient(&rcLT);
	pWndParent->ScreenToClient(&rcRB);

	// without a direction it is found from the positions of the windows
	if(!(m_dwStyle & SSS_DIRECTION))
	{
		if(abs(rcLT.left - rcRB.left) < abs(rcLT.top - rcRB.top))
			m_dwStyle |= SSS_HORZ;
		else
			m_dwStyle |= SSS_VERT;
	}

	switch(m_dwStyle & SSS_DIRECTION)
	{
	case SSS_HORZ:
		rcSplitter.left = rcLT.left;
		rcSplitter.top = rcLT.bottom;
		rcSplitter.right = rcSplitter.left + rcLT.Width();
		rcSplitter.bottom = rcSplitter.top + m_nSize;
		dwRB = (rcRB.bottom > rcSplitter.bottom) ? rcRB.bottom - rcSplitter.bottom : 0;
		m_pWndRightBottom->SetWindowPos(NULL, rcLT.left, rcSplitter.bottom, rcLT.Width(), dwRB, SWP_NOZORDER);
		break;

	case SSS_VERT:
		rcSplitter.left = rcLT.right;
		rcSplitter.top = rcLT.top;
		rcSplitter.right = rcSplitter.left + m_nSize;
		rcSplitter.bottom = rcSplitter.top + rcLT.Height();
		dwRB = (rcRB.right > rcSplitter.right) ? rcRB.right - rcSplitter.right : 0;
		m_pWndRightBottom->SetWindowPos(NULL, rcSplitter.right, rcLT.top, dwRB, rcLT.Height(), SWP_NOZORDER);
		break;
	}

	if(!Create(m_sClassName.data(), _T(""), WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, rcSplitter, pWndParent, 0))
		return FALSE;

	switch(TestStyle(SSS_TRACKMASK))
	{
	case SSS_TRACKSOLID:
		m_pSplitHandler = &m_SplitHandlerXOR;
		break;

	case SSS_TRACKHALFTONE:
		m_pSplitHandler = &m_SplitHandlerMFC;
		break;

	default:
		m_pSplitHandler = &m_SplitHandlerDefault;
		break;
	}

	return TRUE;
}

void CSimpleSplitter::OnPaint()
{
	CPaintDC dc(this);

	CRect rcClient;
	GetClientRect(&rcClient);
	dc.FillRect(&rcClient, m_pBrush);

	if(!TestStyle(SSS_NOEDGE))
	{
		rcClient.InflateRect(-1, -1);
		if((rcClient.Width() > 0) && (rcClient.Height() > 0))
			dc.DrawEdge(&rcClient, BDR_RAISEDINNER, BF_RECT);
	}
}

BOOL CSimpleSplitter::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	::SetCursor(GetCursor());
	return TRUE;
}

BOOL CSimpleSplitter::OnEraseBkgnd(CDC* pDC)
{
	return FALSE;
}
