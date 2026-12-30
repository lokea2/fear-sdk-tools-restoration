#include "stdafx.h"
#include "SettingsBaseDlg.h"
#include "ThemeMgr.h"
IMPLEMENT_DYNAMIC(CSettingsBaseDlg,CPropertySheet)
BEGIN_MESSAGE_MAP(CSettingsBaseDlg,CPropertySheet)
END_MESSAGE_MAP()
CSettingsBaseDlg::CSettingsBaseDlg(LPCTSTR szCaption,CWnd* pParent,UINT nPage)
    : CPropertySheet(szCaption,pParent,nPage)
{
}
CSettingsBaseDlg::~CSettingsBaseDlg()
{
}
int CSettingsBaseDlg::DoModal()
{
    m_psh.dwFlags &= ~PSH_HASHELP;
    return CPropertySheet::DoModal();
}
BOOL CSettingsBaseDlg::OnInitDialog()
{
    BOOL bResult=CPropertySheet::OnInitDialog();
    CThemeMgr::DisableTheme(GetTabControl());
    return bResult;
}
