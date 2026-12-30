// AssetTreeView.h : the view with all the resources, as trees and as a list
// (the names in assertions are the authors', the others are ours)

#ifndef __ASSETTREEVIEW_H__
#define __ASSETTREEVIEW_H__

#include "MPFrameFormView.h"
#include "AssetViewDoc.h"
#include "AssetDelayTreeCtrl.h"

class CAssetTreeView : public CMPFrameFormView
{
protected:
	CAssetTreeView();
	DECLARE_DYNCREATE(CAssetTreeView)

public:
	virtual ~CAssetTreeView();

	virtual void	OnInitialUpdate();

	CAssetViewDoc*	GetDocument() const		{ return (CAssetViewDoc*)m_pDocument; }

protected:

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual void	OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);

	virtual BOOL	OnInitDialog();
	virtual bool	CreateLayout();
	virtual void	SaveLayout();

	void			PopulateTrees();
	void			PopulateList(CAssetViewDoc* pDocument);

	//the list is not sorted any more
	void			ResetSort();
	static int CALLBACK	CompareResources(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

	//show the selected resource of the document
	void			SelectInList();
	void			SelectInTree(CAssetDelayTreeCtrl* pTree, CTreeContainer* pRootItem);

	//shows the file or the folder of the item in the explorer
	void			FindOnDisk(HTREEITEM hItem, CTreeCtrl* pTree);

	//opens the file of the item or the file that it is in
	void			Open(HTREEITEM hItem, CTreeCtrl* pTree);

	DECLARE_MESSAGE_MAP()
	afx_msg void	OnListColumnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnDiskTreeSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnTypeTreeSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnListItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnFindOnDisk();
	afx_msg void	OnOpen();

	SSortColumn				m_Sort;

	CAssetDelayTreeCtrl		m_DiskTree;
	CAssetDelayTreeCtrl		m_TypeTree;
	CListCtrl				m_List;
	CTabCtrl*				m_pTabCtrl;
};

#endif  // __ASSETTREEVIEW_H__
