//------------------------------------------------------------------
// MPDelayTreeCtrl.h
//
// A tree that gets the children of an item when it is expanded for the first time. Until then the item has a dummy child.
// (The name of the class is the authors', the others are ours)
//------------------------------------------------------------------
#ifndef __MPDELAYTREECTRL_H__
#define __MPDELAYTREECTRL_H__

class CMPDelayTreeCtrl : public CTreeCtrl
{
	DECLARE_DYNAMIC(CMPDelayTreeCtrl)

public:

	CMPDelayTreeCtrl();
	virtual ~CMPDelayTreeCtrl();

	//adds an item that has children
	HTREEITEM		InsertDelayItem(LPCTSTR szText, int nImage, int nSelectedImage, HTREEITEM hParent, HTREEITEM hInsertAfter);

protected:

	//adds the children of the item
	virtual bool	PopulateItem(HTREEITEM hItem, LPARAM lParam) = 0;

	HTREEITEM		InsertDummyItem(HTREEITEM hParent);

	DECLARE_MESSAGE_MAP()
	afx_msg BOOL	OnItemExpanding(NMHDR* pNMHDR, LRESULT* pResult);
};

#endif  // __MPDELAYTREECTRL_H__
