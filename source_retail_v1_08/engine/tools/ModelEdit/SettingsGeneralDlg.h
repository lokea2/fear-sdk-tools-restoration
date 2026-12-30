// SettingsGeneralDlg.h: the page with the general settings
//
//////////////////////////////////////////////////////////////////////

#ifndef __SETTINGSGENERALDLG_H__
#define __SETTINGSGENERALDLG_H__

class CSettingsGeneralDlg : public CPropertyPage
{
	DECLARE_DYNAMIC(CSettingsGeneralDlg)

public:
	CSettingsGeneralDlg();
	virtual ~CSettingsGeneralDlg();

	enum { IDD = IDD_SETTINGS_GENERAL };

	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual BOOL OnInitDialog();
	virtual BOOL OnApply();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	// The settings from and to the registry
	void LoadSettings();
	void SaveSettings();

	// The Unicode text of a rich edit control
	bool GetRichEditText(CWnd& Wnd, std::wstring& sText);

	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	afx_msg void OnToolTipShow(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnStnClickedBackgroundColor();
	afx_msg void OnBnClicked(UINT nID);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	DECLARE_MESSAGE_MAP()

	CBrush			m_BackgroundBrush;
	COLORREF		m_BackgroundColor;

	CSliderCtrl		m_FOVSlider;
	CStatic			m_BackgroundText;
	CButton			m_ConfirmLoad;
	CButton			m_LoadLastModel;
	CStatic			m_BackgroundWnd;
	CToolTipCtrl	m_ToolTip;
};

#endif  // __SETTINGSGENERALDLG_H__
