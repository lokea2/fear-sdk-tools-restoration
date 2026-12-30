#ifndef __STRINGTABLE_H__
#define __STRINGTABLE_H__

// Holds the strings of a file, each one only once. (Names reconstructed, except the ones of the classes, GetString and
// m_sStringTable.)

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
		return !LTStrEquals(sLeft.c_str(), sRight.c_str());
	}
};

//the same without looking at the case
template<class TChar>
class CStringTableHashICompare : public stdext::hash_compare<std::basic_string<TChar> >
{
public:
	typedef std::basic_string<TChar> TString;

	size_t operator()(const TString& sString) const
	{
		size_t nHash = 5381;
		const uint32 nLength = LTStrLen(sString.c_str());
		for (uint32 nChar = 0; nChar < nLength; ++nChar)
			nHash = nHash * 33 + tolower(sString.c_str()[nChar]);
		return nHash;
	}

	bool operator()(const TString& sLeft, const TString& sRight) const
	{
		return !LTStrIEquals(sLeft.c_str(), sRight.c_str());
	}
};

//where a string is (all the kinds of tables share it)
struct SStringInfo
{
	SStringInfo() : m_nIndex(uint32(-1)), m_nOffset(0) {}

	uint32 m_nIndex;
	uint32 m_nOffset;
};

template<class TChar, class THashCompare>
class CStringTableTemplate
{
public:
	CStringTableTemplate() : m_nStrings(0) {}

	// Adds a string if it is not there yet, returns the offset in the table
	uint32 AddString(const TChar* szString);
	// The same, but returns the index of the string
	uint32 AddStringIndex(const TChar* szString);

	bool FindString(const TChar* szString, uint32& nOffset) const;
	bool FindString(const TChar* szString, uint32& nOffset, uint32& nIndex) const;
	const TChar* GetString(uint32 nIndex) const;
	void GetData(uint32& nSize, const TChar*& pData) const
	{
		nSize = GetSize();
		pData = &m_sStringTable[0];
	}
	uint32 GetNumStrings() const { return m_nStrings; }
	uint32 GetSize() const { return static_cast<uint32>(m_sStringTable.size()); }

private:
	uint32 GetAlignedSize(uint32 nChars) const;

	typedef std::basic_string<TChar> TString;
	typedef stdext::hash_map<TString, SStringInfo, THashCompare> TStringOffsets;
	std::vector<TChar> m_sStringTable;
	TStringOffsets m_Offsets;
	uint32 m_nStrings;
};

template<class TChar, class THashCompare>
inline const TChar* CStringTableTemplate<TChar, THashCompare>::GetString(uint32 nIndex) const
{
#line 171
	LTASSERT(nIndex < m_sStringTable.size(), "Error: Invalid index specified");
	return &m_sStringTable[0] + nIndex;
}

//the strings of a packed file
class CStreamingStringTable : public CStringTableTemplate<char, CStringTableHashCompare<char> >
{
};

#endif
