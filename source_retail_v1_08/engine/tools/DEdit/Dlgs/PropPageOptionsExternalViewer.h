//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
#if !defined(AFX_PROPPAGEOPTIONSEXTERNALVIEWER_H__INCLUDED_)
#define AFX_PROPPAGEOPTIONSEXTERNALVIEWER_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// PropPageOptionsExternalViewer.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CPropPageOptionsExternalViewer dialog

class CPropPageOptionsExternalViewer : public CPropertyPage
{
	DECLARE_DYNCREATE(CPropPageOptionsExternalViewer)

// Construction
public:
	CPropPageOptionsExternalViewer();
	~CPropPageOptionsExternalViewer();

// Dialog Data
	//{{AFX_DATA(CPropPageOptionsExternalViewer)
	enum { IDD = IDD_PROPPAGE_EXTERNALVIEWER };
	CString	m_sProgramArguments;
	BOOL	m_bMinimizeOnLaunch;
	//}}AFX_DATA

	// Saves/Loads the options
	BOOL		m_bLoaded;
	void		LoadOptions();
	void		SaveOptions();

// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CPropPageOptionsExternalViewer)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CPropPageOptionsExternalViewer)
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PROPPAGEOPTIONSEXTERNALVIEWER_H__INCLUDED_)
