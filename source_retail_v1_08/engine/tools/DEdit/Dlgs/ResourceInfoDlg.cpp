// ResourceInfoDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "resourceinfodlg.h"

CResourceInfoDlg::CResourceInfoDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CResourceInfoDlg::IDD, pParent)
{
	m_bEnableName = true;
	m_sName = _T("");
	m_sPreview = _T("");
	m_sDescription = _T("");
}

BOOL CResourceInfoDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	UpdateData(FALSE);
	GetDlgItem(IDC_RESOURCE_NAME)->EnableWindow(m_bEnableName ? TRUE : FALSE);

	return TRUE;
}

void CResourceInfoDlg::OnBrowsePreview()
{
	BrowsePreview();
}

void CResourceInfoDlg::BrowsePreview()
{
	UpdateData(TRUE);

	CFileDialog Dlg(TRUE, "bmp", NULL, OFN_FILEMUSTEXIST, "Bitmap Files (*.bmp)|*.bmp|All Files (*.*)|*.*||", this);
	if(Dlg.DoModal() == IDOK)
	{
		m_sPreview = Dlg.GetPathName();
		UpdateData(FALSE);
	}
}

void CResourceInfoDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_RESOURCE_NAME, m_sName);
	DDX_Text(pDX, IDC_RESOURCE_PREVIEW, m_sPreview);
	DDX_Text(pDX, IDC_RESOURCE_DESCRIPTION, m_sDescription);
}

BEGIN_MESSAGE_MAP(CResourceInfoDlg, CDialog)
	ON_BN_CLICKED(IDC_RESOURCE_BROWSE, OnBrowsePreview)
END_MESSAGE_MAP()
