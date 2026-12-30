// AssetDelayTreeCtrl.h : a tree with all resources of the document
// (the names in assertions are the authors', the others are ours)

#ifndef __ASSETDELAYTREECTRL_H__
#define __ASSETDELAYTREECTRL_H__

#include "MPDelayTreeCtrl.h"
#include "AssetViewDoc.h"

class CAssetDelayTreeCtrl : public CMPDelayTreeCtrl
{
	DECLARE_DYNAMIC(CAssetDelayTreeCtrl)

public:

	CAssetDelayTreeCtrl();
	virtual ~CAssetDelayTreeCtrl();

	bool			PopulateTree(CAssetViewDoc* pDocument, CView* pTreeView, CTreeContainer* pRootItem);

	//finds the item of the resource, below the items that lead to it
	HTREEITEM		FindItem(CAssetResource* pResource, const CTreeContainer::TContainerList& Path, uint32 nPath, HTREEITEM hItem);

	HTREEITEM		GetRoot() const		{ return m_hRoot; }

protected:

	//the items of the resources, sorted by resource
	struct SResourceItem
	{
		SResourceItem() : m_pResource(NULL), m_hItem(NULL)	{}
		SResourceItem(CAssetResource* pResource, HTREEITEM hItem) : m_pResource(pResource), m_hItem(hItem)	{}

		bool operator<(CAssetResource* pResource) const		{ return m_pResource < pResource; }

		CAssetResource*	m_pResource;
		HTREEITEM		m_hItem;
	};
	typedef std::vector<SResourceItem> TResourceItemList;

	virtual bool	PopulateItem(HTREEITEM hItem, LPARAM lParam);

	void			AddChildren(HTREEITEM hParent, CTreeContainer* pTreeItem);

	//is there a file or a folder for the item?
	bool			DoesItemExist(HTREEITEM hItem);

	//is there a resource below the item...
	bool			HasVisibleResource(CTreeContainer* pTreeItem);		//that passes the filter
	bool			HasExistingResource(CTreeContainer* pTreeItem);

	void			GetSize(CTreeContainer* pTreeItem, uint32 nPlatform, uint64& nSize);
	void			GetResourceCount(CTreeContainer* pTreeItem, uint32& nCount);

	DECLARE_MESSAGE_MAP()
	afx_msg void	OnRClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg LRESULT	OnMenuClosed(WPARAM wParam, LPARAM lParam);

public:

	CAssetViewDoc*		m_pDocument;
	CView*				m_pTreeView;
	HTREEITEM			m_hRoot;
	HTREEITEM			m_hMenuItem;		//the item that the menu is for
	TResourceItemList	m_ItemList;
};

#endif  // __ASSETDELAYTREECTRL_H__
