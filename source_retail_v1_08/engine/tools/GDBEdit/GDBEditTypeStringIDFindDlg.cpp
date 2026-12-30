#include "stdafx.h"
#include "GDBEditTypeStringIDFindDlg.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeStringIDFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeStringIDFindDlg, CDialog)
	ON_WM_SIZE()
END_MESSAGE_MAP()

CGDBEditTypeStringIDFindDlg::CGDBEditTypeStringIDFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeStringIDFindDlg::~CGDBEditTypeStringIDFindDlg()
{
}

void CGDBEditTypeStringIDFindDlg::EnableControls(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
	m_MatchCase.EnableWindow(bEnable);
	m_WholeWord.EnableWindow(bEnable);
}

void CGDBEditTypeStringIDFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1103, m_Find);
	DDX_Control(pDX, 1104, m_Replace);
	DDX_Control(pDX, 1112, m_MatchCase);
	DDX_Control(pDX, 1113, m_WholeWord);
}

bool CGDBEditTypeStringIDFindDlg::GetFindValue(std::wstring& sValue)
{
	return GetText(&m_Find, sValue);
}

bool CGDBEditTypeStringIDFindDlg::GetReplaceValue(std::wstring& sValue)
{
	return GetText(&m_Replace, sValue);
}

BOOL CGDBEditTypeStringIDFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Find.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Replace.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);

	CRect Rect;
	GetClientRect(&Rect);
	int nHeight = Rect.Height();
	int nWidth = Rect.Width();
	ResizeControl(&m_Find, nWidth, nHeight);
	ResizeControl(&m_Replace, nWidth, nHeight);
	return TRUE;
}

void CGDBEditTypeStringIDFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	ResizeControl(&m_Find, cx, cy);
	ResizeControl(&m_Replace, cx, cy);
}

bool CGDBEditTypeStringIDFindDlg::GetText(CRichEditCtrl* pEdit, std::wstring& sText)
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
