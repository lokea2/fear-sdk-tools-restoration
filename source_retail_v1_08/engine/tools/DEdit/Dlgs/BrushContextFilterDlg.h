#ifndef __BRUSHCONTEXTFILTERDLG_H__
#define __BRUSHCONTEXTFILTERDLG_H__

//selects the brush contexts that are active, that is which of the brushes are displayed
class CBrushContextFilterDlg : public CDialog
{
public:

	CBrushContextFilterDlg();
	~CBrushContextFilterDlg();

	BOOL OnInitDialog();

	void OnOK();
	void OnCancel();

	//removes all the contexts from the list (nothing calls it; the name is ours)
	bool			ClearContextListing();

	//updates the list of the contexts
	bool			UpdateContextListing();

	//selects the preset with the given name, returns false if there is no such preset
	bool			SelectPreset(const char* pszName);

	afx_msg void	OnClear();
	afx_msg void	OnReset();
	afx_msg void	OnInvert();
	afx_msg void	OnAddPreset();
	afx_msg void	OnRemovePreset();
	afx_msg void	OnPresetChanged();
	afx_msg void	OnItemStateChanged(NMHDR * pNotifyStruct, LRESULT * pResult);

private:

	//activates the contexts that are checked in the list
	void		UpdateContexts();

	//copies the presets into the toolbar
	void		UpdateToolbar(bool bRefill);

	bool		FillPresetList();

	bool		InsertContext(const char* pszName, bool bActive, uint32& nMaxExtent);

	CListCtrl*	GetContextList()		{ return (CListCtrl*)GetDlgItem(IDC_LIST_CLASSES); }
	CButton*	GetRemovePresetButton()	{ return (CButton*)GetDlgItem(IDC_BUTTON_REMOVEPRESET); }
	CComboBox*	GetPresetCombo()		{ return (CComboBox*)GetDlgItem(IDC_COMBO_PRESETS); }

	//safeguard to prevent infinite recursion on checkboxes, avoids processing them
	bool		m_bIgnoreCheckChanges;

	//windows message map
	DECLARE_MESSAGE_MAP()
};

#endif
