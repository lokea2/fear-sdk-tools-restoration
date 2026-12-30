#ifndef __CLEARBUTTON_H__
#define __CLEARBUTTON_H__

#include <afxwin.h>

// The class and member names are inferred from the resource editor usage.
#include "ChangeCallback.h"

class CClearButton : public CButton
{
public:
	CClearButton(CWnd* pBuddy, const char* pszText);
	virtual ~CClearButton();

protected:
	afx_msg void OnClicked();
	DECLARE_MESSAGE_MAP()

private:
	CWnd* m_pBuddy;
	CString m_sText;

public:
	SChangeCallback m_Callback;
};

#endif
