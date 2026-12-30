#include "stdafx.h"
#include "ColorButton.h"
#include "MPColorDialog.h"

CColorButton::CColorButton()
{
}

CColorButton::~CColorButton()
{
}

BEGIN_MESSAGE_MAP(CColorButton, CButton)
	ON_CONTROL_REFLECT(BN_CLICKED, OnClicked)
END_MESSAGE_MAP()

BOOL CColorButton::Create(LPCTSTR pszText, DWORD dwStyle, const RECT& rc, CWnd* pParent, UINT nID)
{
	return CButton::Create(pszText, dwStyle | BS_OWNERDRAW, rc, pParent, nID);
}

void CColorButton::DrawItem(LPDRAWITEMSTRUCT pDrawItem)
{
	CDC* pDC = GetDC();
	CRect rc;
	GetClientRect(&rc);

	CBrush br;
	br.CreateSolidBrush(RGB(m_nRed, m_nGreen, m_nBlue));
	CBrush* pOldBrush = pDC->SelectObject(&br);
	pDC->PatBlt(rc.left, rc.top, rc.Width(), rc.Height(), PATCOPY);
	pDC->SelectObject(pOldBrush);
	pDC->DrawEdge(&rc, EDGE_RAISED, BF_RECT);
	ReleaseDC(pDC);
}

void CColorButton::OnClicked()
{
	CMPColorDialog dlg(RGB(m_nRed, m_nGreen, m_nBlue), CC_RGBINIT | CC_FULLOPEN | CC_ANYCOLOR, this);
	if (dlg.DoModal() == IDOK)
	{
		CMPColor Color = dlg.GetMPColor();
		m_nRed = Color.GetR();
		m_nGreen = Color.GetG();
		m_nBlue = Color.GetB();
		Invalidate();
		m_Callback.Call();
	}
}

void CColorButton::SetColor(unsigned int nRed, unsigned int nGreen, unsigned int nBlue)
{
	m_nRed = min(nRed, 255u);
	m_nGreen = min(nGreen, 255u);
	m_nBlue = min(nBlue, 255u);
	Invalidate();
}
