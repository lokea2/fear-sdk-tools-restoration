#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ReplaceDlg.h"

IMPLEMENT_DYNAMIC(CReplaceDlg, CDialog)

BEGIN_MESSAGE_MAP(CReplaceDlg, CDialog)
	ON_BN_CLICKED(IDC_YES, OnYes)
	ON_BN_CLICKED(IDC_YESTOALL, OnYesToAll)
	ON_BN_CLICKED(IDC_NO_BUTTON, OnNo)
	ON_BN_CLICKED(IDC_CANCEL, OnCancelAll)
END_MESSAGE_MAP()

CReplaceDlg::CReplaceDlg(LPCTSTR pszFile, uint64 nExistingSize, uint64 nNewSize, CWnd* pParent)
	: CDialog(IDD, pParent), m_sFile(pszFile), m_nExistingSize(nExistingSize), m_nNewSize(nNewSize)
{
	m_hIcon = NULL;
	m_hFileIcon = NULL;
}

CReplaceDlg::~CReplaceDlg()
{
	if(m_hIcon)
	{
		DestroyIcon(m_hIcon);
		m_hIcon = NULL;
	}
	if(m_hFileIcon)
	{
		DestroyIcon(m_hFileIcon);
		m_hFileIcon = NULL;
	}
}

void CReplaceDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_REPLACE_ICON, m_IconStatic);
	DDX_Control(pDX, IDC_REPLACE_PROMPT, m_PromptStatic);
	DDX_Control(pDX, IDC_EXISTING_TYPE, m_ExistingTypeStatic);
	DDX_Control(pDX, IDC_EXISTING_SIZE, m_ExistingSizeStatic);
	DDX_Control(pDX, IDC_NEW_TYPE, m_NewTypeStatic);
	DDX_Control(pDX, IDC_NEW_SIZE, m_NewSizeStatic);
	DDX_Control(pDX, IDC_EXISTING_ICON, m_ExistingIconStatic);
	DDX_Control(pDX, IDC_NEW_ICON, m_NewIconStatic);
}

BOOL CReplaceDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_hIcon = LoadShellIcon(146, 32);
	m_IconStatic.SetIcon(m_hIcon);

	CString sPrompt;
	sPrompt.Format(IDS_REPLACE_PROMPT, m_sFile);
	m_PromptStatic.SetWindowText(sPrompt);

	SHFILEINFO Info = { 0 };
	SHGetFileInfo(m_sFile, FILE_ATTRIBUTE_NORMAL, &Info, sizeof(Info), SHGFI_ICON | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);
	m_ExistingIconStatic.SetIcon(Info.hIcon);
	m_NewIconStatic.SetIcon(Info.hIcon);
	m_hFileIcon = Info.hIcon;

	CString sSize;
	CString sBytes;
	theApp.FormatSize(m_nExistingSize, sSize);
	sBytes.Format(_T(" (%I64d bytes)"), m_nExistingSize);
	theApp.InsertSeparators(sBytes);
	CString sExistingSize;
	sExistingSize.Format(IDS_REPLACE_SIZE, sSize + sBytes);
	m_ExistingSizeStatic.SetWindowText(sExistingSize);

	theApp.FormatSize(m_nNewSize, sSize);
	sBytes.Format(_T(" (%I64d bytes)"), m_nNewSize);
	theApp.InsertSeparators(sBytes);
	CString sNewSize;
	sNewSize.Format(IDS_REPLACE_SIZE, sSize + sBytes);
	m_NewSizeStatic.SetWindowText(sNewSize);

	CString sType;
	sType.Format(IDS_REPLACE_MODIFIED, Info.szTypeName);
	m_ExistingTypeStatic.SetWindowText(sType);
	m_NewTypeStatic.SetWindowText(sType);
	return TRUE;
}

void CReplaceDlg::OnYes()
{
	EndDialog(IDYES);
}

void CReplaceDlg::OnYesToAll()
{
	EndDialog(IDC_YES_TO_ALL);
}

void CReplaceDlg::OnNo()
{
	EndDialog(IDNO);
}

void CReplaceDlg::OnCancelAll()
{
	EndDialog(IDCANCEL);
}
