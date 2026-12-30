#include "stdafx.h"
#include "resource.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "StringEditWizards.h"

IMPLEMENT_DYNAMIC(CImportStringEditPage1, CPropertyPage)

BEGIN_MESSAGE_MAP(CImportStringEditPage1, CPropertyPage)
END_MESSAGE_MAP()

CImportStringEditPage1::CImportStringEditPage1(CStringEditImportCore* pImporter) :
	CPropertyPage(IDD_IMPORT_STRINGEDIT_PAGE1),
	m_pImporter(pImporter),
	m_bReadOnly(FALSE)
{
	GetPSP().dwFlags |= PSP_USETITLE;
}

CImportStringEditPage1::~CImportStringEditPage1()
{
}

void CImportStringEditPage1::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_LIST_COLUMNS, m_Files);
	DDX_Control(pDX, IDC_CHECK_SAVE_DEFAULTS, m_SaveDefaults);
	DDX_Control(pDX, IDC_CHECK_READ_ONLY, m_ReadOnly);
}

BOOL CImportStringEditPage1::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Files.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_Files.InsertColumn(0, L"", LVCFMT_LEFT, 420);
	return TRUE;
}

BOOL CImportStringEditPage1::OnSetActive()
{
	m_Files.DeleteAllItems();
	CImportStringEditWizard* pWizard = (CImportStringEditWizard*)GetParent();
	if(pWizard)
	{
		pWizard->SetTitle(L"StringEdit Import Wizard - Step 1 of 1");
		pWizard->SetWizardButtons(PSWIZB_FINISH);
		CStringEditDoc* pDoc = pWizard->GetDocument();
		if(pDoc)
		{
			m_Selection.insert(m_Selection.end(), m_pImporter->GetFiles().size(), false);
			for(uint32 nFile = 0; nFile < m_pImporter->GetFiles().size(); ++nFile)
			{
				std::wstring sName(m_pImporter->GetFiles()[nFile].m_sFile.c_str());
				pDoc->GetLanguageName(sName);
				int nItem = m_Files.InsertItem(m_Files.GetItemCount(), sName.c_str());
				m_Files.SetItemData(nItem, nFile);
				if(pDoc->m_Settings.IsKey(L"Import", m_pImporter->GetFiles()[nFile].m_sFile.c_str()))
					m_Files.SetCheck(nItem, pDoc->m_Settings.ReadBoolean(L"Import", m_pImporter->GetFiles()[nFile].m_sFile.c_str()));
				else
					m_Files.SetCheck(nItem, TRUE);
			}
		}
	}
	return CPropertyPage::OnSetActive();
}

BOOL CImportStringEditPage1::OnWizardFinish()
{
	bool bSaveDefaults = (m_SaveDefaults.GetCheck() == BST_CHECKED);
	m_bReadOnly = (m_ReadOnly.GetCheck() == BST_CHECKED);
	CImportStringEditWizard* pWizard = (CImportStringEditWizard*)GetParent();
	CStringEditDoc* pDoc = NULL;
	if(pWizard)
		pDoc = pWizard->GetDocument();

	for(uint32 nItem = 0; nItem < (uint32)m_Files.GetItemCount(); ++nItem)
	{
		bool bChecked = (m_Files.GetCheck(nItem) == TRUE);
		DWORD_PTR nFile = m_Files.GetItemData(nItem);
		m_Selection[nFile] = bChecked;
		if(bSaveDefaults && pDoc)
			pDoc->m_Settings.WriteBoolean(L"Import", m_pImporter->GetFiles()[nFile].m_sFile.c_str(), bChecked);
	}
	if(bSaveDefaults)
		pDoc->SaveSettings();
	return CPropertyPage::OnWizardFinish();
}
