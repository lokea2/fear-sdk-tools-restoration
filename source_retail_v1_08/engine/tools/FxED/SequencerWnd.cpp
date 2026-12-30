// SequencerWnd.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "SequencerWnd.h"
#include "SpellDlgBar.h"

CSequencerWnd::CSequencerWnd()
{
	m_bCollapsed = false;
	m_bTracking = false;
	m_bDragging = false;
	m_ptAnchor.y = m_ptAnchor.x = -1;
}

CSequencerWnd::~CSequencerWnd()
{
}

BEGIN_MESSAGE_MAP(CSequencerWnd, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_CREATE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_SETCURSOR()
	ON_WM_MOUSEMOVE()
END_MESSAGE_MAP()

void CSequencerWnd::OnPaint()
{
	CPaintDC dc(this); // device context for painting
}

BOOL CSequencerWnd::OnEraseBkgnd(CDC* pDC)
{
	CRect rc;
	GetClientRect(&rc);

	CRect rcTop(rc.left, rc.top, rc.right, rc.top + 8);
	CRect rcTopGrip(rc.left, rc.top + 8, rc.right, rc.top + 16);
	CRect rcTopBand(rc.left, rc.top + 16, rc.right, rc.top + 24);
	CRect rcFill(rc.left, rc.top + 24, rc.right, rc.bottom - 24);
	CRect rcBottomBand(rc.left, rc.bottom - 24, rc.right, rc.bottom - 16);
	CRect rcBottomGrip(rc.left, rc.bottom - 16, rc.right, rc.bottom - 8);
	CRect rcBottom(rc.left, rc.bottom - 8, rc.right, rc.bottom);

	CBrush brBand;
	CBrush brGrip;
	CBrush brFill;
	brBand.CreatePatternBrush(&m_Band);
	brGrip.CreatePatternBrush(&m_Grip);
	brFill.CreatePatternBrush(&m_Fill);

	pDC->FillRect(&rcTop, &brGrip);
	pDC->FillRect(&rcTopGrip, &brBand);
	pDC->FillRect(&rcTopBand, &brGrip);
	pDC->FillRect(&rcFill, &brFill);
	pDC->FillRect(&rcBottomBand, &brGrip);
	pDC->FillRect(&rcBottomGrip, &brBand);
	pDC->FillRect(&rcBottom, &brGrip);
	pDC->Draw3dRect(&rc, GetSysColor(COLOR_BTNSHADOW), GetSysColor(COLOR_BTNSHADOW));
	return Default();
}

int CSequencerWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	m_Band.LoadBitmap(IDB_SPLITTER_BAND);
	m_Grip.LoadBitmap(IDB_SPLITTER_GRIP);
	m_Fill.LoadBitmap(IDB_SPLITTER_FILL);
	return 0;
}

void CSequencerWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
	CWnd::OnLButtonDown(nFlags, point);
	m_ptAnchor = point;
	SetCapture();
	m_bTracking = true;
	m_bDragging = false;
}

void CSequencerWnd::OnLButtonUp(UINT nFlags, CPoint point)
{
	CWnd::OnLButtonUp(nFlags, point);
	if (!m_bDragging)
	{
		m_bCollapsed = !m_bCollapsed;
		CWnd* pPane = GetParent();
		if (m_bCollapsed)
			((CSpellDlgBar*)pPane)->Collapse();
		else
			((CSpellDlgBar*)pPane)->Restore();
	}

	m_ptAnchor.y = m_ptAnchor.x = -1;
	ReleaseCapture();
	m_bTracking = false;
}

BOOL CSequencerWnd::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	SetCursor(AfxGetApp()->LoadStandardCursor(m_bCollapsed ? IDC_HAND : IDC_SIZEWE));
	return TRUE;
}

void CSequencerWnd::OnMouseMove(UINT nFlags, CPoint point)
{
	CWnd::OnMouseMove(nFlags, point);
	if (!m_bTracking)
		return;

	if (!m_bDragging && abs(point.x - m_ptAnchor.x) >= GetSystemMetrics(SM_CXDRAG))
	{
		m_bDragging = true;
		return;
	}

	if (m_bDragging && !m_bCollapsed)
	{
		int nOffset = point.x - m_ptAnchor.x;
		if (nOffset)
		{
			CSpellDlgBar* pBar = (CSpellDlgBar*)GetParent();
			pBar->ResizeBar(nOffset);
		}
	}
}
