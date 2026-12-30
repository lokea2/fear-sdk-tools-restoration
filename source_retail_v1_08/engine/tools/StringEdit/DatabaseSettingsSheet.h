#ifndef __DATABASESETTINGSSHEET_H__
#define __DATABASESETTINGSSHEET_H__

// Reconstructed file. The class name is from the runtime class.
class CDatabaseSettingsSheet : public CPropertySheet
{
	DECLARE_DYNAMIC(CDatabaseSettingsSheet)

public:
	CDatabaseSettingsSheet(LPCTSTR pszCaption, CWnd* pParentWnd = NULL, UINT iSelectPage = 0);
	virtual ~CDatabaseSettingsSheet();

	virtual BOOL OnInitDialog();

protected:
	DECLARE_MESSAGE_MAP()
};

#endif
