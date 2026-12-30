#ifndef __GDBEDITTYPERECORDLINKVALUEACTIVATEDLG_H__
#define __GDBEDITTYPERECORDLINKVALUEACTIVATEDLG_H__

#include "GDBEditTypeRecordLinkData.h"
#include "MPToolbar.h"

class CGDBEditTypeRecordLink;
class CGDBEditRecord;
class CSimpleSplitter;

// Browses the categories that a RecordLink accepts and chooses a record.
// (The class and the methods UpdateTreeParent, PopulateTree, SaveRecordMRU and LoadRecordMRU have the authors'
// names, from the asserts; the other names are ours.)
class CGDBEditTypeRecordLinkValueActivateDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeRecordLinkValueActivateDlg)

public:
	enum { IDD = 258, RESULT_NONE = 4096 };

	CGDBEditTypeRecordLinkValueActivateDlg(CWnd* pParent);
	virtual ~CGDBEditTypeRecordLinkValueActivateDlg();

	// The dialog needs its arguments: it does not run without them.
	virtual INT_PTR DoModal() { return IDABORT; }
	INT_PTR DoModal(CGDBEditTypeRecordLink* pRecordLink, CGDBEditTypeRecordLinkData::TCategories* pCategoryList, CGDBEditRecord* pRecord);
	CGDBEditRecord* GetRecord() const { return m_pRecord; }

protected:
	// An item of the list: a category or a record
	struct SItem
	{
		enum EType { CATEGORY, RECORD };

		SItem(EType eType, void* pObject) : m_eType(eType), m_pObject(pObject) {}

		EType				GetType() const { return m_eType; }
		CGDBEditCategory*	GetCategory() const { return (CGDBEditCategory*)m_pObject; }
		CGDBEditRecord*		GetRecord() const { return (CGDBEditRecord*)m_pObject; }

		EType	m_eType;
		void*	m_pObject;
	};

	enum ESort { SORT_NONE, SORT_NAME, SORT_NAME_REVERSE, SORT_COMMENT, SORT_COMMENT_REVERSE };

	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual void OnOK();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSizing(UINT nSide, LPRECT pRect);
	afx_msg void OnDestroy();
	afx_msg void OnClear();
	afx_msg void OnTreeItemExpanded(NMHDR* pNotify, LRESULT* pResult);
	afx_msg void OnTreeSelChanged(NMHDR* pNotify, LRESULT* pResult);
	afx_msg void OnListDeleteItem(NMHDR* pNotify, LRESULT* pResult);
	afx_msg void OnListItemActivate(NMHDR* pNotify, LRESULT* pResult);
	afx_msg void OnListItemChanged(NMHDR* pNotify, LRESULT* pResult);
	afx_msg void OnHeaderClick(NMHDR* pNotify, LRESULT* pResult);
	afx_msg void OnPathEditChange();
	afx_msg void OnPathSelChange();
	afx_msg void OnCycleMode();
	afx_msg void OnUpOneLevel();
	afx_msg void OnTileMode();
	afx_msg void OnIconMode();
	afx_msg void OnListMode();
	afx_msg void OnDetailsMode();
	afx_msg void OnUpdateTileMode(CCmdUI* pCmdUI);
	afx_msg void OnUpdateIconMode(CCmdUI* pCmdUI);
	afx_msg void OnUpdateListMode(CCmdUI* pCmdUI);
	afx_msg void OnUpdateDetailsMode(CCmdUI* pCmdUI);
	afx_msg void OnToolbarDropDown(NMHDR* pNotify, LRESULT* pResult);
	afx_msg BOOL OnToolTip(UINT nID, NMHDR* pNotify, LRESULT* pResult);
	afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
	afx_msg LRESULT OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam);
	afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT pDrawItem);
	afx_msg void OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT pMeasureItem);
	DECLARE_MESSAGE_MAP()

	static void GetItemName(SItem* pItem, std::wstring& sName);
	static void GetItemComment(SItem* pItem, std::wstring& sComment);
	static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

	void InitToolbar();
	void InitTree();
	void InitList();
	void CreateListImages();
	void RepositionControls(int cx, int cy);

	int GetTreeImage(int nImage);
	void UpdateTreeParent(HTREEITEM hTree);
	void PopulateTree();
	void InsertPath(const wchar_t* szPath);
	HTREEITEM InsertCategory(HTREEITEM hParent, CGDBEditCategory* pCategory);
	HTREEITEM FindCategory(CGDBEditCategory* pCategory, HTREEITEM hItem);
	void SelectCategory(CGDBEditCategory* pCategory);
	bool SelectRecord(CGDBEditRecord* pRecord, HTREEITEM hItem);

	void PopulateList(CGDBEditCategory* pCategory, CGDBEditRecord* pRecord);
	void SetTileColumns(int nItem);
	void ClearSort();

	int GetViewMode();
	void SetViewMode(int nMode);
	void UpdateViewButton();
	void SaveColumns();
	void RestoreWindowPosition();
	void SaveWindowPosition();
	void SaveRecordMRU(CGDBEditRecord* pRecord);
	void LoadRecordMRU();

	CGDBEditTypeRecordLinkData::TCategories*	m_pCategoryList;
	HTREEITEM				m_hRoot;
	CGDBEditTypeRecordLink*	m_pRecordLink;
	CGDBEditRecord*			m_pRecord;
	CGDBEditCategory*		m_pCategory;
	int						m_nSort;
	bool					m_bNewControls;		// comctl32.dll 6 with the tile view
	CComboBox				m_Path;
	CTreeCtrl				m_Tree;
	CListCtrl				m_List;
	CScrollBar				m_SizeGrip;
	CMPToolbarCtrl			m_Toolbar;
	CImageList				m_ToolbarImages;
	CImageList				m_SmallImages;
	CImageList				m_LargeImages;
	CSimpleSplitter*		m_pSplitter;
	CButton					m_OK;
	CButton					m_Cancel;
	CButton					m_Clear;
	CMenu					m_ViewMenu;
};

#endif
