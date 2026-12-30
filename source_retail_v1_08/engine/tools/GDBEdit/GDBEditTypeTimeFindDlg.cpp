#include "stdafx.h"
#include "GDBEditTypeTimeFindDlg.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeTimeFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeTimeFindDlg, CDialog)
	ON_WM_SIZE()
	ON_EN_KILLFOCUS(1143, OnFindKillFocus)
	ON_EN_KILLFOCUS(1144, OnReplaceKillFocus)
END_MESSAGE_MAP()

CGDBEditTypeTimeFindDlg::CGDBEditTypeTimeFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeTimeFindDlg::~CGDBEditTypeTimeFindDlg()
{
}

void CGDBEditTypeTimeFindDlg::EnableControls(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
}

void CGDBEditTypeTimeFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1143, m_Find);
	DDX_Control(pDX, 1144, m_Replace);
}

int32 CGDBEditTypeTimeFindDlg::GetFindValue()
{
	std::wstring sText;
	GetText(&m_Find, sText);
	return _wtoi(sText.c_str());
}

int32 CGDBEditTypeTimeFindDlg::GetReplaceValue()
{
	std::wstring sText;
	GetText(&m_Replace, sText);
	return _wtoi(sText.c_str());
}

void CGDBEditTypeTimeFindDlg::OnFindKillFocus()
{
	CString sText;
	m_Find.GetWindowText(sText);
	int32 nValue = 0;
	swscanf(sText, L"%d", &nValue);
	sText.Format(L"%d", nValue);
	m_Find.SetWindowText(sText);
}

void CGDBEditTypeTimeFindDlg::OnReplaceKillFocus()
{
	CString sText;
	m_Replace.GetWindowText(sText);
	int32 nValue = 0;
	swscanf(sText, L"%d", &nValue);
	sText.Format(L"%d", nValue);
	m_Replace.SetWindowText(sText);
}

void CGDBEditTypeTimeFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	ResizeControl(&m_Find, cx, cy);
	ResizeControl(&m_Replace, cx, cy);
}

BOOL CGDBEditTypeTimeFindDlg::OnInitDialog()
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

bool CGDBEditTypeTimeFindDlg::GetText(CRichEditCtrl* pEdit, std::wstring& sText)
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
