// The toolbar with the lists of the brush contexts. (Class name reconstructed.)
#ifndef __BRUSHCONTEXTTOOLBAR_H__
#define __BRUSHCONTEXTTOOLBAR_H__

#include "dedittoolbar.h"

class CEditModeToolbar : public CDEditToolbar
{
	DECLARE_DYNAMIC(CEditModeToolbar)

public:
	CEditModeToolbar();
	virtual ~CEditModeToolbar();

	// Creates the lists in place of the buttons that hold their space
	bool	Init();

	// Take the items and the selection over from the lists of the filter dialog
	void	UpdateFilterList(CComboBox* pSource, bool bRefill);
	void	UpdateContextList(CComboBox* pSource, bool bRefill);

protected:
	bool	CreateList(CComboBox* pList, UINT nListID, UINT nSpaceID, UINT nAfterID, int nWidth);
	void	CopyList(CComboBox* pDest, CComboBox* pSource, bool bRefill);

	afx_msg void OnSelchangeFilter();
	afx_msg void OnSelchangeContext();
	DECLARE_MESSAGE_MAP()

	CComboBox	m_FilterList;
	CComboBox	m_ContextList;

	// Set while a list is filled, so that the change is not reported
	bool		m_bUpdatingFilter;
	bool		m_bUpdatingContext;
};

#endif // __BRUSHCONTEXTTOOLBAR_H__
