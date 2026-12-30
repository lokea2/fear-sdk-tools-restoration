#include "stdafx.h"
#include "GDBEditTypeRangeFindDlg.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeRangeFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeRangeFindDlg, CDialog)
	ON_WM_SIZE()
	ON_CONTROL_RANGE(EN_KILLFOCUS, 1145, 1148, OnEditKillFocus)
END_MESSAGE_MAP()

CGDBEditTypeRangeFindDlg::CGDBEditTypeRangeFindDlg(CWnd* pParent)
	: CDialog(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeRangeFindDlg::~CGDBEditTypeRangeFindDlg()
{
}

void CGDBEditTypeRangeFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
}

void CGDBEditTypeRangeFindDlg::OnEditKillFocus(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	CString sText;
	pEdit->GetWindowText(sText);
	float fValue = 0.0f;
	int nRead = swscanf(sText, L"%f", &fValue);
	if (nRead == 0 || nRead == EOF)
		pEdit->SetWindowText(L"");
	else
	{
		sText.Format(L"%f", fValue);
		pEdit->SetWindowText(sText);
	}
}

void CGDBEditTypeRangeFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1145, m_FindLow);
	DDX_Control(pDX, 1146, m_FindHigh);
	DDX_Control(pDX, 1147, m_ReplaceLow);
	DDX_Control(pDX, 1148, m_ReplaceHigh);
}

void CGDBEditTypeRangeFindDlg::EnableControls(bool bEnable)
{
	m_FindLow.EnableWindow(bEnable);
	m_FindHigh.EnableWindow(bEnable);
	m_ReplaceHigh.EnableWindow(bEnable);
	m_ReplaceLow.EnableWindow(bEnable);
}

BOOL CGDBEditTypeRangeFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_FindLow.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_FindHigh.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_ReplaceLow.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_ReplaceHigh.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_FindLow.SetWindowText(L"0.000000");
	m_FindHigh.SetWindowText(L"0.000000");
	m_ReplaceLow.SetWindowText(L"0.000000");
	m_ReplaceHigh.SetWindowText(L"0.000000");

	CRect rc;
	GetClientRect(&rc);
	return TRUE;
}

LTVector2 CGDBEditTypeRangeFindDlg::GetFindValue()
{
	std::wstring sText;
	LTVector2 vRange;
	GetText(&m_FindLow, sText);
	swscanf(sText.c_str(), L"%f", &vRange.x);
	GetText(&m_FindHigh, sText);
	swscanf(sText.c_str(), L"%f", &vRange.y);
	return vRange;
}

LTVector2 CGDBEditTypeRangeFindDlg::GetReplaceValue()
{
	std::wstring sText;
	LTVector2 vRange;
	GetText(&m_ReplaceLow, sText);
	swscanf(sText.c_str(), L"%f", &vRange.x);
	GetText(&m_ReplaceHigh, sText);
	swscanf(sText.c_str(), L"%f", &vRange.y);
	return vRange;
}

bool CGDBEditTypeRangeFindDlg::HasFindLow() const
{
	return m_FindLow.GetWindowTextLength() != 0;
}

bool CGDBEditTypeRangeFindDlg::HasFindHigh() const
{
	return m_FindHigh.GetWindowTextLength() != 0;
}

bool CGDBEditTypeRangeFindDlg::GetText(CRichEditCtrl* pEdit, std::wstring& sText)
{
	GETTEXTLENGTHEX Length;
	Length.codepage = 1200;
	Length.flags = GTL_DEFAULT;
	DWORD nBytes = pEdit->SendMessage(EM_GETTEXTLENGTHEX, (WPARAM)&Length) * 2 + 2;
	char* szText = new char[nBytes];
	GETTEXTEX Text = { 0 };
	Text.cb = nBytes;
	Text.codepage = 1200;
	Text.flags = GT_DEFAULT;
	pEdit->SendMessage(EM_GETTEXTEX, (WPARAM)&Text, (LPARAM)szText);
	sText = (const wchar_t*)szText;
	delete[] szText;
	return true;
}
