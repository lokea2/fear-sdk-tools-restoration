// Lists the occlusion records of the game. (Class name reconstructed.)
#ifndef __OCCLUSIONDLG_H__
#define __OCCLUSIONDLG_H__

#include "baserezdlg.h"

class CSimpleSplitter;

class COcclusionDlg : public CBaseRezDlg
{
public:
	COcclusionDlg();
	virtual ~COcclusionDlg();

	enum { IDD = IDD_OCCLUSION_TABDLG };
	CTreeCtrl	m_OcclusionTree;
	CListCtrl	m_OcclusionList;

	CImageList	*m_pIconList;
	CImageList	*m_pIconList2;

	// Between the tree and the list
	CSimpleSplitter	*m_pSplitter;

	BOOL DoImportOperation();

	virtual void PopulateList();

	// Asks the game code for the records and fills the list
	BOOL		UpdateListing();

	// Finds an occlusion record and selects it. Returns false if there is none with the name
	bool		SelectOcclusion(const char* pszName);

	OcclusionSurfaceEditInfo	m_Records[OCCLUSION_MAX_OCCLUSION_TYPES];
	uint32		m_nNumRecords;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	BOOL OnInitDialogBar();

	virtual void	RepositionControls();

	// The position of the splitter
	virtual void	SaveLayout();
	virtual void	LoadLayout();

	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDestroy();
	afx_msg void OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblClickOcclusion( NMHDR * pNMHDR, LRESULT * pResult );
	afx_msg void OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
	DECLARE_MESSAGE_MAP()
};

#endif // __OCCLUSIONDLG_H__
