#include "bdefs.h"
#include "regionassetlist.h"
#include "stringtable.h"
#include "iltoutconverter.h"

SRegionAsset::SRegionAsset() : m_nSize(0), m_nManualRefs(0), m_nAutomaticRefs(0),
	m_nOptionalRefs(0), m_bGlobal(false)
{
}

CRegionAssetList::CRegionAssetList()
{
}

CRegionAssetList::~CRegionAssetList()
{
	for (TAssetMap::iterator iAsset = m_Assets.begin(); iAsset != m_Assets.end(); ++iAsset)
		delete iAsset->second;
}

bool CRegionAssetList::Contains(const char* pszName) const
{
	TAssetMap::const_iterator iAsset = m_Assets.find(pszName);
	if (iAsset == m_Assets.end())
		return false;
	return true;
}

bool CRegionAssetList::Remove(const char* pszName)
{
	TAssetMap::iterator iAsset = m_Assets.find(pszName);
	if (iAsset == m_Assets.end())
		return false;

	SRegionAsset* pAsset = iAsset->second;
	m_Assets.erase(iAsset);
	delete pAsset;
	return true;
}

static void AddReferences(SRegionAsset* pAsset, uint32 nReferences)
{
	if (nReferences & CRegionAssetList::eAutomatic)
		++pAsset->m_nAutomaticRefs;
	if (nReferences & CRegionAssetList::eManual)
		++pAsset->m_nManualRefs;
	if (nReferences & CRegionAssetList::eOptional)
		++pAsset->m_nOptionalRefs;
}

bool CRegionAssetList::Add(const char* pszName, uint32 nSize, uint32 nReferences)
{
	TAssetMap::iterator iAsset = m_Assets.find(pszName);
	if (iAsset != m_Assets.end())
	{
		SRegionAsset* pAsset = iAsset->second;
		AddReferences(pAsset, nReferences);
		return true;
	}

	SRegionAsset* pAsset = new SRegionAsset;
	if (pAsset)
	{
		pAsset->m_sName = pszName;
		pAsset->m_nSize = nSize;
		AddReferences(pAsset, nReferences);

		std::pair<TAssetMap::iterator, bool> Result;
		Result = m_Assets.insert(TAssetMap::value_type(pAsset->m_sName.c_str(), pAsset));
		if (!Result.second)
			delete pAsset;
		else
			return true;
	}
	return false;
}

bool CRegionAssetList::Add(const SRegionAsset& Asset)
{
	TAssetMap::iterator iAsset = m_Assets.find(Asset.m_sName.c_str());
	if (iAsset != m_Assets.end())
	{
		iAsset->second->m_nManualRefs += Asset.m_nManualRefs;
		iAsset->second->m_nAutomaticRefs += Asset.m_nAutomaticRefs;
		iAsset->second->m_nOptionalRefs += Asset.m_nOptionalRefs;
		iAsset->second->m_bGlobal = iAsset->second->m_bGlobal || Asset.m_bGlobal;
		return true;
	}

	SRegionAsset* pAsset = new SRegionAsset;
	if (!pAsset)
		return false;

	pAsset->m_sName = Asset.m_sName;
	pAsset->m_nSize = Asset.m_nSize;
	pAsset->m_nManualRefs = Asset.m_nManualRefs;
	pAsset->m_nAutomaticRefs = Asset.m_nAutomaticRefs;
	pAsset->m_nOptionalRefs = Asset.m_nOptionalRefs;
	pAsset->m_bGlobal = Asset.m_bGlobal;
	std::pair<TAssetMap::iterator, bool> Result;
	Result = m_Assets.insert(TAssetMap::value_type(pAsset->m_sName.c_str(), pAsset));
	if (Result.second)
		return true;
	delete pAsset;
	return false;
}

static inline void SplitAssetName(const char* pszName, std::string& sFolder, std::string& sFile)
{
	const char* pszSlash = NULL;
	const char* pszEnd = pszName;
	for (; *pszEnd; ++pszEnd)
	{
		if (*pszEnd == '\\' || *pszEnd == '/')
			pszSlash = pszEnd;
	}

	if (pszSlash)
	{
		sFolder.assign(pszName, pszSlash);
		sFile.assign(pszSlash + 1, pszEnd);
	}
	else
	{
		sFolder = "";
		sFile = pszName;
	}
}

void CRegionAssetList::AddStrings(CStreamingStringTable& Strings) const
{
	for (TAssetMap::const_iterator iAsset = m_Assets.begin(); iAsset != m_Assets.end(); ++iAsset)
	{
		const SRegionAsset* pAsset = iAsset->second;
		std::string sFolder, sFile;
		SplitAssetName(pAsset->m_sName.c_str(), sFolder, sFile);
		Strings.AddString(sFolder.c_str());
		Strings.AddString(sFile.c_str());
	}
}



































































bool CRegionAssetList::Save(ILTOutConverter& OutFile, const CStreamingStringTable& Strings) const
{
	OutFile << GetSize();
	for (TAssetMap::const_iterator iAsset = m_Assets.begin(); iAsset != m_Assets.end(); ++iAsset)
	{
		const SRegionAsset* pAsset = iAsset->second;
		std::string sFolder, sFile;
		SplitAssetName(pAsset->m_sName.c_str(), sFolder, sFile);

		uint32 nFolder, nFile;
		if (!Strings.FindString(sFolder.c_str(), nFolder) ||
			!Strings.FindString(sFile.c_str(), nFile))
		{
			LTERROR("Failed to find asset in string table.");
			return false;
		}

		OutFile << nFolder;
		OutFile << nFile;
	}
	return true;
}

uint32 CRegionAssetList::GetTotalSize() const
{
	uint32 nSize = 0;
	for(TAssetMap::const_iterator it = m_Assets.begin(); it != m_Assets.end(); ++it)
	{
		nSize += it->second->m_nSize;
	}
	return nSize;
}
