#include "stdafx.h"
#include "PropertiesSheet.h"

IMPLEMENT_DYNAMIC(CPropertiesSheet, CPropertySheet)

BEGIN_MESSAGE_MAP(CPropertiesSheet, CPropertySheet)
END_MESSAGE_MAP()

CPropertiesSheet::CPropertiesSheet(LPCTSTR pszCaption, CWnd* pParentWnd, UINT iSelectPage)
	: CPropertySheet(pszCaption, pParentWnd, iSelectPage)
{
}

CPropertiesSheet::~CPropertiesSheet()
{
}
