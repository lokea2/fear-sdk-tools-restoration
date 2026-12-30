//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
#if !defined(AFX_WORLDSDLG_H__D7EBDD92_4653_11D1_A408_006097098780__INCLUDED_)
#define AFX_WORLDSDLG_H__D7EBDD92_4653_11D1_A408_006097098780__INCLUDED_

// WorldsDlg.h : header file
//

#include "resourcemgr.h"
#include "baseimgdlg.h"

/////////////////////////////////////////////////////////////////////////////
// CWorldsDlg dialog

class CWorldsDlg : public CBasePreviewDlg
{
// Construction
public:
	CWorldsDlg();   // standard constructor
	virtual ~CWorldsDlg();	// destructor

	virtual void	PopulateList();

// Dialog Data
	//{{AFX_DATA(CWorldsDlg)
	enum { IDD = IDD_WORLDS_TABDLG };
	CTreeCtrl	m_WorldTree;
	CListCtrl	m_WorldList;
	CPreviewCtrl m_WorldPreview;
	CEdit m_WorldDescription;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CWorldsDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual void GetSourceControlFiles(const char* pszFile, CSourceControlMgr::TFileList& Files);
	//}}AFX_VIRTUAL

// Implementation
protected:

	//gets the filename of the currently selected list item
	CString GetSelectedItemFileName();
	bool GetWorldFileNames(int nItem, CString& sFullName, CString& sWorldName);
	bool GetSelectedWorldNames(CString& sFullName, CString& sWorldName);


	BOOL OnInitDialogBar();
	virtual void RepositionControls();
	virtual bool RenderIcon(HDC hDC, uint32 nXOff, uint32 nSize, uint32 nItem);
	virtual void SaveLayout();
	virtual void LoadLayout();
	virtual void UpdatePreview();
	void UpdateDescription();

	// Generated message map functions
	//{{AFX_MSG(CWorldsDlg)
	afx_msg void OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkWorldsList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnWorldSelectionChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnFileNewWorld();
	afx_msg void OnWorldListOpen();
	afx_msg void OnWorldDelete();
	afx_msg void OnWorldCompress();
	afx_msg void OnWorldDecompress();
	afx_msg void OnWorldRun();
	afx_msg void OnEditWorldDescription();
	afx_msg void OnWorldView();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

public:
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_WORLDSDLG_H__D7EBDD92_4653_11D1_A408_006097098780__INCLUDED_)
