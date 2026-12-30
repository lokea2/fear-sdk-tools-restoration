#include "stdafx.h"
#include "DatabaseSettingsVoice.h"
#include "StringEditDoc.h"
#include "sys/win/mpstrconv.h"

IMPLEMENT_DYNAMIC(CDatabaseSettingsVoice, CPropertyPage)

CDatabaseSettingsVoice::CDatabaseSettingsVoice(CStringEditDoc* pDoc)
	: CPropertyPage(CDatabaseSettingsVoice::IDD)
	, m_pDoc(pDoc)
{
}

CDatabaseSettingsVoice::~CDatabaseSettingsVoice()
{
	for(uint32 nPath = 0; nPath < m_VoicePaths.size(); nPath++)
		delete m_VoicePaths[nPath];

	m_VoicePaths.clear();
}

void CDatabaseSettingsVoice::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	DDX_Control(pDX, 1013, m_LanguageCombo);
	DDX_Control(pDX, 1014, m_PathEdit);
	DDX_Control(pDX, 1015, m_BrowseButton);
}

BEGIN_MESSAGE_MAP(CDatabaseSettingsVoice, CPropertyPage)
	ON_BN_CLICKED(1015, OnBrowse)
	ON_CBN_SELCHANGE(1013, OnSelChange)
END_MESSAGE_MAP()

BOOL CDatabaseSettingsVoice::OnInitDialog()
{
	CPropertyPage::OnInitDialog();

	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_BrowseButton, L"Browse");

	m_BrowseButton.SendMessage(WM_SETFONT, (WPARAM)GetStockObject(SYSTEM_FONT), TRUE);

	if(m_pDoc)
	{
		for(uint32 nLanguage = 0; nLanguage < m_pDoc->m_Languages.size(); nLanguage++)
		{
			int nIndex = m_LanguageCombo.AddString(m_pDoc->m_Languages[nLanguage].m_sName.c_str());

			std::wstring sPath;
			m_pDoc->m_Settings.ReadString(L"Game Path", m_pDoc->m_Languages[nLanguage].m_sName.c_str(), sPath);

			SVoicePath* pPath = new SVoicePath(m_pDoc->m_Languages[nLanguage].m_sName.c_str(), MPW2CT(sPath.c_str()));
			m_VoicePaths.push_back(pPath);
			m_LanguageCombo.SetItemDataPtr(nIndex, pPath);
		}

		int nIndex = m_LanguageCombo.InsertString(0, L"(Global)");
		SVoicePath* pPath = new SVoicePath(L"(Global)", m_pDoc->GetBasePathWithSlash());
		m_VoicePaths.push_back(pPath);
		m_LanguageCombo.SetItemDataPtr(nIndex, pPath);
		m_LanguageCombo.SetCurSel(0);

		SVoicePath* pCurrent = (SVoicePath*)m_LanguageCombo.GetItemDataPtr(0);
		const wchar_t* wszPath = pCurrent->m_sPath;
		m_PathEdit.SetWindowText(wszPath);
	}

	return TRUE;
}

BOOL CDatabaseSettingsVoice::OnApply()
{
	if(m_pDoc)
	{
		for(uint32 nPath = 0; nPath < m_VoicePaths.size(); nPath++)
		{
			SVoicePath* pPath = m_VoicePaths[nPath];
			if(pPath)
			{
				const wchar_t* wszPath = pPath->m_sPath;
				m_pDoc->m_Settings.WriteString(L"Game Path", pPath->m_sLanguage, wszPath);
			}
		}
	}

	return CPropertyPage::OnApply();
}

BOOL CDatabaseSettingsVoice::PreTranslateMessage(MSG* pMsg)
{
	if(IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMsg);

	return CPropertyPage::PreTranslateMessage(pMsg);
}

void CDatabaseSettingsVoice::OnBrowse()
{
	SVoicePath* pPath = (SVoicePath*)m_LanguageCombo.GetItemDataPtr(m_LanguageCombo.GetCurSel());

	CFileDialog FileDialog(TRUE, L"dep", NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_HIDEREADONLY, L"WorldEdit Project Files (*.dep)|*.dep|", this);
	if(FileDialog.DoModal() == IDOK)
	{
		std::wstring sPath = (const wchar_t*)FileDialog.GetPathName();

		std::wstring::size_type nSlash = sPath.find_last_of(L'\\');
		if(nSlash == std::wstring::npos)
			nSlash = sPath.find_last_of(L'/');
		if(nSlash != std::wstring::npos)
			sPath.erase(nSlash + 1);

		m_PathEdit.SetWindowText(sPath.c_str());
		pPath->m_sPath = sPath.c_str();
		SetModified(TRUE);
	}
}

void CDatabaseSettingsVoice::OnSelChange()
{
	SVoicePath* pPath = (SVoicePath*)m_LanguageCombo.GetItemDataPtr(m_LanguageCombo.GetCurSel());
	m_PathEdit.SetWindowText(pPath->m_sPath);
}
