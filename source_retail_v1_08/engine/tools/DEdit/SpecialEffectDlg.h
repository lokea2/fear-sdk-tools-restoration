// The tab with the special effects of the project.
#ifndef __SPECIALEFFECTDLG_H__
#define __SPECIALEFFECTDLG_H__

#include "baseimgdlg.h"

class CSpecialEffectDlg : public CBasePreviewDlg
{
public:
	CSpecialEffectDlg();
	virtual ~CSpecialEffectDlg();

	virtual void	PopulateList();

	enum { IDD = IDD_FX_TABDLG };
	CTreeCtrl			m_EffectTree;
	CListCtrl			m_EffectList;
	CEdit				m_EffectDescription;
	CPreviewCtrl	m_EffectPreview;

	// The commands of the menu of the list
	void	OnCreateNewEffect();
	void	OnAddEffectAtMarker();
	void	OnEditEffect();

	void	RepositionControls();

	//renders the icon of the appropriate list item
	virtual bool	RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem);

	virtual void	SaveLayout();
	virtual void	LoadLayout();

	//shows the picture of the selected effect
	virtual void	UpdatePreview();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	BOOL OnInitDialogBar();

	//gets the full filename and the name of an item, or of the selected one
	bool	GetEffectFileNames(int nItem, CString& sFullName, CString& sEffectName);
	bool	GetSelectedEffectNames(CString& sFullName, CString& sEffectName);

	void	UpdateDescription();

	afx_msg void OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkEffectList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	DECLARE_MESSAGE_MAP()
};

#endif // __SPECIALEFFECTDLG_H__
