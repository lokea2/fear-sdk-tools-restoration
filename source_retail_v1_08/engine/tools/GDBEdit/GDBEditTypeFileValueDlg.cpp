#include "stdafx.h"
#include "GDBEditTypeFileValueDlg.h"
#include "GDBEditTypeFile.h"
#include "GDBEditTypeView.h"
#include "GDBEditListViewList.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFileValueDlg, CGDBEditListTypeDlg)
BEGIN_MESSAGE_MAP(CGDBEditTypeFileValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
	ON_BN_CLICKED(1024, OnBrowse)
	ON_BN_CLICKED(1023, OnExecute)
END_MESSAGE_MAP()

CGDBEditTypeFileValueDlg::CGDBEditTypeFileValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeFileValueDlg::~CGDBEditTypeFileValueDlg()
{
}

BOOL CGDBEditTypeFileValueDlg::CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent)
{
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

void CGDBEditTypeFileValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1022, m_Edit);
	DDX_Control(pDX, 1024, m_Browse);
	DDX_Control(pDX, 1023, m_Execute);
}

BOOL CGDBEditTypeFileValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_bCancelled = false;
	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_Browse, L"Browse");
	m_ToolTip.AddTool(&m_Execute, L"Execute");
	m_Execute.SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(SYSTEM_FONT), TRUE);
	m_Browse.SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(SYSTEM_FONT), TRUE);
	m_Edit.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	SETTEXTEX Text;
	Text.codepage = 1200;
	Text.flags = ST_DEFAULT;
	m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&Text, (LPARAM)m_sText.c_str());
	return TRUE;
}

void CGDBEditTypeFileValueDlg::OnSize(UINT nType, int cx, int cy)
{
	Default();
	if (::IsWindow(m_Edit.GetSafeHwnd()) && ::IsWindow(m_Browse.GetSafeHwnd()) && ::IsWindow(m_Execute.GetSafeHwnd()))
	{
		CRect rc(0, 0, cx, cy);
		rc.DeflateRect(2, 2);
		CRect rcBrowse, rcExecute;
		m_Browse.GetWindowRect(rcBrowse);
		m_Execute.GetWindowRect(rcExecute);
		rc.right -= rcExecute.Width() + rcBrowse.Width();
		m_Edit.SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
		m_Browse.SetWindowPos(NULL, rc.right, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_Execute.SetWindowPos(NULL, rc.right + rcBrowse.Width(), 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CGDBEditTypeFileValueDlg::GetText(std::wstring& sText)
{
	GETTEXTLENGTHEX Length;
	Length.codepage = 1200;
	Length.flags = GTL_DEFAULT;
	DWORD nBytes = m_Edit.SendMessage(EM_GETTEXTLENGTHEX, (WPARAM)&Length) * 2 + 2;
	char* szText = new char[nBytes];
	GETTEXTEX Text = { 0 };
	Text.cb = nBytes;
	Text.codepage = 1200;
	Text.flags = GT_DEFAULT;
	m_Edit.SendMessage(EM_GETTEXTEX, (WPARAM)&Text, (LPARAM)szText);
	sText = (const wchar_t*)szText;
	delete[] szText;
}

void CGDBEditTypeFileValueDlg::UpdateValue()
{
	GetText(m_sText);
}

BOOL CGDBEditTypeFileValueDlg::PreTranslateMessage(MSG* pMessage)
{
	if (::IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMessage);
	return CGDBEditListTypeDlg::PreTranslateMessage(pMessage);
}

void CGDBEditTypeFileValueDlg::OnBrowse()
{
	std::wstring sPath;
	GetText(sPath);
	if (sPath[0])
		GetFileType()->MakeAbsolute(sPath);
	CGDBEditSchemaAttribDataFile* pData = GetFileType()->GetFileAttribData();
	const wchar_t* szPath = sPath.c_str();
	CFileDialog Dlg(TRUE, NULL, szPath, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER | OFN_ENABLESIZING,
		pData->m_sFilter.c_str(), this);
	((CGDBEditListViewList*)GetParent())->m_bDropDownOpen = true;
	if (Dlg.DoModal() == IDOK)
	{
		std::wstring sFile((const wchar_t*)Dlg.GetPathName());
		GetFileType()->MakeRelative(sFile);
		SETTEXTEX Text;
		Text.codepage = 1200;
		Text.flags = ST_DEFAULT;
		m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&Text, (LPARAM)sFile.c_str());
	}
	((CGDBEditListViewList*)GetParent())->m_bDropDownOpen = false;
}

void CGDBEditTypeFileValueDlg::OnExecute()
{
	std::wstring sPath;
	GetText(sPath);
	if (!sPath.length() || !sPath[0])
		return;
	GetFileType()->MakeAbsolute(sPath);
	CGDBEditTypeFile* pType = GetFileType();
	const wchar_t* szPath = sPath.c_str();
	pType->Execute(szPath);
}
