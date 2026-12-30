// AssetTreeFrom.h : the tree with what the resource depends on
//

#ifndef __ASSETTREEFROM_H__
#define __ASSETTREEFROM_H__

#include "AssetWalkTree.h"

class CAssetTreeFrom : public CAssetWalkTree
{
	DECLARE_DYNAMIC(CAssetTreeFrom)

public:

	CAssetTreeFrom();
	virtual ~CAssetTreeFrom();

protected:

	virtual bool	PopulateItem(HTREEITEM hItem, LPARAM lParam);
	virtual bool	HasChildren(CAssetResource* pResource);

	DECLARE_MESSAGE_MAP()
};

#endif  // __ASSETTREEFROM_H__
