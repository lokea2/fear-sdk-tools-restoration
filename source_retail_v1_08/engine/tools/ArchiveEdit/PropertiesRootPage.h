// CPropertiesRootPage: the general page of the whole archive, with the flags of the archive
#ifndef __PROPERTIESROOTPAGE_H__
#define __PROPERTIESROOTPAGE_H__

#include "PropertiesGeneralPage.h"

class CPropertiesRootPage : public CPropertiesGeneralPage
{
	DECLARE_DYNAMIC(CPropertiesRootPage)

public:
	CPropertiesRootPage(CArchiveEditDoc* pDoc, const std::vector<CString>* pFiles, LPCTSTR pszDirectory, int nFolders);
	virtual ~CPropertiesRootPage();

	enum { IDD = IDD_PROPERTIES_ROOT };

	virtual BOOL	OnApply();

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnFlag(UINT nID);
	DECLARE_MESSAGE_MAP()

	CButton			m_RetailCheck;
	CButton			m_DownloadCheck;
	CButton			m_CRCCheck;
};

#endif
