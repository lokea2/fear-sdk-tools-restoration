#include "stdafx.h"
#include "GDBEdit.h"
#include "resource.h"
#include "WarningAdvancedSettingsDlg.h"

IMPLEMENT_DYNAMIC(CWarningAdvancedSettingsDlg, CDialog)
BEGIN_MESSAGE_MAP(CWarningAdvancedSettingsDlg, CDialog)
END_MESSAGE_MAP()

CWarningAdvancedSettingsDlg::CWarningAdvancedSettingsDlg(CWnd* pParent) : CDialog(IDD_ADVANCED_WARNING,pParent)
{
}
CWarningAdvancedSettingsDlg::~CWarningAdvancedSettingsDlg()
{
}
int CWarningAdvancedSettingsDlg::DoModal()
{
    if(theApp.GetProfileInt(L"General", L"Warning.Advanced.Settings",0))
        return IDOK;
    return CDialog::DoModal();
}
void CWarningAdvancedSettingsDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1230,m_Icon);
    DDX_Control(pDX,1202,m_Check);
}
BOOL CWarningAdvancedSettingsDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_Icon.SetIcon(::LoadIcon(NULL,IDI_WARNING));
    return TRUE;
}
void CWarningAdvancedSettingsDlg::OnOK()
{
    theApp.WriteProfileInt(L"General",L"Warning.Advanced.Settings",m_Check.GetCheck() == BST_CHECKED);
    CDialog::OnOK();
}
void CWarningAdvancedSettingsDlg::OnCancel()
{
    theApp.WriteProfileInt(L"General",L"Warning.Advanced.Settings",m_Check.GetCheck() == BST_CHECKED);
    CDialog::OnCancel();
}
