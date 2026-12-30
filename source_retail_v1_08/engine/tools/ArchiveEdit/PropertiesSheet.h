// CPropertiesSheet: the properties window
#ifndef __PROPERTIESSHEET_H__
#define __PROPERTIESSHEET_H__

class CPropertiesSheet : public CPropertySheet
{
	DECLARE_DYNAMIC(CPropertiesSheet)

public:
	CPropertiesSheet(LPCTSTR pszCaption, CWnd* pParentWnd = NULL, UINT iSelectPage = 0);
	virtual ~CPropertiesSheet();

protected:
	DECLARE_MESSAGE_MAP()
};

#endif
