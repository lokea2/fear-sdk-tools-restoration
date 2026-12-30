// DialogStatusBar.h: a status bar for a dialog, after the DLGCBR32 sample of MFC
//
//////////////////////////////////////////////////////////////////////

#ifndef __DIALOGSTATUSBAR_H__
#define __DIALOGSTATUSBAR_H__

class CDialogStatusBar : public CStatusBar
{
	DECLARE_DYNAMIC(CDialogStatusBar)

// Construction
public:
	CDialogStatusBar();

// Implementation
public:
	virtual ~CDialogStatusBar();

protected:
	// Generated message map functions
	//{{AFX_MSG(CDialogStatusBar)
	//}}AFX_MSG
	afx_msg LRESULT OnIdleUpdateCmdUI(WPARAM wParam, LPARAM lParam);

	DECLARE_MESSAGE_MAP()
};

#endif  // __DIALOGSTATUSBAR_H__
