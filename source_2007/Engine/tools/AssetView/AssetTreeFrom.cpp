// AssetTreeFrom.cpp : implementation file
//

#include "stdafx.h"
#include "AssetTreeFrom.h"

IMPLEMENT_DYNAMIC(CAssetTreeFrom, CAssetWalkTree)

BEGIN_MESSAGE_MAP(CAssetTreeFrom, CAssetWalkTree)
END_MESSAGE_MAP()

CAssetTreeFrom::CAssetTreeFrom()
{
}

CAssetTreeFrom::~CAssetTreeFrom()
{
}

bool CAssetTreeFrom::HasChildren(CAssetResource* pResource)
{
	uint32 nDependencyCount = (uint32)pResource->m_DependencyFromList.size();
	for(uint32 nDependency = 0; nDependency < nDependencyCount; nDependency++)
	{
		CAssetDependency* pDependency = pResource->m_DependencyFromList[nDependency];
		if(pDependency && (pDependency->m_ResourceList.size()))
			return true;
	}

	return false;
}

bool CAssetTreeFrom::PopulateItem(HTREEITEM hItem, LPARAM lParam)
{
	CWaitCursor WaitCursor;

	SItemData* pItemData = (SItemData*)lParam;
	if(!pItemData || (pItemData == (SItemData*)-1) || (pItemData->m_eType != eItem_Resource) || !pItemData->m_pResource)
		return false;

	CAssetResource* pParent = pItemData->m_pResource;
	TFolderList FolderList;

	uint32 nDependencyCount = (uint32)pParent->m_DependencyFromList.size();
	for(uint32 nDependency = 0; nDependency < nDependencyCount; nDependency++)
	{
		CAssetDependency* pDependency = pParent->m_DependencyFromList[nDependency];
		if(!pDependency)
			continue;

		uint32 nResourceCount = (uint32)pDependency->m_ResourceList.size();
		for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
		{
			CAssetResource* pResource = pDependency->m_ResourceList[nResource];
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
