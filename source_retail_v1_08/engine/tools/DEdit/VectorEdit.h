//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
#if !defined(AFX_VECTOREDIT_H__BA288E82_0342_11D1_99E3_0060970987C3__INCLUDED_)
#define AFX_VECTOREDIT_H__BA288E82_0342_11D1_99E3_0060970987C3__INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000
// VectorEdit.h : header file
//

typedef void (*TVectorEditUpdateCallback)(const LTVector4& vVec, void* pUserData);

/////////////////////////////////////////////////////////////////////////////
// CVectorEdit dialog

class CVectorEdit : public CDialog
{
// Construction
public:
	CVectorEdit(CWnd* pParent = NULL);   // standard constructor

	void SetCallback(TVectorEditUpdateCallback pCallback, void* pUserData);

// Dialog Data
	//{{AFX_DATA(CVectorEdit)
	enum { IDD = IDD_VECTOR_EDIT };
	CString	m_sVecX;
	CString	m_sVecY;
	CString	m_sVecZ;
	CString	m_sVecW;
	CString m_sIncrement;
	BOOL	m_bAutoApply;
	//}}AFX_DATA

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CVectorEdit)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CVectorEdit)
	afx_msg void OnChangeVectorEdit();
	afx_msg void OnChangeIncrement();
	afx_msg void OnCopy();
	afx_msg void OnPaste();
	afx_msg void OnAutoApply();
	virtual BOOL OnInitDialog();
	afx_msg void OnSpinX(NMHDR * pNotifyStruct, LRESULT * result);
	afx_msg void OnSpinY(NMHDR * pNotifyStruct, LRESULT * result);
	afx_msg void OnSpinZ(NMHDR * pNotifyStruct, LRESULT * result);
	afx_msg void OnSpinW(NMHDR * pNotifyStruct, LRESULT * result);
	afx_msg void OnNormalize();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

public:
	// Call this before DoModal is called
	void	SetVector(const LTVector& v)	{ m_vVector.Init(v.x, v.y, v.z, 0.0f); }
	void	SetVector4(const LTVector4& v)	{ m_vVector=v; }
	void	EnableVector4(bool bEnable)		{ m_bVector4=bEnable; }

	// Call this after DoModal
	LTVector	GetVector()			{ return LTVector(m_vVector.x, m_vVector.y, m_vVector.z); }
	LTVector4	GetVector4()		{ return m_vVector; }

protected:

	// This is called to trim the trailing zeros from a floating point number
	void	TrimZeros(CString &sNumber);

	// Updates the strings of the edit controls from the vector
	void	UpdateVectorStrings();

	//handles the spin controls
	void	HandleSpin(DWORD nField, NMHDR * pNotifyStruct);

protected:

	// True if the vector has four components
	bool		m_bVector4;

	//user callback data
	TVectorEditUpdateCallback	m_UserCallback;
	void*						m_pUserCallbackData;

	float		m_fIncrement;

	//icons for the buttons
	HICON		m_hCopyIcon;
	HICON		m_hPasteIcon;

	// The current vector
	LTVector4	m_vVector;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_VECTOREDIT_H__BA288E82_0342_11D1_99E3_0060970987C3__INCLUDED_)
