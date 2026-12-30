#include "stdafx.h"
#include "DatabaseSettingsSheet.h"

IMPLEMENT_DYNAMIC(CDatabaseSettingsSheet, CPropertySheet)

CDatabaseSettingsSheet::CDatabaseSettingsSheet(LPCTSTR pszCaption, CWnd* pParentWnd, UINT iSelectPage)
	: CPropertySheet(pszCaption, pParentWnd, iSelectPage)
{
}

CDatabaseSettingsSheet::~CDatabaseSettingsSheet()
{
}

BEGIN_MESSAGE_MAP(CDatabaseSettingsSheet, CPropertySheet)
END_MESSAGE_MAP()

BOOL CDatabaseSettingsSheet::OnInitDialog()
{
	return CPropertySheet::OnInitDialog();
}
