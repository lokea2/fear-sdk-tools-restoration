// AssetTreeTo.cpp : implementation file
//

#include "stdafx.h"
#include "AssetTreeTo.h"

IMPLEMENT_DYNAMIC(CAssetTreeTo, CAssetWalkTree)

BEGIN_MESSAGE_MAP(CAssetTreeTo, CAssetWalkTree)
END_MESSAGE_MAP()

CAssetTreeTo::CAssetTreeTo()
{
}

CAssetTreeTo::~CAssetTreeTo()
{
}

bool CAssetTreeTo::HasChildren(CAssetResource* pResource)
{
	return pResource->m_DependencyToList.size() != 0;
}

bool CAssetTreeTo::PopulateItem(HTREEITEM hItem, LPARAM lParam)
{
	CWaitCursor WaitCursor;

	SItemData* pItemData = (SItemData*)lParam;
	if(!pItemData || (pItemData == (SItemData*)-1) || (pItemData->m_eType != eItem_Resource) || !pItemData->m_pResource)
		return false;

	CAssetResource* pParent = pItemData->m_pResource;
	TFolderList FolderList;

	uint32 nDependencyCount = (uint32)pParent->m_DependencyToList.size();
	for(uint32 nDependency = 0; nDependency < nDependencyCount; nDependency++)
	{
		CAssetDependency* pDependency = pParent->m_DependencyToList[nDependency];
		if(!pDependency)
			continue;

		uint32 nResourceCount = (uint32)pDependency->m_SourceList.size();
		for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
		{
			CAssetResource* pResource = pDependency->m_SourceList[nResource];
			if(pResource)
				AddResourceToTree(pResource, hItem, FolderList);
		}
	}

	SortChildren(hItem);

	uint32 nFolderCount = (uint32)FolderList.size();
	for(uint32 nFolder = 0; nFolder < nFolderCount; nFolder++)
		SortChildren(FolderList[nFolder].m_hItem);

	return true;
}
