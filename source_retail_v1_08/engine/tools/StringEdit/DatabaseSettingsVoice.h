#ifndef __DATABASESETTINGSVOICE_H__
#define __DATABASESETTINGSVOICE_H__

#include <vector>
#include "resource.h"

class CStringEditDoc;

// Reconstructed member names. The class name is from the runtime class.
class CDatabaseSettingsVoice : public CPropertyPage
{
	DECLARE_DYNAMIC(CDatabaseSettingsVoice)

public:
	CDatabaseSettingsVoice(CStringEditDoc* pDoc);
	virtual ~CDatabaseSettingsVoice();

	enum { IDD = 153 };

	virtual BOOL OnInitDialog();
	virtual BOOL OnApply();
	virtual BOOL PreTranslateMessage(MSG* pMsg);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	afx_msg void OnBrowse();
	afx_msg void OnSelChange();

	struct SVoicePath
	{
		SVoicePath(const wchar_t* wszLanguage, const wchar_t* wszPath)
			: m_sLanguage(wszLanguage), m_sPath(wszPath) {}

		CString		m_sLanguage;
		CString		m_sPath;
	};

	CStringEditDoc*				m_pDoc;
	CToolTipCtrl				m_ToolTip;
	CComboBox					m_LanguageCombo;
	CEdit						m_PathEdit;
	CButton						m_BrowseButton;
	std::vector<SVoicePath*>	m_VoicePaths;

	DECLARE_MESSAGE_MAP()
};

#endif
