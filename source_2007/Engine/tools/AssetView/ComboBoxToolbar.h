// ComboBoxToolbar.h : interface of the CComboBoxToolbar class
// A toolbar that can have combo boxes between its buttons.
// (the name is in the runtime class, the names of the methods are ours)

#ifndef __COMBOBOXTOOLBAR_H__
#define __COMBOBOXTOOLBAR_H__

#include "MPToolbar.h"

class CComboBoxToolbar : public CMPToolbar
{
	DECLARE_DYNAMIC(CComboBoxToolbar)

public:

	CComboBoxToolbar();
	virtual ~CComboBoxToolbar();

	// Creates a combo box after the button nInsertAfterID. nSeparatorID is the command of the
	// separator that holds the place for it
	virtual bool	CreateComboBox(CComboBox* pComboBox, UINT nComboID, UINT nSeparatorID, UINT nInsertAfterID, int nWidth);

	virtual bool	CreateControls() = 0;

protected:

	DECLARE_MESSAGE_MAP()
};

#endif  // __COMBOBOXTOOLBAR_H__
