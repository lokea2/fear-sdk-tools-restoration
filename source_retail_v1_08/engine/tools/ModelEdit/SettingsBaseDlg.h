// SettingsBaseDlg.h: the sheet with the settings of ModelEdit
//
//////////////////////////////////////////////////////////////////////

#ifndef __SETTINGSBASEDLG_H__
#define __SETTINGSBASEDLG_H__

class CSettingsBaseDlg : public CPropertySheet
{
	DECLARE_DYNAMIC(CSettingsBaseDlg)

public:
	CSettingsBaseDlg(UINT nIDCaption, CWnd* pParentWnd = NULL, UINT iSelectPage = 0);
	CSettingsBaseDlg(LPCTSTR pszCaption, CWnd* pParentWnd = NULL, UINT iSelectPage = 0);
	virtual ~CSettingsBaseDlg();

	virtual INT_PTR DoModal();

protected:
	DECLARE_MESSAGE_MAP()
};

#endif  // __SETTINGSBASEDLG_H__
