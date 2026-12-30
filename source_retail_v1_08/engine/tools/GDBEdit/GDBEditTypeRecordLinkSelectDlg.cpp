#include "stdafx.h"
#include "GDBEditListViewList.h"
#include "MainFrm.h"
#include "GDBEdit.h"
#include "GDBEditTypeRecordLinkSelectDlg.h"
#include "GDBEditTypeRecordLinkView.h"
#include "GDBEditTypeRecordLinkValueActivateDlg.h"
#include "GDBEditTypeRecordLink.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeRecordLinkSelectDlg, CDialog)
BEGIN_MESSAGE_MAP(CGDBEditTypeRecordLinkSelectDlg, CDialog)
	ON_BN_CLICKED(1032, OnOpen)
	ON_BN_CLICKED(1033, OnBrowse)
	ON_WM_SHOWWINDOW()
END_MESSAGE_MAP()

CGDBEditTypeRecordLinkSelectDlg::CGDBEditTypeRecordLinkSelectDlg(CWnd* pParent)
	: CDialog(IDD, pParent)
{
}

CGDBEditTypeRecordLinkSelectDlg::~CGDBEditTypeRecordLinkSelectDlg()
{
}

BOOL CGDBEditTypeRecordLinkSelectDlg::Create(CGDBEditTypeRecordLinkView* pView, CWnd* pParent)
{
	m_pView = pView;
	return CDialog::Create(IDD, pParent);
}

void CGDBEditTypeRecordLinkSelectDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1032, m_Open);
	DDX_Control(pDX, 1033, m_Browse);
}

BOOL CGDBEditTypeRecordLinkSelectDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_Open, L"Open");
	m_ToolTip.AddTool(&m_Browse, L"Browse");
	m_Open.SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(SYSTEM_FONT), TRUE);
	m_Browse.SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(SYSTEM_FONT), TRUE);
	return FALSE;
}

BOOL CGDBEditTypeRecordLinkSelectDlg::PreTranslateMessage(MSG* pMessage)
{
	if (::IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMessage);
	return CDialog::PreTranslateMessage(pMessage);
}

void CGDBEditTypeRecordLinkSelectDlg::EnableOpen()
{
	if (m_pView->GetLink()->GetValue(m_pView->GetSelected()))
		m_Open.EnableWindow(TRUE);
	else
		m_Open.EnableWindow(FALSE);
}

void CGDBEditTypeRecordLinkSelectDlg::OnOpen()
{
	CGDBEditRecord* pRecord = m_pView->GetLink()->GetValue(m_pView->GetSelected());
	if (!pRecord)
	{
		MessageBox(L"Failed to located record.", L"Invalid Record", MB_ICONERROR);
		return;
	}
	((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, true);
}

void CGDBEditTypeRecordLinkSelectDlg::OnBrowse()
{
	CGDBEditTypeRecordLinkValueActivateDlg Dialog(m_pView->m_pList->GetParentFrame());
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	CGDBEditTypeRecordLinkView* pView = m_pView;
	CGDBEditTypeRecordLink* pLink = pView->GetLink();
	CGDBEditTypeRecordLinkData::TCategories* pCategories = &pLink->GetRecordLinkAttribData()->GetCategories();
	CGDBEditRecord* pRecord = pLink->GetValue(pView->GetSelected());
	if (pList)
		pList->m_bDropDownOpen = true;
	switch (Dialog.DoModal(m_pView->GetLink(), pCategories, pRecord))
	{
	case IDOK:
		m_pView->SetSelectedRecord(Dialog.GetRecord());
		break;
	case CGDBEditTypeRecordLinkValueActivateDlg::RESULT_NONE:
		m_pView->SetSelectedRecord(NULL);
		break;
	}
	if (pList)
		pList->m_bDropDownOpen = false;
}

void CGDBEditTypeRecordLinkSelectDlg::OnShowWindow(BOOL bShow, UINT nStatus)
{
	CDialog::OnShowWindow(bShow, nStatus);
}
