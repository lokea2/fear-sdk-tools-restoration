// MainToolbar.h : interface of the CMainToolbar class
// The toolbar of the main window with the combo box for the platform.
// (the name is in the runtime class)

#ifndef __MAINTOOLBAR_H__
#define __MAINTOOLBAR_H__

#include "ComboBoxToolbar.h"

class CMainToolbar : public CComboBoxToolbar
{
	DECLARE_DYNAMIC(CMainToolbar)

public:

	CMainToolbar();
	virtual ~CMainToolbar();

	virtual BOOL	PreTranslateMessage(MSG* pMsg);

	virtual bool	CreateControls();

protected:

	afx_msg void	OnSelChange();

	DECLARE_MESSAGE_MAP()

	CComboBox		m_ComboBox;
	CToolTipCtrl	m_ToolTip;
};

#endif  // __MAINTOOLBAR_H__
