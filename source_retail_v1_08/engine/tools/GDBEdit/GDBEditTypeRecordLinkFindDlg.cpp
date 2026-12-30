#include "stdafx.h"
#include "GDBEditTypeRecordLinkFindDlg.h"
#include "GDBEdit.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeRecordLinkFindDlg, CDialog)
BEGIN_MESSAGE_MAP(CGDBEditTypeRecordLinkFindDlg, CDialog)
	ON_WM_SIZE()
END_MESSAGE_MAP()

CGDBEditTypeRecordLinkFindDlg::CGDBEditTypeRecordLinkFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
}

CGDBEditTypeRecordLinkFindDlg::~CGDBEditTypeRecordLinkFindDlg()
{
}

void CGDBEditTypeRecordLinkFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1100, m_Find);
	DDX_Control(pDX, 1080, m_Replace);
}

BOOL CGDBEditTypeRecordLinkFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	CRect Rect;
	GetClientRect(&Rect);
	int nHeight = Rect.Height();
	int nWidth = Rect.Width();
	ResizeControl(&m_Find, nWidth, nHeight);
	ResizeControl(&m_Replace, nWidth, nHeight);

	CWaitCursor WaitCursor;
	theApp.m_GDBEditMgr.EnumerateRecords(AddRecord, this);
	m_Find.SetCurSel(0);
	m_Replace.SetCurSel(0);
	return TRUE;
}

bool CGDBEditTypeRecordLinkFindDlg::AddRecord(CGDBEditRecord* pRecord, void* pUser)
{
	CGDBEditTypeRecordLinkFindDlg* pDlg = static_cast<CGDBEditTypeRecordLinkFindDlg*>(pUser);
	std::wstring sPath;
	theApp.m_GDBEditMgr.GetVirtualRecordPath(pRecord, sPath);
	pDlg->m_Replace.AddString(sPath.c_str());
	pDlg->m_Find.AddString(sPath.c_str());
	return true;
}

void CGDBEditTypeRecordLinkFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	ResizeControl(&m_Find, cx, cy);
	ResizeControl(&m_Replace, cx, cy);
}

bool CGDBEditTypeRecordLinkFindDlg::GetText(CComboBox& Combo, std::wstring& sText)
{
	CString sValue;
	Combo.GetLBText(Combo.GetCurSel(), sValue);
	sText = (const wchar_t*)sValue;
	return true;
}

void CGDBEditTypeRecordLinkFindDlg::EnableValue(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
}
