#include "stdafx.h"
#include "resource.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "StringEditWizards.h"

IMPLEMENT_DYNAMIC(CExportTextFilePage1, CPropertyPage)

BEGIN_MESSAGE_MAP(CExportTextFilePage1, CPropertyPage)
END_MESSAGE_MAP()

CExportTextFilePage1::CExportTextFilePage1(CStringEditExportText* pExporter) :
	CPropertyPage(IDD_EXPORT_TEXTFILE_PAGE1),
	m_pExporter(pExporter)
{
}

CExportTextFilePage1::~CExportTextFilePage1()
{
}

void CExportTextFilePage1::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_LIST_COLUMNS, m_Columns);
}

BOOL CExportTextFilePage1::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Columns.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_Columns.InsertColumn(0, L"", LVCFMT_LEFT, 420);
	return TRUE;
}

BOOL CExportTextFilePage1::OnSetActive()
{
	m_Columns.DeleteAllItems();
	CImportStringEditWizard* pWizard = (CImportStringEditWizard*)GetParent();
	if(pWizard)
	{
		pWizard->SetTitle(L"Unicode Text File Export Wizard - Step 1 of 1");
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

BOOL CExportTextFilePage1::OnWizardFinish()
{
	GetParent();
	for(uint32 nItem = 0; nItem < (uint32)m_Columns.GetItemCount(); ++nItem)
	{
		bool bChecked = (m_Columns.GetCheck(nItem) == TRUE);
		m_Selection[m_Columns.GetItemData(nItem)] = bChecked;
	}
	return CPropertyPage::OnWizardFinish();
}
