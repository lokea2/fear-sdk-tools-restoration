// FloatSpinCtrl.cpp: a spin button for real values
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "FloatSpinCtrl.h"

IMPLEMENT_DYNAMIC(CFloatSpinCtrl, CSpinButtonCtrl)

BEGIN_MESSAGE_MAP(CFloatSpinCtrl, CSpinButtonCtrl)
	ON_WM_CREATE()
	ON_WM_VSCROLL_REFLECT()
END_MESSAGE_MAP()

CFloatSpinCtrl::CFloatSpinCtrl()
{
	m_fMin = 0.0;
	m_fMax = 1.0;
}

CFloatSpinCtrl::~CFloatSpinCtrl()
{
}

int CFloatSpinCtrl::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CSpinButtonCtrl::OnCreate(lpCreateStruct) == -1)
		return -1;

	UDACCEL aAccel[6];

	SetRange32(0, SPIN_RANGE);

	aAccel[0].nSec = 1;
	aAccel[0].nInc = 10;
	aAccel[1].nSec = 2;
	aAccel[1].nInc = 100;
	aAccel[2].nSec = 3;
	aAccel[2].nInc = 1000;
	aAccel[3].nSec = 4;
	aAccel[3].nInc = 10000;
	aAccel[4].nSec = 5;
	aAccel[4].nInc = 100000;
	aAccel[5].nSec = 6;
	aAccel[5].nInc = 1000000;
	SetAccel(6, aAccel);

	return 0;
}

void CFloatSpinCtrl::PreSubclassWindow()
{
	UDACCEL aAccel[6];

	SetRange32(0, SPIN_RANGE);

	aAccel[0].nSec = 1;
	aAccel[0].nInc = 10;
	aAccel[1].nSec = 2;
	aAccel[1].nInc = 100;
	aAccel[2].nSec = 3;
	aAccel[2].nInc = 1000;
	aAccel[3].nSec = 4;
	aAccel[3].nInc = 10000;
	aAccel[4].nSec = 5;
	aAccel[4].nInc = 100000;
	aAccel[5].nSec = 6;
	aAccel[5].nInc = 1000000;
	SetAccel(6, aAccel);

	CSpinButtonCtrl::PreSubclassWindow();
}

double CFloatSpinCtrl::GetPos()
{
	double fPos = GetPos32() * (1.0 / SPIN_RANGE);
	return (m_fMax - m_fMin) * fPos + m_fMin;
}

void CFloatSpinCtrl::UpdateBuddy()
{
	CString sPos;
	sPos.Format("%f", GetPos());

	CWnd* pBuddy = GetBuddy();
	if (pBuddy)
		pBuddy->SetWindowText(sPos);
}

void CFloatSpinCtrl::VScroll(UINT nSBCode, UINT nPos)
{
	if (nSBCode != SB_ENDSCROLL)
		UpdateBuddy();
}

void CFloatSpinCtrl::GetRange(float& fMin, float& fMax) const
{
	fMin = (float)m_fMin;
	fMax = (float)m_fMax;
}

void CFloatSpinCtrl::SetRange(float fMin, float fMax)
{
	m_fMin = fMin;
	m_fMax = fMax;
	UpdateBuddy();
}

double CFloatSpinCtrl::SetPos(float fPos, bool bUpdateBuddy)
{
	double fOldPos = GetPos32() * (1.0 / SPIN_RANGE);
	double fRange = m_fMax - m_fMin;
	fOldPos = fRange * fOldPos + m_fMin;

	SetPos32((int)((fPos - m_fMin) / fRange * SPIN_RANGE));
	if (bUpdateBuddy)
		UpdateBuddy();

	return fOldPos;
}
