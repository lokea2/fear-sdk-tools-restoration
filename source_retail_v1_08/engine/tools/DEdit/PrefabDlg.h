#ifndef __PREFABDLG_H__
#define __PREFABDLG_H__

#include "resourcemgr.h"
#include "baseimgdlg.h"
#include "oldtypes.h"

/////////////////////////////////////////////////////////////////////////////
// CPrefabDlg dialog

class CEditRegion;
class CWorldNode;

class CPrefabDlg : public CBasePreviewDlg
{
// Construction
public:
	CPrefabDlg();   // standard constructor
	virtual ~CPrefabDlg();

	virtual void	PopulateList();

// Dialog Data
	//{{AFX_DATA(CPrefabDlg)
	enum { IDD = IDD_PREFAB_TABDLG };
	CTreeCtrl	m_PrefabTree;
	CListCtrl	m_PrefabList;
	CPreviewCtrl m_PrefabPreview;
	CEdit		m_PrefabDescription;
	//}}AFX_DATA

	// Overrides
	//{{AFX_VIRTUAL(CPrefabDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	BOOL OnInitDialogBar();

	//{{AFX_MSG(CPrefabDlg)
	afx_msg void OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkPrefabList(NMHDR* pNMHDR, LRESULT* pResult);	
	afx_msg void OnListSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);	
	afx_msg void OnSelectPrefabInstances();
	afx_msg void OnUpdateSelectPrefabInstances(CCmdUI* pCmdUI);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

	//gets the full filename and the name of an item, or of the selected one
	bool			GetPrefabFileNames(int nItem, CString& sFullName, CString& sPrefabName);
	bool			GetSelectedPrefabNames(CString& sFullName, CString& sPrefabName);

	void			SelectPrefabInstances(CWorldNode* pNode, CEditRegion* pRegion, const char* pszPrefab);

	void			UpdateDescription();

public:
	// The commands of the menu of the list
	afx_msg void	OnPrefabOpen();
	afx_msg void	OnReplaceSelectedPrefabs();
	afx_msg void	OnRenamePrefab();
	afx_msg void	OnReloadPrefab();
	afx_msg void	OnEditPrefabDescription();

	void			RepositionControls();

	bool			SelectPrefab(const char* pszPrefabName);
	bool			RecursivelySelectPrefabDir(HTREEITEM hParent, const char* pszNextDir);

	//this must be overridden by a derived class to render the icon for the appropriate
	//list item
	virtual bool	RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem); 

	virtual void	SaveLayout();
	virtual void	LoadLayout();
	virtual void	GetSourceControlFiles(const char* pszFile, CSourceControlMgr::TFileList& Files);

	//shows the picture of the selected prefab
	virtual void	UpdatePreview();
};


//{{AFX_INSERT_LOCATION}}

#endif
