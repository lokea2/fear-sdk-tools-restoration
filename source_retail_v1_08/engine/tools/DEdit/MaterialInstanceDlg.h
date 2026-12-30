// The tab with the materials of the project.
#ifndef __MATERIALINSTANCEDLG_H__
#define __MATERIALINSTANCEDLG_H__

#include "baseimgdlg.h"
#include "alltexturedlg.h"

class CMaterialInstanceDlg : public CBaseImgDlg
{
public:
	CMaterialInstanceDlg();
	virtual ~CMaterialInstanceDlg();

	virtual void	PopulateList();

	enum { IDD = IDD_MATERIAL_TABDLG };

	CAllTextureDlg		m_AllTextureDlg;
	CTreeCtrl			m_MaterialTree;
	CListCtrl			m_MaterialList;
	CPreviewCtrl	m_MaterialPreview;

	// Finds a material and selects it. Returns false if it can not be found
	bool	SelectMaterial(const char* pszMaterial);

	// The commands of the menu of the list
	void	OnNewMaterialInstance();
	void	OnCreateMaterialCopy();
	void	OnMakeMaterialsWritable();
	void	OnEditSelectedMaterials();
	void	OnAddMaterialToPalette();
	void	OnRenameMaterial();
	void	OnFindMaterialInWorld();

	void	RepositionControls();

	//updates everything that shows a material after the materials changed
	void	RefreshMaterials();

	//renders the icon of the appropriate list item
	virtual bool	RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem);

	virtual void	SaveLayout();
	virtual void	LoadLayout();

	//shows the texture of the selected material
	virtual void	UpdatePreview();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	BOOL OnInitDialogBar();

	bool	GetNewMaterialName(CString& sFullName, CString& sName);
	bool	RecursivelySelectMaterialDir(HTREEITEM hParent, const char* pszNextDir);
	bool	SelectMaterialInList(const char* pszName);

	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnDestroy();
	afx_msg void OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkMaterialList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	DECLARE_MESSAGE_MAP()
};

#endif // __MATERIALINSTANCEDLG_H__
