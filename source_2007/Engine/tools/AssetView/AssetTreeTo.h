// AssetTreeTo.h : the tree with what uses the resource
//

#ifndef __ASSETTREETO_H__
#define __ASSETTREETO_H__

#include "AssetWalkTree.h"

class CAssetTreeTo : public CAssetWalkTree
{
	DECLARE_DYNAMIC(CAssetTreeTo)

public:

	CAssetTreeTo();
	virtual ~CAssetTreeTo();

protected:

	virtual bool	PopulateItem(HTREEITEM hItem, LPARAM lParam);
	virtual bool	HasChildren(CAssetResource* pResource);

	DECLARE_MESSAGE_MAP()
};

#endif  // __ASSETTREETO_H__
