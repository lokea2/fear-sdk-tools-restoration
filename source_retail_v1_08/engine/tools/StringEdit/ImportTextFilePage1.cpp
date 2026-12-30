#include "stdafx.h"
#include "resource.h"
#include "StringEditWizards.h"
#include "MFCUtil.h"

IMPLEMENT_DYNAMIC(CImportTextFilePage1, CPropertyPage)

BEGIN_MESSAGE_MAP(CImportTextFilePage1, CPropertyPage)
END_MESSAGE_MAP()

// Delimiter table name reconstructed.
static uint32 g_Delimiters[] = { L',', L';', L' ', L'\t' };

CImportTextFilePage1::CImportTextFilePage1(CStringEditImportText* pImporter) :
	CPropertyPage(IDD_IMPORT_TEXTFILE_PAGE1),
	m_pImporter(pImporter)
{
	GetPSP().dwFlags |= PSP_USETITLE;
}

CImportTextFilePage1::~CImportTextFilePage1()
{
}

void CImportTextFilePage1::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_COMBO_DELIMITER, m_Encoding);
	DDX_Control(pDX, IDC_COMBO_ENCODING, m_Delimiter);
}

BOOL CImportTextFilePage1::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Encoding.SetCurSel(m_eEncoding);
	for(uint32 nDelimiter = 0; nDelimiter < LTARRAYSIZE(g_Delimiters); ++nDelimiter)
	{
		if(g_Delimiters[nDelimiter] == m_nDelimiter)
		{
			m_Delimiter.SetCurSel(nDelimiter);
			break;
		}
	}
	return TRUE;
}

BOOL CImportTextFilePage1::OnSetActive()
{
	CPropertySheet* pWizard = (CPropertySheet*)GetParent();
	if(pWizard)
	{
		pWizard->SetTitle(L"Text Import Wizard - Step 1 of 2");
		pWizard->SetWizardButtons(PSWIZB_NEXT);
	}
	return CPropertyPage::OnSetActive();
}

LRESULT CImportTextFilePage1::OnWizardNext()
{
	int nIndex = m_Delimiter.GetCurSel();
	if(nIndex >= 0)
		m_nDelimiter = g_Delimiters[nIndex];
	else
	{
		CString sDelimiter;
		m_Delimiter.GetWindowText(sDelimiter);
		m_nDelimiter = sDelimiter[0];
	}

	m_eEncoding = (CStringEditImportText::EEncoding)m_Encoding.GetCurSel();
	switch(m_eEncoding)
	{
	case CStringEditImportText::eANSI:
		if(!m_pImporter->ReadColumns((char)m_nDelimiter))
		{
			CMFCUtil::MessageBox(GetParent(), MB_ICONERROR, 172, 173);
			return -1;
		}
		break;
	case CStringEditImportText::eUTF16LE:
		if(!m_pImporter->ReadColumns((wchar_t)m_nDelimiter))
		{
			CMFCUtil::MessageBox(GetParent(), MB_ICONERROR, 172, 173);
			return -1;
		}
		break;
	case CStringEditImportText::eUTF16BE:
		CMFCUtil::MessageBox(GetParent(), MB_ICONERROR, 174, 175);
		return -1;
	}
	return CPropertyPage::OnWizardNext();
}
