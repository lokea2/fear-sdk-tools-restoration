#include "stdafx.h"
#include "GDBEditTypeFileFindDlg.h"
#include "GDBEdit.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFileFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeFileFindDlg, CDialog)
	ON_WM_SIZE()
	ON_BN_CLICKED(1136, OnBrowseFind)
	ON_BN_CLICKED(1025, OnBrowseReplace)
END_MESSAGE_MAP()

CGDBEditTypeFileFindDlg::CGDBEditTypeFileFindDlg(CWnd* pParent)
	: CDialog(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeFileFindDlg::~CGDBEditTypeFileFindDlg()
{
}

void CGDBEditTypeFileFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1135, m_Find);
	DDX_Control(pDX, 1023, m_Replace);
	DDX_Control(pDX, 1136, m_BrowseFind);
	DDX_Control(pDX, 1025, m_BrowseReplace);
}

BOOL CGDBEditTypeFileFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Find.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Replace.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	CRect rc;
	GetClientRect(rc);
	RepositionControls(rc.Width(), rc.Height());
	return TRUE;
}


void CGDBEditTypeFileFindDlg::ResizeEdit(CWnd* pControl, int cx, int cy)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(rc);
		ScreenToClient(rc);
		pControl->SetWindowPos(NULL, 0, 0, cx - rc.left - 22, rc.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}
}

void CGDBEditTypeFileFindDlg::MoveButton(CWnd* pControl, int cx, int cy)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(rc);
		ScreenToClient(rc);
		pControl->SetWindowPos(NULL, cx - rc.Width(), rc.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CGDBEditTypeFileFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

bool CGDBEditTypeFileFindDlg::GetText(CRichEditCtrl* pEdit, std::wstring& sText)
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

void CGDBEditTypeFileFindDlg::MakeRelative(std::wstring& sPath)
{
	std::wstring sBase((const wchar_t*)theApp.m_sRuntimeDirSlash);
	if (LTSubStrIEquals(sPath.c_str(), sBase.c_str(), sBase.length()))
		sPath.erase(0, sBase.length());
}

void CGDBEditTypeFileFindDlg::OnBrowseFind()
{
	CFileDialog Dlg(TRUE, NULL, NULL, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER | OFN_ENABLESIZING, L"All Files (*.*)|*.*|", this);
	if (Dlg.DoModal() != IDOK)
		return;
	std::wstring sFile((const wchar_t*)Dlg.GetPathName());
	MakeRelative(sFile);
	SETTEXTEX Text;
	Text.codepage = 1200;
	Text.flags = ST_DEFAULT;
	m_Find.SendMessage(EM_SETTEXTEX, (WPARAM)&Text, (LPARAM)sFile.c_str());
}

void CGDBEditTypeFileFindDlg::OnBrowseReplace()
{
	CFileDialog Dlg(TRUE, NULL, NULL, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER | OFN_ENABLESIZING, L"All Files (*.*)|*.*|", this);
	if (Dlg.DoModal() != IDOK)
		return;
	std::wstring sFile((const wchar_t*)Dlg.GetPathName());
	MakeRelative(sFile);
	SETTEXTEX Text;
	Text.codepage = 1200;
	Text.flags = ST_DEFAULT;
	m_Replace.SendMessage(EM_SETTEXTEX, (WPARAM)&Text, (LPARAM)sFile.c_str());
}

void CGDBEditTypeFileFindDlg::EnableValue(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
	m_BrowseFind.EnableWindow(bEnable);
	m_BrowseReplace.EnableWindow(bEnable);
}

bool CGDBEditTypeFileFindDlg::GetFindText(std::wstring& sText)
{
	if (!GetText(&m_Find, sText))
		return false;
	MakeRelative(sText);
	return true;
}

bool CGDBEditTypeFileFindDlg::GetReplaceText(std::wstring& sText)
{
	if (!GetText(&m_Replace, sText))
		return false;
	MakeRelative(sText);
	return true;
}
