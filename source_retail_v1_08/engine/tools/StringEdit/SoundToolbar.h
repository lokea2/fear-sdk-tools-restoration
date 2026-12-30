#ifndef __SOUNDTOOLBAR_H__
#define __SOUNDTOOLBAR_H__

#include "ComboBoxToolbar.h"

class CStringEditDoc;

// Reconstructed member names. The class name is from the runtime class.
class CSoundToolbar : public CComboBoxToolbar
{
	DECLARE_DYNAMIC(CSoundToolbar)

public:
	CSoundToolbar();
	virtual ~CSoundToolbar();

	virtual bool CreateControls();
	virtual bool Update(CStringEditDoc* pDoc);

	virtual BOOL PreTranslateMessage(MSG* pMsg);

	void GetLanguage(CString& sLanguage) const	{ m_ComboBox.GetWindowText(sLanguage); }

protected:
	CComboBox		m_ComboBox;
	CToolTipCtrl	m_ToolTip;

	DECLARE_MESSAGE_MAP()
};

#endif
