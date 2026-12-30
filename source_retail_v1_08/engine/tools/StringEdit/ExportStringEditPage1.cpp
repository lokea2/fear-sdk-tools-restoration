#include "stdafx.h"
#include "resource.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "StringEditWizards.h"

IMPLEMENT_DYNAMIC(CExportStringEditPage1, CPropertyPage)

BEGIN_MESSAGE_MAP(CExportStringEditPage1, CPropertyPage)
END_MESSAGE_MAP()

CExportStringEditPage1::CExportStringEditPage1(CStringEditExportCore* pExporter) :
	CPropertyPage(IDD_EXPORT_STRINGEDIT_PAGE1),
	m_pExporter(pExporter)
{
	GetPSP().dwFlags |= PSP_USETITLE;
}

CExportStringEditPage1::~CExportStringEditPage1()
{
}

void CExportStringEditPage1::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_LIST_COLUMNS, m_Columns);
}

BOOL CExportStringEditPage1::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Columns.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_Columns.InsertColumn(0, L"", LVCFMT_LEFT, 420);
	return TRUE;
}

BOOL CExportStringEditPage1::OnSetActive()
{
	m_Columns.DeleteAllItems();
	CImportStringEditWizard* pWizard = (CImportStringEditWizard*)GetParent();
	if(pWizard)
	{
		pWizard->SetTitle(L"StringEdit Export Wizard - Step 1 of 1");
		pWizard->SetWizardButtons(PSWIZB_FINISH);
		CStringEditDoc* pDoc = pWizard->GetDocument();
		if(pDoc)
		{
			m_Selection.insert(m_Selection.end(), pDoc->m_Columns.size(), true);
			for(uint32 nColumn = 0; nColumn < pDoc->m_Columns.size(); ++nColumn)
			{
				std::wstring sName(pDoc->m_Columns[nColumn].m_sName.c_str());
				int nItem = m_Columns.InsertItem(m_Columns.GetItemCount(), sName.c_str());
				m_Columns.SetItemData(nItem, nColumn);
				m_Columns.SetCheck(nItem, TRUE);
			}
		}
	}
	return CPropertyPage::OnSetActive();
}

BOOL CExportStringEditPage1::OnWizardFinish()
{
	GetParent();
	for(uint32 nItem = 0; nItem < (uint32)m_Columns.GetItemCount(); ++nItem)
	{
		bool bChecked = (m_Columns.GetCheck(nItem) == TRUE);
		m_Selection[m_Columns.GetItemData(nItem)] = bChecked;
	}
	return CPropertyPage::OnWizardFinish();
}
