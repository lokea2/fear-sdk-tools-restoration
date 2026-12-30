#include "stdafx.h"
#include "GDBEditTypeRangeValueDlg.h"
#include "GDBEditTypeRangeView.h"
#include "GDBEditTypeRange.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeRangeValueDlg, CGDBEditListTypeDlg)

BEGIN_MESSAGE_MAP(CGDBEditTypeRangeValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
	ON_CONTROL_RANGE(EN_KILLFOCUS, 1026, 1027, OnEditKillFocus)
END_MESSAGE_MAP()

CGDBEditTypeRangeValueDlg::CGDBEditTypeRangeValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeRangeValueDlg::~CGDBEditTypeRangeValueDlg()
{
}

void CGDBEditTypeRangeValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
}

void CGDBEditTypeRangeValueDlg::OnEditKillFocus(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	CString sText;
	pEdit->GetWindowText(sText);
	float fValue = 0.0f;
	swscanf(sText, L"%f", &fValue);
	Clamp(fValue);
	if (m_bInteger)
		sText.Format(L"%d", (uint32)(uint64)fValue);
	else
		sText.Format(L"%f", fValue);
	pEdit->SetWindowText(sText);
}

void CGDBEditTypeRangeValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1026, m_Low);
	DDX_Control(pDX, 1027, m_High);
}

BOOL CGDBEditTypeRangeValueDlg::CreateValueDlg(IGDBEditTypeView* pView, LTVector2 vRange, CWnd* pParent)
{
	m_vRange = vRange;
	wchar_t szValue[100];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f, %f", m_vRange.x, m_vRange.y);
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeRangeValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_High.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Low.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);

	m_bInteger = false;
	if (m_pView)
	{
		CGDBEditTypeRange* pType = static_cast<CGDBEditTypeRange*>(m_pView->m_pParentType);
		if (pType)
		{
			CGDBEditSchemaAttribDataRange* pData = pType->GetRangeAttribData();
			if (pData)
				m_bInteger = pData->m_bInteger;
		}
	}
	wchar_t szText[50];
	if (m_bInteger)
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%d", (uint32)(uint64)m_vRange.x);
	else
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", m_vRange.x);
	m_Low.SetWindowText(szText);
	if (m_bInteger)
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%d", (uint32)(uint64)m_vRange.y);
	else
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", m_vRange.y);
	m_High.SetWindowText(szText);

	if (!static_cast<CGDBEditTypeRangeView*>(m_pView)->m_nEditChar)
	{
		CRect rc;
		m_Low.GetWindowRect(&rc);
		ScreenToClient(&rc);
		rc.OffsetRect(18, 0);
		if (rc.left <= m_pView->GetClickPoint().x && rc.right >= m_pView->GetClickPoint().x)
		{
			m_Low.SetSel(0, -1);
			m_Low.SetFocus();
			return FALSE;
		}
		m_High.GetWindowRect(&rc);
		ScreenToClient(&rc);
		rc.OffsetRect(18, 0);
		if (rc.left <= m_pView->GetClickPoint().x && rc.right >= m_pView->GetClickPoint().x)
		{
			m_High.SetSel(0, -1);
			m_High.SetFocus();
			return FALSE;
		}
	}
	return TRUE;
}

void CGDBEditTypeRangeValueDlg::Clamp(float& fValue)
{
	CGDBEditTypeRange* pType = static_cast<CGDBEditTypeRange*>(m_pView->m_pParentType);
	CGDBEditSchemaAttribDataRange* pData = pType->GetRangeAttribData();
	float fMin = pData->m_fMin;
	float fMax = pData->m_fMax;
	bool bInteger = pData->m_bInteger;
	fValue = max(fMin, min(fMax, fValue));
	if (bInteger)
		fValue = (float)floor(fValue);
}

void CGDBEditTypeRangeValueDlg::UpdateValue()
{
	CString sText;
	m_Low.GetWindowText(sText);
	swscanf(sText, L"%f", &m_vRange.x);
	m_High.GetWindowText(sText);
	swscanf(sText, L"%f", &m_vRange.y);
	Clamp(m_vRange.x);
	Clamp(m_vRange.y);
	m_vRange.y = max(m_vRange.x, m_vRange.y);

	wchar_t szValue[100];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f, %f", m_vRange.x, m_vRange.y);
	m_sText = szValue;
}
