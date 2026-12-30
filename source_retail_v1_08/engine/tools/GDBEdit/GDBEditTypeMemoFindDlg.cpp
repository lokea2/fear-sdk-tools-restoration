#include "stdafx.h"
#include "GDBEditTypeMemoFindDlg.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeMemoFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeMemoFindDlg, CDialog)
	ON_WM_SIZE()
END_MESSAGE_MAP()

CGDBEditTypeMemoFindDlg::CGDBEditTypeMemoFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeMemoFindDlg::~CGDBEditTypeMemoFindDlg()
{
}

void CGDBEditTypeMemoFindDlg::EnableControls(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
	m_MatchCase.EnableWindow(bEnable);
	m_WholeWord.EnableWindow(bEnable);
}

void CGDBEditTypeMemoFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1105, m_Find);
	DDX_Control(pDX, 1106, m_Replace);
	DDX_Control(pDX, 1114, m_MatchCase);
	DDX_Control(pDX, 1115, m_WholeWord);
}

bool CGDBEditTypeMemoFindDlg::GetFindValue(std::wstring& sValue)
{
	return GetText(&m_Find, sValue);
}

bool CGDBEditTypeMemoFindDlg::GetReplaceValue(std::wstring& sValue)
{
	return GetText(&m_Replace, sValue);
}

BOOL CGDBEditTypeMemoFindDlg::OnInitDialog()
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

void CGDBEditTypeMemoFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	ResizeControl(&m_Find, cx, cy);
	ResizeControl(&m_Replace, cx, cy);
}

bool CGDBEditTypeMemoFindDlg::GetText(CRichEditCtrl* pEdit, std::wstring& sText)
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
