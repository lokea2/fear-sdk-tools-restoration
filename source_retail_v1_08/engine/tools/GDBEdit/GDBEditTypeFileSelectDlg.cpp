#include "stdafx.h"
#include "GDBEditTypeFileSelectDlg.h"
#include "GDBEditTypeFileView.h"
#include "GDBEditTypeFile.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFileSelectDlg, CDialog)
BEGIN_MESSAGE_MAP(CGDBEditTypeFileSelectDlg, CDialog)
	ON_BN_CLICKED(1023, OnExecute)
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

CGDBEditTypeFileSelectDlg::CGDBEditTypeFileSelectDlg(CWnd* pParent)
	: CDialog(IDD, pParent)
{
}

CGDBEditTypeFileSelectDlg::~CGDBEditTypeFileSelectDlg()
{
}

BOOL CGDBEditTypeFileSelectDlg::Create(CGDBEditTypeFileView* pView, CWnd* pParent)
{
	m_pView = pView;
	return CDialog::Create(IDD, pParent);
}

void CGDBEditTypeFileSelectDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1023, m_Execute);
}

BOOL CGDBEditTypeFileSelectDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_Execute, L"Execute");
	m_Execute.SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(SYSTEM_FONT), TRUE);
	return FALSE;
}

BOOL CGDBEditTypeFileSelectDlg::PreTranslateMessage(MSG* pMessage)
{
	if (::IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMessage);
	return CDialog::PreTranslateMessage(pMessage);
}

void CGDBEditTypeFileSelectDlg::OnExecute()
{
	((CGDBEditTypeFile*)m_pView->GetParentType())->ExecuteValue(m_pView->GetSelected());
}

BOOL CGDBEditTypeFileSelectDlg::OnEraseBkgnd(CDC* pDC)
{
	return CDialog::OnEraseBkgnd(pDC);
}
