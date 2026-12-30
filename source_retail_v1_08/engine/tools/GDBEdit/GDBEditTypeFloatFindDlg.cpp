#include "stdafx.h"
#include "GDBEditTypeFloatFindDlg.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFloatFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeFloatFindDlg, CDialog)
	ON_WM_SIZE()
	ON_EN_KILLFOCUS(1122, OnFindKillFocus)
	ON_EN_KILLFOCUS(1123, OnReplaceKillFocus)
END_MESSAGE_MAP()

CGDBEditTypeFloatFindDlg::CGDBEditTypeFloatFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeFloatFindDlg::~CGDBEditTypeFloatFindDlg()
{
}

void CGDBEditTypeFloatFindDlg::EnableControls(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
}

void CGDBEditTypeFloatFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1122, m_Find);
	DDX_Control(pDX, 1123, m_Replace);
}

float CGDBEditTypeFloatFindDlg::GetFindValue()
{
	std::wstring sText;
	GetText(&m_Find, sText);
	float fValue;
	swscanf(sText.c_str(), L"%f", &fValue);
	return fValue;
}

float CGDBEditTypeFloatFindDlg::GetReplaceValue()
{
	std::wstring sText;
	GetText(&m_Replace, sText);
	float fValue;
	swscanf(sText.c_str(), L"%f", &fValue);
	return fValue;
}

void CGDBEditTypeFloatFindDlg::OnFindKillFocus()
{
	CString sText;
	m_Find.GetWindowText(sText);
	float fValue = 0.0f;
	swscanf(sText, L"%f", &fValue);
	sText.Format(L"%f", fValue);
	m_Find.SetWindowText(sText);
}

void CGDBEditTypeFloatFindDlg::OnReplaceKillFocus()
{
	CString sText;
	m_Replace.GetWindowText(sText);
	float fValue = 0.0f;
	swscanf(sText, L"%f", &fValue);
	sText.Format(L"%f", fValue);
	m_Replace.SetWindowText(sText);
}

void CGDBEditTypeFloatFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	ResizeControl(&m_Find, cx, cy);
	ResizeControl(&m_Replace, cx, cy);
}

BOOL CGDBEditTypeFloatFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Find.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Replace.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Find.SetWindowText(L"0.000000");
	m_Replace.SetWindowText(L"0.000000");

	CRect Rect;
	GetClientRect(&Rect);
	int nHeight = Rect.Height();
	int nWidth = Rect.Width();
	ResizeControl(&m_Find, nWidth, nHeight);
	ResizeControl(&m_Replace, nWidth, nHeight);
	return TRUE;
}

bool CGDBEditTypeFloatFindDlg::GetText(CRichEditCtrl* pEdit, std::wstring& sText)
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
