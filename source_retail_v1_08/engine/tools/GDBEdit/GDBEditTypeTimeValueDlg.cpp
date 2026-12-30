#include "stdafx.h"
#include "GDBEditTypeTimeValueDlg.h"
#include "GDBEditTypeTimeView.h"
#include "GDBEditTypeTime.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeTimeValueDlg, CGDBEditListTypeDlg)

CGDBEditTypeTimeValueDlg::CGDBEditTypeTimeValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeTimeValueDlg::~CGDBEditTypeTimeValueDlg()
{
}

void CGDBEditTypeTimeValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1028, m_Edit);
	DDX_Control(pDX, 1029, m_Preview);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeTimeValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
	ON_CONTROL_RANGE(EN_KILLFOCUS, 1028, 1028, OnEditKillFocus)
	ON_EN_CHANGE(1028, OnEditChange)
END_MESSAGE_MAP()

BOOL CGDBEditTypeTimeValueDlg::CreateValueDlg(IGDBEditTypeView* pView, int32 nValue, CWnd* pParent)
{
	m_nValue = nValue;
	wchar_t szValue[50];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", nValue);
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeTimeValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_Edit.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Edit.SetEventMask(ENM_CHANGE);
	wchar_t szValue[50];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", m_nValue);
	m_Edit.SetWindowText(szValue);
	return TRUE;
}

void CGDBEditTypeTimeValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
}

void CGDBEditTypeTimeValueDlg::UpdateValue()
{
	CString sText;
	m_Edit.GetWindowText(sText);
	swscanf(sText, L"%d", &m_nValue);
	CGDBEditTypeTime* pType = static_cast<CGDBEditTypeTime*>(m_pView->m_pParentType);
	if (!pType->GetTimeAttribData()->m_bAllowNegative)
		m_nValue = abs(m_nValue);
	wchar_t szValue[50];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", m_nValue);
	m_sText = szValue;
}

void CGDBEditTypeTimeValueDlg::OnEditKillFocus(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	CString sText;
	pEdit->GetWindowText(sText);
	int32 nTime = 0;
	swscanf(sText, L"%d", &nTime);
	CGDBEditTypeTime* pType = static_cast<CGDBEditTypeTime*>(m_pView->m_pParentType);
	if (!pType->GetTimeAttribData()->m_bAllowNegative)
		nTime = abs(nTime);
	sText.Format(L"%d", nTime);
	pEdit->SetWindowText(sText);
}

void CGDBEditTypeTimeValueDlg::OnEditChange()
{
	CString sText;
	m_Edit.GetWindowText(sText);
	int32 nTime = _wtoi(sText);
	int nHours = 0, nMinutes = 0, nSeconds = 0, nMillis = 0;
	static_cast<CGDBEditTypeTime*>(m_pView->m_pParentType)->SplitTime(nTime, nHours, nMinutes, nSeconds, nMillis);

	wchar_t szValue[200];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%s %dh : %.2dm : %.2ds : %.3dms",
		nTime < 0 ? L"-" : L"", nHours, nMinutes, nSeconds, nMillis);
	m_Preview.SetWindowText(szValue);
}
