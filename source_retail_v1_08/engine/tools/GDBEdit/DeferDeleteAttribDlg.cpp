#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "DeferDeleteAttribDlg.h"
#include <htmlhelp.h>

IMPLEMENT_DYNAMIC(CDeferDeleteAttribDlg,CDialog)
BEGIN_MESSAGE_MAP(CDeferDeleteAttribDlg,CDialog)
    ON_WM_HELPINFO()
END_MESSAGE_MAP()
CDeferDeleteAttribDlg::CDeferDeleteAttribDlg(CWnd* pParent) : CDialog(229,pParent)
{
}
CDeferDeleteAttribDlg::~CDeferDeleteAttribDlg()
{
}
void CDeferDeleteAttribDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1179,m_Build);
}
BOOL CDeferDeleteAttribDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    wchar_t szBuild[30];
    LTSNPrintF(szBuild,LTARRAYSIZE(szBuild),L"%d",theApp.m_GDBEditMgr.m_nBuild);
    m_Build.SetWindowText(szBuild);
    return TRUE;
}
void CDeferDeleteAttribDlg::OnOK()
{
    CString sBuild;
    m_Build.GetWindowText(sBuild);
    m_nBuild=_wtoi(sBuild);
    CDialog::OnOK();
}
BOOL CDeferDeleteAttribDlg::OnHelpInfo(HELPINFO* pHelpInfo)
{
    static DWORD aHelpIDs[]={1179,2162492571u,0,0};
    CString sHelp(AfxGetApp()->m_pszHelpFilePath);
    sHelp+=L"::/popup.txt";
    ::HtmlHelp(AfxGetMainWnd()->GetSafeHwnd(),sHelp,HH_TP_HELP_CONTEXTMENU,(DWORD_PTR)aHelpIDs);
    return CWnd::OnHelpInfo(pHelpInfo);
}
