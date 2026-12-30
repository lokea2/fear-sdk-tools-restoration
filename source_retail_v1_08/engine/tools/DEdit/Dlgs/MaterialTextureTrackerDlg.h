#ifndef __MATERIALTEXTURETRACKERDLG_H__
#define __MATERIALTEXTURETRACKERDLG_H__

/////////////////////////////////////////////////////////////////////////////
// CMaterialTextureTrackerDlg dialog

class CMaterialTextureTrackerDlg : public CDialog
{
// Construction
public:
	CMaterialTextureTrackerDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CMaterialTextureTrackerDlg)

	//note that since the functionality is the same as the prefab tracker we can just use
	//its dialog
	enum { IDD = IDD_PREFAB_TRACKER };

	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMaterialTextureTrackerDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();
	//}}AFX_VIRTUAL

// Implementation
protected:

	struct	STextureInfo
	{
		CString		m_sFilename;
		bool		m_bValid;
		CMoArray<CString>	m_References;
	};

	CMoArray<STextureInfo>	m_Textures;

	//helper functions for the rich edit
	void		ClearText();
	void		AddString(const char* pszStr);
	void		FillEditText();


	CRichEditCtrl*	GetTextureEdit()	{ return (CRichEditCtrl*)GetDlgItem(IDC_RICHEDIT_PREFABTEXT); }
	bool			IsShowReferences()	{ return ((CButton*)GetDlgItem(IDC_CHECK_SHOWFILEREFERENCES))->GetCheck() > 0; }

	// Generated message map functions
	//{{AFX_MSG(CMaterialTextureTrackerDlg)
		afx_msg void OnButtonGenerate();
		afx_msg void OnButtonSave();
		afx_msg void OnCheckShowReferences();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

#endif
