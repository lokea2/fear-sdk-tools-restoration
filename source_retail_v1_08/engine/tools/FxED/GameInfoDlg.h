#if !defined(AFX_GAMEINFODLG_H__BF17E2A4_4919_11D3_9B55_0060971BDAD8__INCLUDED_)
#define AFX_GAMEINFODLG_H__BF17E2A4_4919_11D3_9B55_0060971BDAD8__INCLUDED_

#include "resource.h"
// GameInfoDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CGameInfoDlg dialog

class CGameInfoDlg : public CDialog
{
// Construction
public:
	CGameInfoDlg(const CString& sCmdLine, CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CGameInfoDlg)
	enum { IDD = IDC_GAMEINFO };
	CString	m_sCmdLine;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CGameInfoDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CGameInfoDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_GAMEINFODLG_H__BF17E2A4_4919_11D3_9B55_0060971BDAD8__INCLUDED_)
