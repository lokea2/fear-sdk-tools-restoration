#include "stdafx.h"
#include "GDBEdit.h"
#include "resource.h"
#include "SourceControlSyncDlg.h"

IMPLEMENT_DYNAMIC(CSourceControlSyncDlg, CDialog)
BEGIN_MESSAGE_MAP(CSourceControlSyncDlg, CDialog)
END_MESSAGE_MAP()

CSourceControlSyncDlg::CSourceControlSyncDlg(CWnd* pParent) : CDialog(IDD_SYNCHRONIZE,pParent)
{
}
CSourceControlSyncDlg::~CSourceControlSyncDlg()
{
}
int CSourceControlSyncDlg::DoModal()
{
    if(theApp.GetProfileInt(L"Source Control",L"Synchronize.Dialog.Ask",0) && !(GetAsyncKeyState(VK_SHIFT)&0x8000))
    {
        switch(theApp.GetProfileInt(L"Source Control",L"Synchronize.Dialog.Preform",3))
        {
        case IDOK: return IDOK;
        case IDCANCEL: return IDCANCEL;
        }
    }
    return CDialog::DoModal();
}
void CSourceControlSyncDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1216,m_Icon);
    DDX_Control(pDX,1217,m_Check);
}
BOOL CSourceControlSyncDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_Icon.SetIcon(::LoadIcon(NULL,IDI_QUESTION));
    CenterWindow();
    UINT nAsk = theApp.GetProfileInt(L"Source Control", L"Synchronize.Dialog.Ask", 0);
    m_Check.SetCheck(nAsk ? TRUE : FALSE);
    return TRUE;
}
void CSourceControlSyncDlg::OnOK()
{
    theApp.WriteProfileInt(L"Source Control",L"Synchronize.Dialog.Ask",m_Check.GetCheck() == BST_CHECKED);
    theApp.WriteProfileInt(L"Source Control",L"Synchronize.Dialog.Preform",IDOK);
    CDialog::OnOK();
}
void CSourceControlSyncDlg::OnCancel()
{
    theApp.WriteProfileInt(L"Source Control",L"Synchronize.Dialog.Ask",m_Check.GetCheck() == BST_CHECKED);
    theApp.WriteProfileInt(L"Source Control",L"Synchronize.Dialog.Preform",IDCANCEL);
    CDialog::OnCancel();
}
