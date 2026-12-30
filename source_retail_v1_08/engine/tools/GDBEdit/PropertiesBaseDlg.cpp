#include "stdafx.h"
#include "PropertiesBaseDlg.h"
#include "ThemeMgr.h"
IMPLEMENT_DYNAMIC(CPropertiesBaseDlg, CPropertySheet)
BEGIN_MESSAGE_MAP(CPropertiesBaseDlg,CPropertySheet)
END_MESSAGE_MAP()
CPropertiesBaseDlg::CPropertiesBaseDlg(LPCTSTR szCaption, CWnd* pParent, UINT nPage)
    : CPropertySheet(szCaption, pParent, nPage)
{
}
CPropertiesBaseDlg::~CPropertiesBaseDlg()
{
}
int CPropertiesBaseDlg::DoModal()
{
    m_psh.dwFlags &= ~PSH_HASHELP;
    return CPropertySheet::DoModal();
}
BOOL CPropertiesBaseDlg::OnInitDialog()
{
    BOOL bResult=CPropertySheet::OnInitDialog();
    CThemeMgr::DisableTheme(GetTabControl());
    return bResult;
}
