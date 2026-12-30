#ifndef __MATERIALTRACKERDLG_H__
#define __MATERIALTRACKERDLG_H__

/////////////////////////////////////////////////////////////////////////////
// CMaterialTrackerDlg dialog

class CMaterialTrackerDlg : public CDialog
{
// Construction
public:
	CMaterialTrackerDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CMaterialTrackerDlg)

	//note that since the functionality is the same as the prefab tracker we can just use
	//its dialog
	enum { IDD = IDD_PREFAB_TRACKER };

	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMaterialTrackerDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();
	//}}AFX_VIRTUAL

// Implementation
protected:

	struct	SMaterialInfo
	{
		CString		m_sFilename;
		bool		m_bValid;
		uint32		m_nTotalRefCount;

		struct SMaterialRef
		{
			CString	m_sFile;
			uint32	m_nRefCount;
		};

		CMoArray<SMaterialRef>	m_References;
	};

	CMoArray<SMaterialInfo>	m_Materials;

	//helper functions for the rich edit
	void		ClearText();
	void		AddString(const char* pszStr);
	void		FillEditText();


	CRichEditCtrl*	GetMaterialEdit()	{ return (CRichEditCtrl*)GetDlgItem(IDC_RICHEDIT_PREFABTEXT); }
	bool			IsShowReferences()	{ return ((CButton*)GetDlgItem(IDC_CHECK_SHOWFILEREFERENCES))->GetCheck() > 0; }

	// Generated message map functions
	//{{AFX_MSG(CMaterialTrackerDlg)
		afx_msg void OnButtonGenerate();
		afx_msg void OnButtonSave();
		afx_msg void OnCheckShowReferences();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

#endif
