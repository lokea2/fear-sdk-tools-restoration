#ifndef __SHADERTRACKERDLG_H__
#define __SHADERTRACKERDLG_H__

/////////////////////////////////////////////////////////////////////////////
// CShaderTrackerDlg dialog

class CShaderTrackerDlg : public CDialog
{
// Construction
public:
	CShaderTrackerDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CShaderTrackerDlg)

	//note that since the functionality is the same as the prefab tracker we can just use
	//its dialog
	enum { IDD = IDD_PREFAB_TRACKER };

	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CShaderTrackerDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();
	//}}AFX_VIRTUAL

// Implementation
protected:

	struct	SShaderInfo
	{
		CString		m_sFilename;
		bool		m_bValid;
		CMoArray<CString>	m_References;
	};

	CMoArray<SShaderInfo>	m_Shaders;

	//helper functions for the rich edit
	void		ClearText();
	void		AddString(const char* pszStr);
	void		FillEditText();


	CRichEditCtrl*	GetShaderEdit()	{ return (CRichEditCtrl*)GetDlgItem(IDC_RICHEDIT_PREFABTEXT); }
	bool			IsShowReferences()	{ return ((CButton*)GetDlgItem(IDC_CHECK_SHOWFILEREFERENCES))->GetCheck() > 0; }

	// Generated message map functions
	//{{AFX_MSG(CShaderTrackerDlg)
		afx_msg void OnButtonGenerate();
		afx_msg void OnButtonSave();
		afx_msg void OnCheckShowReferences();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

#endif
