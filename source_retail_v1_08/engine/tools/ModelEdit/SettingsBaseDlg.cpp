// SettingsBaseDlg.cpp: the sheet with the settings of ModelEdit
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "SettingsBaseDlg.h"

IMPLEMENT_DYNAMIC(CSettingsBaseDlg, CPropertySheet)

CSettingsBaseDlg::CSettingsBaseDlg(UINT nIDCaption, CWnd* pParentWnd, UINT iSelectPage)
	: CPropertySheet(nIDCaption, pParentWnd, iSelectPage)
{
	m_psh.dwFlags &= ~PSH_HASHELP;
}

CSettingsBaseDlg::CSettingsBaseDlg(LPCTSTR pszCaption, CWnd* pParentWnd, UINT iSelectPage)
	: CPropertySheet(pszCaption, pParentWnd, iSelectPage)
{
	m_psh.dwFlags &= ~PSH_HASHELP;
}

CSettingsBaseDlg::~CSettingsBaseDlg()
{
}

BEGIN_MESSAGE_MAP(CSettingsBaseDlg, CPropertySheet)
END_MESSAGE_MAP()

INT_PTR CSettingsBaseDlg::DoModal()
{
	m_psh.dwFlags &= ~PSH_HASHELP;

	return CPropertySheet::DoModal();
}
