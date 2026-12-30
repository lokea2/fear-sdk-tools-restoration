#ifndef __REGIONASSETLIST_H__
#define __REGIONASSETLIST_H__

#include "bdefs.h"
#include "ltstrutils.h"
#include <ctype.h>
#include <hash_map>
#include <string>

class ILTOutConverter;
class CStreamingStringTable;

struct SResourceNameCompare : public stdext::hash_compare<const char*>
{
	enum { bucket_size = 4, min_buckets = 8 };

	size_t operator()(const char* pszName) const
	{
		size_t nHash = 0;
		for (; *pszName; ++pszName)
			nHash = toupper(*pszName) + 29 * nHash - 'A';
		return nHash;
	}
	bool operator()(const char* pszLeft, const char* pszRight) const { return LTStrICmp(pszLeft, pszRight) != 0; }
};

struct SRegionAsset
{
	SRegionAsset();

	std::string m_sName;
	uint32 m_nSize;
	uint32 m_nManualRefs;
	uint32 m_nAutomaticRefs;
	uint32 m_nOptionalRefs;
	bool m_bGlobal;
};

class CRegionAssetList
{
public:
	CRegionAssetList();
	~CRegionAssetList();

	enum EReference
	{
		eAutomatic = 1,
		eManual = 2,
		eOptional = 4
	};

	bool Add(const char* pszName, uint32 nSize, uint32 nReferences);
	bool Add(const SRegionAsset& Asset);
	bool Contains(const char* pszName) const;
	bool Remove(const char* pszName);
	uint32 GetSize() const { return static_cast<uint32>(m_Assets.size()); }

	//the size of all the assets in bytes
	uint32 GetTotalSize() const;

	void AddStrings(CStreamingStringTable& Strings) const;
	bool Save(ILTOutConverter& OutFile, const CStreamingStringTable& Strings) const;

	typedef stdext::hash_map<const char*, SRegionAsset*, SResourceNameCompare> TAssetMap;
	TAssetMap m_Assets;

private:
	CRegionAssetList(const CRegionAssetList&);
	CRegionAssetList& operator=(const CRegionAssetList&);
};

#endif
