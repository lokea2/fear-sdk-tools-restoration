#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "DeferDeprecatedAttribDlg.h"

IMPLEMENT_DYNAMIC(CDeferDeprecatedAttribDlg,CDialog)
BEGIN_MESSAGE_MAP(CDeferDeprecatedAttribDlg, CDialog)
END_MESSAGE_MAP()
CDeferDeprecatedAttribDlg::CDeferDeprecatedAttribDlg(CWnd* pParent) : CDialog(228,pParent)
{
}
CDeferDeprecatedAttribDlg::~CDeferDeprecatedAttribDlg()
{
}
void CDeferDeprecatedAttribDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1178,m_Build);
}
BOOL CDeferDeprecatedAttribDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    wchar_t szBuild[30];
    LTSNPrintF(szBuild,LTARRAYSIZE(szBuild),L"%d",theApp.m_GDBEditMgr.m_nBuild);
    m_Build.SetWindowText(szBuild);
    return TRUE;
}
void CDeferDeprecatedAttribDlg::OnOK()
{
    CString sBuild;
    m_Build.GetWindowText(sBuild);
    m_nBuild=_wtoi(sBuild);
    CDialog::OnOK();
}
