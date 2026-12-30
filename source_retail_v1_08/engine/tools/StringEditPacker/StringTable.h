#ifndef __STRINGTABLE_H__
#define __STRINGTABLE_H__

// The string table of StringEditPacker. It is the table of
// engine\tools\shared\engine\StringTable.h (same hash and comparison, same
// members) with two differences seen in StringEditPacker.dll: AddString
// returns the index of the string instead of its offset, and the strings are
// padded to a dword for any character size. The file names are ours.

#include "ltassert.h"
#include "ltstrutils.h"
#include <hash_map>
#include <string>
#include <vector>

template<class TChar>
class CStringTableHashCompare : public stdext::hash_compare<std::basic_string<TChar> >
{
public:
	typedef std::basic_string<TChar> TString;

	size_t operator()(const TString& sString) const
	{
		size_t nHash = 5381;
		const uint32 nLength = LTStrLen(sString.c_str());
		for (uint32 nChar = 0; nChar < nLength; ++nChar)
			nHash = nHash * 33 + sString.c_str()[nChar];
		return nHash;
	}

	bool operator()(const TString& sLeft, const TString& sRight) const
	{
		return LTStrCmp(sLeft.c_str(), sRight.c_str()) != 0;
	}
};

template<class TChar, class THashCompare>
class CStringTableTemplate
{
public:
	CStringTableTemplate() : m_nStrings(0) {}

	uint32 AddString(const TChar* szString);

	const TChar* GetData() const { return &m_sStringTable[0]; }
	uint32 GetSize() const { return static_cast<uint32>(m_sStringTable.size()); }
	uint32 GetNumStrings() const { return m_nStrings; }

private:
	struct SStringInfo
	{
		SStringInfo() : m_nIndex(uint32(-1)), m_nOffset(0) {}

		uint32 m_nIndex;
		uint32 m_nOffset;
	};

	typedef std::basic_string<TChar> TString;
	typedef stdext::hash_map<TString, SStringInfo, THashCompare> TStringOffsets;
	std::vector<TChar> m_sStringTable;
	TStringOffsets m_Offsets;
	uint32 m_nStrings;
};

#endif
