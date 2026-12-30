// MissingDependencyDlg.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "MissingDependencyDlg.h"

IMPLEMENT_DYNAMIC(CMissingDependencyDlg, CDialog)

BEGIN_MESSAGE_MAP(CMissingDependencyDlg, CDialog)
END_MESSAGE_MAP()

CMissingDependencyDlg::CMissingDependencyDlg(CWnd* pParent, const std::vector<CString>* pFileList) :
	CDialog(CMissingDependencyDlg::IDD, pParent),
	m_pFileList(pFileList)
{
}

CMissingDependencyDlg::~CMissingDependencyDlg()
{
}

void CMissingDependencyDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_FILES, m_FileEdit);
}

BOOL CMissingDependencyDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	CString sFiles;
	uint32 nFileCount = (uint32)m_pFileList->size();
	for(uint32 nFile = 0; nFile < nFileCount; nFile++)
	{
		sFiles += (*m_pFileList)[nFile];
		sFiles += "\r\n";
	}
	m_FileEdit.SetWindowText(sFiles);

	MessageBeep(MB_ICONERROR);
	return TRUE;
}
