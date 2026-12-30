#if !defined(AFX_REZBUTTON_H__234A03E4_7FBF_11D2_9B4A_0060971BDAD8__INCLUDED_)
#define AFX_REZBUTTON_H__234A03E4_7FBF_11D2_9B4A_0060971BDAD8__INCLUDED_

// RezButton.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CRezButton window

#include "ChangeCallback.h"

class CRezButton : public CButton
{
// Construction
public:
	CRezButton(const char* pszInitial, const char* pszExt);

	CString m_sRez;
	CString m_sExt;

	// Callback field names are inferred.
	SChangeCallback m_Callback;

// Attributes
public:

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CRezButton)
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CRezButton();

	// Generated message map functions
protected:
	//{{AFX_MSG(CRezButton)
	afx_msg void OnClicked();
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_REZBUTTON_H__234A03E4_7FBF_11D2_9B4A_0060971BDAD8__INCLUDED_)
