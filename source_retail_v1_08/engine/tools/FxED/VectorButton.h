#if !defined(AFX_VECTORBUTTON_H__7DE1CCE2_D56C_11D2_9B4F_0060971BDAD8__INCLUDED_)
#define AFX_VECTORBUTTON_H__7DE1CCE2_D56C_11D2_9B4F_0060971BDAD8__INCLUDED_

// VectorButton.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CVectorButton window

class CVectorButton : public CButton
{
// Construction
public:
	CVectorButton(CEdit* pEditX, CEdit* pEditY, CEdit* pEditZ);

// Attributes
public:

	// Member names are inferred from the three axis edit controls.
	CEdit* m_pEditX;
	CEdit* m_pEditY;
	CEdit* m_pEditZ;

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CVectorButton)
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CVectorButton();

	// Generated message map functions
protected:
	//{{AFX_MSG(CVectorButton)
	afx_msg void OnClicked();
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_VECTORBUTTON_H__7DE1CCE2_D56C_11D2_9B4F_0060971BDAD8__INCLUDED_)
