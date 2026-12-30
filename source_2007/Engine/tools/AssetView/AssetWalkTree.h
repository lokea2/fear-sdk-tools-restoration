// AssetWalkTree.h : base of the trees with what the selected resource depends on and what uses it
// (the names in assertions are the authors', the others are ours)

#ifndef __ASSETWALKTREE_H__
#define __ASSETWALKTREE_H__

#include "MPDelayTreeCtrl.h"
#include "AssetViewDoc.h"

class CAssetWalkTree : public CMPDelayTreeCtrl
{
	DECLARE_DYNAMIC(CAssetWalkTree)

public:

	CAssetWalkTree();
	virtual ~CAssetWalkTree();

	bool			PopulateTree(CAssetViewDoc* pDocument, CListCtrl* pListView);

	//the resource of the item, NULL for a folder
	CAssetResource* GetResource(HTREEITEM hItem);

protected:

	//what an item has as its data
	enum EItemType
	{
		eItem_Folder,
		eItem_Resource
	};

	struct SItemData
	{
		SItemData(uint32 nType) : m_eType(eItem_Folder), m_nType(nType)							{}
		SItemData(CAssetResource* pResource) : m_eType(eItem_Resource), m_pResource(pResource)	{}

		EItemType			m_eType;
		union
		{
			uint32			m_nType;		//string of the document
			CAssetResource*	m_pResource;
		};
	};

	//the folders of an item, one for each type of resource
	struct SFolder
	{
		SFolder(uint32 nType, HTREEITEM hItem) : m_nType(nType), m_hItem(hItem)	{}

		uint32		m_nType;
		HTREEITEM	m_hItem;
	};
	typedef std::vector<SFolder> TFolderList;

	//are there resources below the resource?
	virtual bool		HasChildren(CAssetResource* pResource) = 0;

	virtual HTREEITEM	AddResourceToTree(CAssetResource* pResource, HTREEITEM hParent, TFolderList& FolderList);
	virtual HTREEITEM	AddFolderToTree(CAssetResource* pResource, HTREEITEM hParent, TFolderList& FolderList);

	DECLARE_MESSAGE_MAP()
	afx_msg void	OnDeleteItem(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnRClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg LRESULT	OnMenuClosed(WPARAM wParam, LPARAM lParam);
	afx_msg void	OnDblclk(NMHDR* pNMHDR, LRESULT* pResult);

public:

	CAssetViewDoc*	m_pDocument;
	CListCtrl*		m_pListView;
	HTREEITEM		m_hMenuItem;		//the item that the menu is for
};

#endif  // __ASSETWALKTREE_H__
