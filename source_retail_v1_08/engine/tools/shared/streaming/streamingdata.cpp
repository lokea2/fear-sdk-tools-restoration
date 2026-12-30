//------------------------------------------------------------------
// streamingdata.cpp
//
// Writes the streaming data of a level as text: the asset list, and a table for a spreadsheet program. Only the editor
// needs these.
// (File name reconstructed.)
//------------------------------------------------------------------
#include "bdefs.h"
#include "streamingregion.h"
#include "resourceextensions.h"
#include <algorithm>

#include <fstream>
#include <iostream>
#include <vector>
#include <time.h>

typedef std::vector<const SRegionAsset*> TAssetArray;

//the size of all the assets
static uint32 GetTotalSize(const TAssetArray& Assets)
{
	uint32 nSize = 0;
	for(TAssetArray::const_iterator it = Assets.begin(); it != Assets.end(); ++it)
	{
		nSize += (*it)->m_nSize;
	}
	return nSize;
}

static void GetAssets(const CRegionAssetList& AssetList, TAssetArray& Assets)
{
	for(CRegionAssetList::TAssetMap::const_iterator it = AssetList.m_Assets.begin(); it != AssetList.m_Assets.end(); ++it)
	{
		Assets.push_back(it->second);
	}
}

//splits the assets of the linked region in the ones that the first region has too, and the others
static void GetAssets(const CRegionAssetList& AssetList, const CRegionAssetList& Linked, TAssetArray& Shared, TAssetArray& Unique)
{
	for(CRegionAssetList::TAssetMap::const_iterator it = Linked.m_Assets.begin(); it != Linked.m_Assets.end(); ++it)
	{
		const SRegionAsset* pAsset = it->second;
		if(AssetList.Contains(pAsset->m_sName.c_str()))
			Shared.push_back(pAsset);
		else
			Unique.push_back(pAsset);
	}
}

//the number of different directories that the assets are in
static uint32 GetNumDirectories(const TAssetArray& Assets)
{
	std::vector<bool> Remaining;
	Remaining.resize(Assets.size(), true);

	uint32 nNumDirectories = 0;

	for(uint32 nAsset = 0; nAsset < Assets.size(); nAsset++)
	{
		if(!Remaining[nAsset])
			continue;

		Remaining[nAsset] = false;
		nNumDirectories++;

		//find the end of the directory
		const char* pszName = Assets[nAsset]->m_sName.c_str();
		uint32 nDirLen = 0;
		uint32 nNameLen = LTStrLen(pszName);
		for(uint32 nChar = 0; nChar < nNameLen; nChar++)
		{
			if((pszName[nChar] == '\\') || (pszName[nChar] == '/'))
				nDirLen = nChar + 1;
		}

		//and remove all the other assets in it
		for(uint32 nOther = nAsset + 1; nOther < Assets.size(); nOther++)
		{
			if(!Remaining[nOther])
				continue;

			const char* pszOther = Assets[nOther]->m_sName.c_str();
			if(LTSubStrICmp(pszName, pszOther, nDirLen) != 0)
				continue;

			bool bSame = true;
			uint32 nOtherLen = LTStrLen(pszOther);
			for(uint32 nChar = nDirLen; nChar < nOtherLen; nChar++)
			{
				if((pszName[nChar] == '\\') || (pszName[nChar] == '/'))
				{
					bSame = false;
					break;
				}
			}

			if(bSame)
				Remaining[nOther] = false;
		}
	}

	return nNumDirectories;
}

//writes the assets of a region
static void WriteRegionAssets(std::ostream& File, const char* pszName, uint32 nLimit, const CRegionAssetList& Assets)
{
	uint32 nSize = Assets.GetTotalSize();

	float fUsed;
	if(nLimit > 0)
		fUsed = (float)nSize / (float)nLimit;
	else
		fUsed = 0.0f;

	File << ";---------------------------------------------------" << std::endl;
	File << "; Region Files: " << Assets.GetSize() << std::endl;
	File << "; Region Limit: " << nLimit << std::endl;
	File << "; Resource Size: " << nSize << " (" << (uint32)(fUsed * 100.0f + 0.5f) << "%)" << std::endl;
	File << "[" << pszName << "]" << std::endl;

	//the comments are in one column
	uint32 nMaxLength = 0;
	CRegionAssetList::TAssetMap::const_iterator it;
	for(it = Assets.m_Assets.begin(); it != Assets.m_Assets.end(); ++it)
	{
		nMaxLength = LTMAX(nMaxLength, it->second->m_sName.size());
	}

	for(it = Assets.m_Assets.begin(); it != Assets.m_Assets.end(); ++it)
	{
		File << it->second->m_sName.c_str();

		uint32 nSpaces = nMaxLength - it->second->m_sName.size();
		for(uint32 nSpace = 0; nSpace < nSpaces; nSpace++)
		{
			File << ' ';
		}

		File << " ;Source:";
		File << " A: " << it->second->m_nManualRefs;
		File << " S: " << it->second->m_nAutomaticRefs;
		File << " O: " << it->second->m_nOptionalRefs;
		File << " P: " << (it->second->m_bGlobal ? "Y " : "N ");
		File << "  Size: " << it->second->m_nSize;
		File << std::endl;
	}
}

//writes the rows of a region for the spreadsheet
static void WriteAssetTable(std::ostream& File, const char* pszName, const CRegionAssetList& Assets)
{
	for(CRegionAssetList::TAssetMap::const_iterator it = Assets.m_Assets.begin(); it != Assets.m_Assets.end(); ++it)
	{
		File << pszName << ", ";
		File << it->second->m_sName.c_str() << ", ";
		File << it->second->m_nSize << ", ";
		File << it->second->m_nManualRefs << ", ";
		File << it->second->m_nAutomaticRefs << ", ";
		File << it->second->m_nOptionalRefs << ", ";
		File << (it->second->m_bGlobal ? "Y, " : ", ");

		int32 nExtension = CResExtUtil::GetExtensionIndex(it->second->m_sName.c_str());
		File << ((nExtension < 0) ? "" : it->second->m_sName.c_str() + nExtension) << std::endl;
	}
}

bool CStreamingData::SaveAssetList(const char* pszFilename) const
{
	std::ofstream File(pszFilename);
	if(!File.good())
		return false;

	time_t Time = time(NULL);

	File << ";-----------------------------------------------------------------------------------" << std::endl;
	File << "; This is an automatically generated asset list that contains all of the resources" << std::endl;
	File << "; that are used within the level. This file should not be modified." << std::endl;
	File << "; Generated: " << ctime(&Time);
	File << "; For the asset source: " << std::endl;
	File << ";  A - Number of times asset was referenced by the asset list" << std::endl;
	File << ";  S - Number of polygons the asset was referenced with static world geometry" << std::endl;
	File << ";  O - Number of times asset was referenced by object analysis" << std::endl;
	File << ";  P - Asset was promoted to the global region" << std::endl;
	File << ";-----------------------------------------------------------------------------------" << std::endl;
	File << std::endl;
	File << "[Automatic Assets]" << std::endl;
	File << std::endl;

	WriteRegionAssets(File, "Global", m_GlobalRegion.m_nMemoryLimit, m_GlobalRegion.m_Assets);
	File << std::endl;

	for(uint32 nRegion = 0; nRegion < m_Regions.GetSize(); nRegion++)
	{
		const CStreamingRegion* pRegion = m_Regions[nRegion];
		WriteRegionAssets(File, pRegion->m_sName.c_str(), pRegion->m_nMemoryLimit, pRegion->m_Assets);
		File << std::endl;
	}

	return true;
}

bool CStreamingData::SaveSpreadsheet(const char* pszWorldName, const char* pszFilename) const
{
	std::ofstream File(pszFilename);
	if(!File.good())
		return false;

	File << "World, " << pszWorldName << std::endl;
	File << std::endl;

	//the regions
	File << "Region, Files, Size, Directories" << std::endl;

	TAssetArray Assets;
	GetAssets(m_GlobalRegion.m_Assets, Assets);
	File << "Global, " << Assets.size() << ", " << GetTotalSize(Assets) << ", " << GetNumDirectories(Assets) << std::endl;

	uint32 nRegion;
	for(nRegion = 0; nRegion < m_Regions.GetSize(); nRegion++)
	{
		const CStreamingRegion* pRegion = m_Regions[nRegion];

		Assets.resize(0);
		GetAssets(pRegion->m_Assets, Assets);
		File << pRegion->m_sName.c_str() << ", " << Assets.size() << ", " << GetTotalSize(Assets) << ", " << GetNumDirectories(Assets) << std::endl;
	}
	File << std::endl;

	//what the linked regions have in common
	File << "Region, Linked, Unique Files, Unique Size, Unique Dirs, Shared Files, Shared Size, Shared Dirs" << std::endl;

	TAssetArray Shared;
	TAssetArray Unique;
	for(nRegion = 0; nRegion < m_Regions.GetSize(); nRegion++)
	{
		const CStreamingRegion* pRegion = m_Regions[nRegion];
		for(uint32 nLink = 0; nLink < pRegion->m_Links.GetSize(); nLink++)
		{
			const CStreamingRegion* pLink = pRegion->m_Links[nLink]->m_pLink;

			Shared.resize(0);
			Unique.resize(0);
			GetAssets(pRegion->m_Assets, pLink->m_Assets, Shared, Unique);

			File << pRegion->m_sName.c_str() << ", ";
			File << pLink->m_sName.c_str() << ", ";
			File << Unique.size() << ", ";
			File << GetTotalSize(Unique) << ", ";
			File << GetNumDirectories(Unique) << ", ";
			File << Shared.size() << ", ";
			File << GetTotalSize(Shared) << ", ";
			File << GetNumDirectories(Shared) << std::endl;
		}
	}
	File << std::endl;

	//all the assets
	File << "Region, Asset, Size, AssetList, StaticGeom, Objects, Promoted, Extension" << std::endl;

	WriteAssetTable(File, "Global", m_GlobalRegion.m_Assets);
	for(nRegion = 0; nRegion < m_Regions.GetSize(); nRegion++)
	{
		const CStreamingRegion* pRegion = m_Regions[nRegion];
		WriteAssetTable(File, pRegion->m_sName.c_str(), pRegion->m_Assets);
	}

	return true;
}
