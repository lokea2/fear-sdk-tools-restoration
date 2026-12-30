// AssetListView.h : the view with what belongs to the selected resource
// (the names in assertions are the authors', the others are ours)

#ifndef __ASSETLISTVIEW_H__
#define __ASSETLISTVIEW_H__

#include "MPFrameFormView.h"
#include "AssetViewDoc.h"
#include "AssetTreeFrom.h"
#include "AssetTreeTo.h"

class CAssetListView : public CMPFrameFormView
{
protected:
	CAssetListView();
	DECLARE_DYNCREATE(CAssetListView)

public:
	virtual ~CAssetListView();

	virtual void	OnInitialUpdate();

	CAssetViewDoc*	GetDocument() const		{ return (CAssetViewDoc*)m_pDocument; }

protected:

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual void	OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);

	virtual BOOL	OnInitDialog();
	virtual bool	CreateLayout();
	virtual void	SaveLayout();

	void			Populate();
	bool			PopulatePropertyList();
	bool			PopulateSizeList();
	void			UpdateAssetListFrom(CAssetResource* pResource);
	void			UpdateAssetListTo(CAssetResource* pResource);
	void			AddResourceToList(CAssetResource* pResource, uint32 nUseCount, CListCtrl* pList);

	//the list is not sorted any more
	void			ResetSort(CListCtrl* pList, SSortColumn* pSortColumn);
	static int CALLBACK	CompareResources(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);
	static int CALLBACK	CompareProperties(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);
	static int CALLBACK	CompareSizes(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

	DECLARE_MESSAGE_MAP()
	afx_msg void	OnTreeSynchronize();
	afx_msg void	OnTreeFindOnDisk();
	afx_msg void	OnListSynchronize();
	afx_msg void	OnListFindOnDisk();
	afx_msg void	OnListExport();
	afx_msg void	OnListOpen();
	afx_msg void	OnTreeOpen();
	afx_msg void	OnTreeFromSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnTreeToSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnListFromColumnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnListToColumnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnListFromRClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnListToRClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnListFromItemActivate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnListToItemActivate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnPropertyColumnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnSizeColumnClick(NMHDR* pNMHDR, LRESULT* pResult);

	SSortColumn		m_SortFrom;
	SSortColumn		m_SortTo;
	SSortColumn		m_SortProperty;
	SSortColumn		m_SortSize;
	SSortColumn		m_SortCurrent;		//for CompareResources

	CAssetTreeFrom	m_TreeFrom;
	CAssetTreeTo	m_TreeTo;
	CListCtrl		m_ListFrom;
	CListCtrl		m_ListTo;
	CListCtrl		m_PropertyList;
	CListCtrl		m_SizeList;
	CTabCtrl*		m_pTabCtrl;
};

#endif  // __ASSETLISTVIEW_H__
