#ifndef __FILTERTOOLBAR_H__
#define __FILTERTOOLBAR_H__

#include "ComboBoxToolbar.h"

class CStringEditDoc;

// Reconstructed member names. The class name is from the runtime class.
class CFilterToolbar : public CComboBoxToolbar
{
	DECLARE_DYNAMIC(CFilterToolbar)

public:
	CFilterToolbar();
	virtual ~CFilterToolbar();

	virtual bool CreateControls();
	virtual bool Update(CStringEditDoc* pDoc);

	virtual BOOL PreTranslateMessage(MSG* pMsg);

protected:
	CStringEditDoc*	m_pDoc;
	CComboBox		m_ComboBox;
	CToolTipCtrl	m_ToolTip;

	afx_msg void OnSelChange();
	DECLARE_MESSAGE_MAP()
};

#endif
