#include "stdafx.h"
#include "GDBEditTypeIntegerFindDlg.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeIntegerFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeIntegerFindDlg, CDialog)
	ON_WM_SIZE()
	ON_EN_KILLFOCUS(1120, OnFindKillFocus)
	ON_EN_KILLFOCUS(1121, OnReplaceKillFocus)
END_MESSAGE_MAP()

CGDBEditTypeIntegerFindDlg::CGDBEditTypeIntegerFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeIntegerFindDlg::~CGDBEditTypeIntegerFindDlg()
{
}

void CGDBEditTypeIntegerFindDlg::EnableControls(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
}

void CGDBEditTypeIntegerFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1120, m_Find);
	DDX_Control(pDX, 1121, m_Replace);
}

BOOL CGDBEditTypeIntegerFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Find.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Replace.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Find.SetWindowText(L"0");
	m_Replace.SetWindowText(L"0");

	CRect Rect;
	GetClientRect(&Rect);
	int nHeight = Rect.Height();
	int nWidth = Rect.Width();
	ResizeControl(&m_Find, nWidth, nHeight);
	ResizeControl(&m_Replace, nWidth, nHeight);
	return TRUE;
}

int32 CGDBEditTypeIntegerFindDlg::GetFindValue()
{
	std::wstring sText;
	GetText(&m_Find, sText);
	return _wtoi(sText.c_str());
}

int32 CGDBEditTypeIntegerFindDlg::GetReplaceValue()
{
	std::wstring sText;
	GetText(&m_Replace, sText);
	return _wtoi(sText.c_str());
}

void CGDBEditTypeIntegerFindDlg::OnFindKillFocus()
{
	CString sText;
	m_Find.GetWindowText(sText);
	int32 nValue = 0;
	swscanf(sText, L"%d", &nValue);
	sText.Format(L"%d", nValue);
	m_Find.SetWindowText(sText);
}

void CGDBEditTypeIntegerFindDlg::OnReplaceKillFocus()
{
	CString sText;
	m_Replace.GetWindowText(sText);
	int32 nValue = 0;
	swscanf(sText, L"%d", &nValue);
	sText.Format(L"%d", nValue);
	m_Replace.SetWindowText(sText);
}

void CGDBEditTypeIntegerFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	ResizeControl(&m_Find, cx, cy);
	ResizeControl(&m_Replace, cx, cy);
}

bool CGDBEditTypeIntegerFindDlg::GetText(CRichEditCtrl* pEdit, std::wstring& sText)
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
