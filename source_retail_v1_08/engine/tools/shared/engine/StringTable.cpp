// Holds the strings of a file, each one only once. (The name of the file is inferred.)
#include "StringTable.h"

// The strings begin at a multiple of four bytes
template<class TChar, class THashCompare>
uint32 CStringTableTemplate<TChar, THashCompare>::GetAlignedSize(uint32 nChars) const
{
	const uint32 nAlignment = sizeof(uint32) / sizeof(TChar);
	const uint32 nRemainder = nChars % nAlignment;
	if (nRemainder)
		return nChars - nRemainder + nAlignment;
	return nChars;
}

template<class TChar, class THashCompare>
uint32 CStringTableTemplate<TChar, THashCompare>::AddString(const TChar* szString)
{
	std::pair<typename TStringOffsets::iterator, bool> Entry;
	Entry = m_Offsets.insert(typename TStringOffsets::value_type(szString, SStringInfo()));
	if (!Entry.second)
		return Entry.first->second.m_nOffset;

	const uint32 nChars = LTStrLen(szString) + 1;
	const uint32 nAlignedChars = GetAlignedSize(nChars);

	const uint32 nOffset = GetSize();
	const uint32 nNewSize = nAlignedChars + nOffset;
	m_sStringTable.resize(nNewSize);
	memcpy(&m_sStringTable[nOffset], szString, nChars * sizeof(TChar));
	Entry.first->second.m_nIndex = m_nStrings++;
	Entry.first->second.m_nOffset = nOffset;
	return nOffset;
}

template<class TChar, class THashCompare>
uint32 CStringTableTemplate<TChar, THashCompare>::AddStringIndex(const TChar* szString)
{
	std::pair<typename TStringOffsets::iterator, bool> Entry;
	Entry = m_Offsets.insert(typename TStringOffsets::value_type(szString, SStringInfo()));
	if (!Entry.second)
		return Entry.first->second.m_nIndex;

	const uint32 nChars = LTStrLen(szString) + 1;
	const uint32 nAlignedChars = GetAlignedSize(nChars);

	const uint32 nOffset = GetSize();
	const uint32 nNewSize = nAlignedChars + nOffset;
	m_sStringTable.resize(nNewSize);
	memcpy(&m_sStringTable[nOffset], szString, nChars * sizeof(TChar));
	Entry.first->second.m_nIndex = m_nStrings++;
	Entry.first->second.m_nOffset = nOffset;
	return Entry.first->second.m_nIndex;
}

template<class TChar, class THashCompare>
bool CStringTableTemplate<TChar, THashCompare>::FindString(const TChar* szString, uint32& nOffset) const
{
	typename TStringOffsets::const_iterator i;
	i = m_Offsets.lower_bound(szString);
	if (i != m_Offsets.end() && LTStrEquals(i->first.c_str(), szString))
	{
		nOffset = i->second.m_nOffset;
		return true;
	}
	return false;
}

template<class TChar, class THashCompare>
bool CStringTableTemplate<TChar, THashCompare>::FindString(const TChar* szString, uint32& nOffset, uint32& nIndex) const
{
	typename TStringOffsets::const_iterator i = m_Offsets.find(szString);
	if (i != m_Offsets.end() && LTStrEquals(i->first.c_str(), szString))
	{
		nOffset = i->second.m_nOffset;
		nIndex = i->second.m_nIndex;
		return true;
	}
	return false;
}

template class CStringTableTemplate<char, CStringTableHashCompare<char> >;
template class CStringTableTemplate<char, CStringTableHashICompare<char> >;
template class CStringTableTemplate<wchar_t, CStringTableHashCompare<wchar_t> >;
template class CStringTableTemplate<wchar_t, CStringTableHashICompare<wchar_t> >;
