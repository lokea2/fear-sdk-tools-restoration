#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "PropertiesRootPage.h"

IMPLEMENT_DYNAMIC(CPropertiesRootPage, CPropertiesGeneralPage)

BEGIN_MESSAGE_MAP(CPropertiesRootPage, CPropertiesGeneralPage)
	ON_CONTROL_RANGE(BN_CLICKED, IDC_RETAIL, IDC_CRC, OnFlag)
END_MESSAGE_MAP()

CPropertiesRootPage::CPropertiesRootPage(CArchiveEditDoc* pDoc, const std::vector<CString>* pFiles, LPCTSTR pszDirectory, int nFolders)
	: CPropertiesGeneralPage(pDoc, pFiles, pszDirectory, nFolders, _T(""), IDD)
{
}

CPropertiesRootPage::~CPropertiesRootPage()
{
}

void CPropertiesRootPage::DoDataExchange(CDataExchange* pDX)
{
	CPropertiesGeneralPage::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_RETAIL, m_RetailCheck);
	DDX_Control(pDX, IDC_DOWNLOAD, m_DownloadCheck);
	DDX_Control(pDX, IDC_CRC, m_CRCCheck);
}

BOOL CPropertiesRootPage::OnInitDialog()
{
	CPropertiesGeneralPage::OnInitDialog();

	if(m_pDocument && m_pDocument->GetArchiveTree())
	{
		m_RetailCheck.SetCheck(SUCCEEDED(m_pDocument->GetArchiveTree()->IsRetail()));
		m_DownloadCheck.SetCheck(SUCCEEDED(m_pDocument->GetArchiveTree()->IsDownload()));
		m_CRCCheck.SetCheck(SUCCEEDED(m_pDocument->GetArchiveTree()->HasCRC()));
	}

	m_RetailCheck.ShowWindow(SW_HIDE);
	return TRUE;
}

void CPropertiesRootPage::OnFlag(UINT nID)
{
	SetModified(TRUE);
}

BOOL CPropertiesRootPage::OnApply()
{
	if(m_pDocument && m_pDocument->GetArchiveTree())
	{
		if((m_pDocument->GetArchiveTree()->IsRetail() == S_OK) != (m_RetailCheck.GetCheck() == BST_CHECKED))
		{
			m_pDocument->GetArchiveTree()->SetRetail((m_RetailCheck.GetCheck() == BST_CHECKED) ? VARIANT_TRUE : VARIANT_FALSE);
			m_pDocument->SetModifiedFlag();
		}

		if((m_pDocument->GetArchiveTree()->IsDownload() == S_OK) != (m_DownloadCheck.GetCheck() == BST_CHECKED))
		{
			m_pDocument->GetArchiveTree()->SetDownload((m_DownloadCheck.GetCheck() == BST_CHECKED) ? VARIANT_TRUE : VARIANT_FALSE);
			m_pDocument->SetModifiedFlag();
		}

		if((m_pDocument->GetArchiveTree()->HasCRC() == S_OK) != (m_CRCCheck.GetCheck() == BST_CHECKED))
		{
			m_pDocument->GetArchiveTree()->SetCRC((m_CRCCheck.GetCheck() == BST_CHECKED) ? VARIANT_TRUE : VARIANT_FALSE);
			m_pDocument->SetModifiedFlag();
		}
	}

	return CPropertiesGeneralPage::OnApply();
}
