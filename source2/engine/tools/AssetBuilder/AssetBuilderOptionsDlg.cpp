#include "stdafx.h"
#include "AssetBuilder.h"
#include "AssetBuilderOptionsDlg.h"
#include "AssetPackerList.h"
#include "AssetPacker.h"
#include <atlbase.h>

#define REG_OPTIONS			"Dialogs\\Options"
#define REG_ASSETTYPES		"Dialogs\\Options\\AssetTypes"
#define REG_PLATFORMS		"Dialogs\\Options\\Platforms"
#define REG_PROJECT_LIST	"Software\\Monolith Productions\\FEAR\\AssetBuilder\\Dialogs\\Options\\Recent Project List"
#define REG_LOG_LIST		"Software\\Monolith Productions\\FEAR\\AssetBuilder\\Dialogs\\Options\\Recent Log List"

// The number of files that are remembered
#define MAX_RECENT_FILES	8

IMPLEMENT_DYNAMIC(CAssetBuilderOptionsDlg, CDialog)

CAssetBuilderOptionsDlg::CAssetBuilderOptionsDlg(CWnd* pParent) :
	CDialog(CAssetBuilderOptionsDlg::IDD, pParent),
	m_bFullRebuild(false),
	m_bSourceControl(true),
	m_bPauseWhenDone(true)
{
}

CAssetBuilderOptionsDlg::~CAssetBuilderOptionsDlg()
{
}

void CAssetBuilderOptionsDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_COMBO_PROJECT, m_ctrlProject);
	DDX_Control(pDX, IDC_COMBO_LOG, m_ctrlLog);
	DDX_Control(pDX, IDC_BROWSE_PROJECT, m_ctrlBrowseProject);
	DDX_Control(pDX, IDC_BROWSE_LOG, m_ctrlBrowseLog);
	DDX_Control(pDX, IDC_LIST_ASSET_TYPES, m_ctrlAssetTypes);
	DDX_Control(pDX, IDC_LIST_PLATFORMS, m_ctrlPlatforms);
	DDX_Control(pDX, IDC_CHECK_FULL_REBUILD, m_ctrlFullRebuild);
	DDX_Control(pDX, IDC_CHECK_SOURCE_CONTROL, m_ctrlSourceControl);
	DDX_Control(pDX, IDC_CHECK_PAUSE_WHEN_DONE, m_ctrlPauseWhenDone);
}

BEGIN_MESSAGE_MAP(CAssetBuilderOptionsDlg, CDialog)
	ON_BN_CLICKED(IDC_BROWSE_PROJECT, OnBrowseProject)
	ON_BN_CLICKED(IDC_BROWSE_LOG, OnBrowseLog)
	ON_CBN_EDITCHANGE(IDC_COMBO_PROJECT, OnProjectChanged)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

BOOL CAssetBuilderOptionsDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_ctrlBrowseProject, "Browse");
	m_ToolTip.AddTool(&m_ctrlBrowseLog, "Browse");

	CRect rcList;
	CListCtrl* pList;

	((CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES))->SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP);
	GetDlgItem(IDC_LIST_ASSET_TYPES)->GetWindowRect(&rcList);
	pList = (CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES);
	pList->InsertColumn(0, "Asset", LVCFMT_LEFT, rcList.Width() - 21);

	((CListCtrl*)GetDlgItem(IDC_LIST_PLATFORMS))->SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP);
	GetDlgItem(IDC_LIST_PLATFORMS)->GetWindowRect(&rcList);
	pList = (CListCtrl*)GetDlgItem(IDC_LIST_PLATFORMS);
	pList->InsertColumn(0, "Platform", LVCFMT_LEFT, rcList.Width() - 21);

	AddAssetTypes();

	int nItem = ((CListCtrl*)GetDlgItem(IDC_LIST_PLATFORMS))->InsertItem(0, "PC");
	if(nItem != -1)
		((CListCtrl*)GetDlgItem(IDC_LIST_PLATFORMS))->SetCheck(nItem, TRUE);

	m_ctrlProject.SetWindowText(m_sProjectFile);
	m_ctrlLog.SetWindowText(m_sLogFile);

	CButton* pButton;
	pButton = (CButton*)GetDlgItem(IDC_CHECK_FULL_REBUILD);
	pButton->SetCheck(m_bFullRebuild ? BST_CHECKED : BST_UNCHECKED);
	pButton = (CButton*)GetDlgItem(IDC_CHECK_SOURCE_CONTROL);
	pButton->SetCheck(m_bSourceControl ? BST_CHECKED : BST_UNCHECKED);
	pButton = (CButton*)GetDlgItem(IDC_CHECK_PAUSE_WHEN_DONE);
	pButton->SetCheck(m_bPauseWhenDone ? BST_CHECKED : BST_UNCHECKED);

	LoadSettings();

	GetDlgItem(IDOK)->EnableWindow(m_ctrlProject.GetCount() != 0);

	if(m_ctrlProject.GetCount())
		m_ctrlProject.SetCurSel(0);
	else
		m_ctrlProject.AddString("");

	if(!m_ctrlLog.GetCount())
		m_ctrlLog.AddString("");

	return TRUE;
}

void CAssetBuilderOptionsDlg::AddAssetTypes()
{
	for(uint32 nPacker = 0; nPacker < CAssetPackerList::GetNumPackers(); nPacker++)
	{
		IAssetPacker* pPacker = CAssetPackerList::GetPacker(nPacker);

		CString sName;
		sName.Format("%s (%s)", pPacker->GetName(), pPacker->GetExtensions());

		CListCtrl* pList = (CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES);
		int nItem = pList->InsertItem(0, sName);
		if(nItem != -1)
		{
			((CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES))->SetCheck(nItem, TRUE);
			((CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES))->SetItemData(nItem, (DWORD_PTR)pPacker);
		}
	}
}

CString CAssetBuilderOptionsDlg::GetCheckedExtensions()
{
	CString sExtensions;
	for(int nItem = 0; nItem < ((CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES))->GetItemCount(); nItem++)
	{
		if(((CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES))->GetCheck(nItem))
		{
			IAssetPacker* pPacker = (IAssetPacker*)((CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES))->GetItemData(nItem);
			if(pPacker && pPacker->IsAvailable())
			{
				const char* pszExtensions = pPacker->GetExtensions();
				if(!LTStrEmpty(pszExtensions))
				{
					if(!sExtensions.IsEmpty())
						sExtensions += ';';
					sExtensions += pszExtensions;
				}
			}
		}
	}
	return sExtensions;
}

CString CAssetBuilderOptionsDlg::GetCheckedPlatforms()
{
	CString sPlatforms;

	// (the authors count the items of the other list here)
	for(int nItem = 0; nItem < ((CListCtrl*)GetDlgItem(IDC_LIST_ASSET_TYPES))->GetItemCount(); nItem++)
	{
		if(((CListCtrl*)GetDlgItem(IDC_LIST_PLATFORMS))->GetCheck(nItem))
		{
			if(!sPlatforms.IsEmpty())
				sPlatforms += ';';
			sPlatforms += ((CListCtrl*)GetDlgItem(IDC_LIST_PLATFORMS))->GetItemText(nItem, 0);
		}
	}
	return sPlatforms;
}

BOOL CAssetBuilderOptionsDlg::PreTranslateMessage(MSG* pMsg)
{
	if(::IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMsg);
	return CDialog::PreTranslateMessage(pMsg);
}

void CAssetBuilderOptionsDlg::OnOK()
{
	m_ctrlProject.GetWindowText(m_sProjectFile);
	m_ctrlLog.GetWindowText(m_sLogFile);

	m_sExtensions = GetCheckedExtensions();
	m_sPlatforms = GetCheckedPlatforms();

	m_bFullRebuild = ((CButton*)GetDlgItem(IDC_CHECK_FULL_REBUILD))->GetCheck() == BST_CHECKED;
	m_bSourceControl = ((CButton*)GetDlgItem(IDC_CHECK_SOURCE_CONTROL))->GetCheck() == BST_CHECKED;
	m_bPauseWhenDone = ((CButton*)GetDlgItem(IDC_CHECK_PAUSE_WHEN_DONE))->GetCheck() == BST_CHECKED;

	CDialog::OnOK();
}

void CAssetBuilderOptionsDlg::OnCancel()
{
	CDialog::OnCancel();
}

void CAssetBuilderOptionsDlg::OnBrowseProject()
{
	CFileDialog Dlg(TRUE, "proj00", NULL, OFN_FILEMUSTEXIST, "Project Files (*.proj00)|*.proj00|All Files (*.*)|*.*||", this);
	if(Dlg.DoModal() == IDOK)
	{
		m_ctrlProject.SetWindowText(Dlg.GetPathName());
		GetDlgItem(IDOK)->EnableWindow(!Dlg.GetPathName().IsEmpty());
	}
}

void CAssetBuilderOptionsDlg::OnBrowseLog()
{
	CFileDialog Dlg(FALSE, "txt", NULL, OFN_OVERWRITEPROMPT, "Text Files (*.txt)|*.txt|All Files (*.*)|*.*||", this);
	if(Dlg.DoModal() == IDOK)
		m_ctrlLog.SetWindowText(Dlg.GetPathName());
}

void CAssetBuilderOptionsDlg::OnProjectChanged()
{
	CString sProject;
	m_ctrlProject.GetWindowText(sProject);
	GetDlgItem(IDOK)->EnableWindow(!sProject.IsEmpty());
}

void CAssetBuilderOptionsDlg::OnDestroy()
{
	SaveSettings();
	CDialog::OnDestroy();
}

void CAssetBuilderOptionsDlg::LoadSettings()
{
	int nItem;
	for(nItem = 0; nItem < m_ctrlAssetTypes.GetItemCount(); nItem++)
	{
		CString sName = m_ctrlAssetTypes.GetItemText(nItem, 0);
		m_ctrlAssetTypes.SetCheck(nItem, theApp.GetProfileInt(REG_ASSETTYPES, sName, 1) != 0);
	}

	for(nItem = 0; nItem < m_ctrlPlatforms.GetItemCount(); nItem++)
	{
		CString sName = m_ctrlPlatforms.GetItemText(nItem, 0);
		m_ctrlPlatforms.SetCheck(nItem, theApp.GetProfileInt(REG_PLATFORMS, sName, 1) != 0);
	}

	BOOL bFullRebuild = theApp.GetProfileInt(REG_OPTIONS, "FullRebuild", 0) != 0;
	m_ctrlFullRebuild.SetCheck(bFullRebuild ? BST_CHECKED : BST_UNCHECKED);
	BOOL bSourceControl = theApp.GetProfileInt(REG_OPTIONS, "SourceControl", 1) != 0;
	m_ctrlSourceControl.SetCheck(bSourceControl ? BST_CHECKED : BST_UNCHECKED);
	BOOL bPauseWhenDone = theApp.GetProfileInt(REG_OPTIONS, "PauseWhenDone", 1) != 0;
	m_ctrlPauseWhenDone.SetCheck(bPauseWhenDone ? BST_CHECKED : BST_UNCHECKED);

	CString sEntry;
	char szFile[512];

	CRegKey ProjectKey;
	if(ProjectKey.Open(HKEY_CURRENT_USER, REG_PROJECT_LIST) == ERROR_SUCCESS)
	{
		for(int nFile = 0; ; nFile++)
		{
			sEntry.Format("File%d", nFile);
			ULONG nLen = sizeof(szFile);
			if(ProjectKey.QueryStringValue(sEntry, szFile, &nLen) != ERROR_SUCCESS)
				break;
			szFile[min(nLen, sizeof(szFile) - 1)] = 0;
			m_ctrlProject.AddString(szFile);
		}
		ProjectKey.Close();
	}

	CRegKey LogKey;
	if(LogKey.Open(HKEY_CURRENT_USER, REG_LOG_LIST) == ERROR_SUCCESS)
	{
		for(int nFile = 0; ; nFile++)
		{
			sEntry.Format("File%d", nFile);
			ULONG nLen = sizeof(szFile);
			if(LogKey.QueryStringValue(sEntry, szFile, &nLen) != ERROR_SUCCESS)
				break;
			szFile[min(nLen, sizeof(szFile) - 1)] = 0;
			m_ctrlLog.AddString(szFile);
		}
		LogKey.Close();
	}
}

void CAssetBuilderOptionsDlg::SaveSettings()
{
	int nItem;
	for(nItem = 0; nItem < m_ctrlAssetTypes.GetItemCount(); nItem++)
	{
		CString sName = m_ctrlAssetTypes.GetItemText(nItem, 0);
		bool bCheck = m_ctrlAssetTypes.GetCheck(nItem) != 0;
		theApp.WriteProfileInt(REG_ASSETTYPES, sName, bCheck);
	}

	for(nItem = 0; nItem < m_ctrlPlatforms.GetItemCount(); nItem++)
	{
		CString sName = m_ctrlPlatforms.GetItemText(nItem, 0);
		bool bCheck = m_ctrlPlatforms.GetCheck(nItem) != 0;
		theApp.WriteProfileInt(REG_PLATFORMS, sName, bCheck);
	}

	bool bFullRebuild = m_ctrlFullRebuild.GetCheck() == BST_CHECKED;
	theApp.WriteProfileInt(REG_OPTIONS, "FullRebuild", bFullRebuild);
	bool bSourceControl = m_ctrlSourceControl.GetCheck() == BST_CHECKED;
	theApp.WriteProfileInt(REG_OPTIONS, "SourceControl", bSourceControl);
	bool bPauseWhenDone = m_ctrlPauseWhenDone.GetCheck() == BST_CHECKED;
	theApp.WriteProfileInt(REG_OPTIONS, "PauseWhenDone", bPauseWhenDone);

	CRegKey ProjectKey;
	if(ProjectKey.Create(HKEY_CURRENT_USER, REG_PROJECT_LIST) == ERROR_SUCCESS)
	{
		CString sProject;
		m_ctrlProject.GetWindowText(sProject);

		for(int nCurr = 0; nCurr < m_ctrlProject.GetCount(); nCurr++)
		{
			CString sText;
			m_ctrlProject.GetLBText(nCurr, sText);
			if(LTStrIEquals(sText, sProject))
			{
				m_ctrlProject.DeleteString(nCurr);
				break;
			}
		}
		m_ctrlProject.InsertString(0, sProject);

		CString sEntry;
		for(int nFile = 0; nFile < min(m_ctrlProject.GetCount(), MAX_RECENT_FILES); nFile++)
		{
			sEntry.Format("File%d", nFile);
			CString sText;
			m_ctrlProject.GetLBText(nFile, sText);
			if(!LTStrIEquals(sText, ""))
				ProjectKey.SetStringValue(sEntry, sText);
		}
		ProjectKey.Close();
	}

	CRegKey LogKey;
	if(LogKey.Create(HKEY_CURRENT_USER, REG_LOG_LIST) == ERROR_SUCCESS)
	{
		CString sLog;
		m_ctrlLog.GetWindowText(sLog);

		for(int nCurr = 0; nCurr < m_ctrlLog.GetCount(); nCurr++)
		{
			CString sText;
			m_ctrlLog.GetLBText(nCurr, sText);
			if(LTStrIEquals(sText, sLog))
			{
				m_ctrlLog.DeleteString(nCurr);
				break;
			}
		}
		m_ctrlLog.InsertString(0, sLog);

		CString sEntry;
		for(int nFile = 0; nFile < min(m_ctrlLog.GetCount(), MAX_RECENT_FILES); nFile++)
		{
			sEntry.Format("File%d", nFile);
			CString sText;
			m_ctrlLog.GetLBText(nFile, sText);
			if(!LTStrIEquals(sText, ""))
				LogKey.SetStringValue(sEntry, sText);
		}
		LogKey.Close();
	}
}
