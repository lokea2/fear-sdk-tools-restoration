#include "stdafx.h"
#include "resource.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "StringEditWizards.h"

IMPLEMENT_DYNAMIC(CImportTextFilePage2, CPropertyPage)

BEGIN_MESSAGE_MAP(CImportTextFilePage2, CPropertyPage)
END_MESSAGE_MAP()

CImportTextFilePage2::CImportTextFilePage2(CStringEditImportText* pImporter) :
	CPropertyPage(IDD_IMPORT_TEXTFILE_PAGE2),
	m_pImporter(pImporter)
{
	GetPSP().dwFlags |= PSP_USETITLE;
}

CImportTextFilePage2::~CImportTextFilePage2()
{
}

void CImportTextFilePage2::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_LIST_COLUMNS, m_Columns);
}

BOOL CImportTextFilePage2::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Columns.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_Columns.InsertColumn(0, L"", LVCFMT_LEFT, 380);
	return TRUE;
}

BOOL CImportTextFilePage2::OnSetActive()
{
	m_Columns.DeleteAllItems();
	CImportStringEditWizard* pWizard = (CImportStringEditWizard*)GetParent();
	if(pWizard)
	{
		pWizard->SetTitle(L"Text Import Wizard - Step 2 of 2");
		pWizard->SetWizardButtons(PSWIZB_BACK | PSWIZB_FINISH);
		CStringEditDoc* pDoc = pWizard->GetDocument();
		if(pDoc)
		{
			m_Selection.insert(m_Selection.end(), m_pImporter->GetColumns().size(), false);
			for(uint32 nColumn = 0; nColumn < m_pImporter->GetColumns().size(); ++nColumn)
			{
				std::wstring sName(m_pImporter->GetColumns()[nColumn].m_sName);
				int nItem = m_Columns.InsertItem(m_Columns.GetItemCount(), sName.c_str());
				m_Columns.SetItemData(nItem, nColumn);
				if(pDoc->m_Settings.IsKey(L"Import", m_pImporter->GetColumns()[nColumn].m_sName.c_str()))
				{
					bool bImport = pDoc->m_Settings.ReadBoolean(L"Import", m_pImporter->GetColumns()[nColumn].m_sName.c_str());
					m_Columns.SetCheck(nItem, bImport);
				}
			}
		}
	}
	return CPropertyPage::OnSetActive();
}

BOOL CImportTextFilePage2::OnWizardFinish()
{
	GetParent();
	for(uint32 nItem = 0; nItem < (uint32)m_Columns.GetItemCount(); ++nItem)
	{
		bool bChecked = (m_Columns.GetCheck(nItem) == TRUE);
		m_Selection[m_Columns.GetItemData(nItem)] = bChecked;
	}
	return CPropertyPage::OnWizardFinish();
}
