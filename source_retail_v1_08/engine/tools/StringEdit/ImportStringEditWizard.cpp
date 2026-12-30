#include "stdafx.h"
#include "StringEditWizards.h"

IMPLEMENT_DYNAMIC(CImportStringEditWizard, CPropertySheet)

BEGIN_MESSAGE_MAP(CImportStringEditWizard, CPropertySheet)
END_MESSAGE_MAP()

CImportStringEditWizard::CImportStringEditWizard(UINT nCaptionID, CWnd* pParent, UINT nPage) :
	CPropertySheet(nCaptionID, pParent, nPage)
{
	SetWizardMode();
}

CImportStringEditWizard::~CImportStringEditWizard()
{
}

INT_PTR CImportStringEditWizard::DoModal(CStringEditDoc* pDoc)
{
	m_pDoc = pDoc;
	return CPropertySheet::DoModal();
}
