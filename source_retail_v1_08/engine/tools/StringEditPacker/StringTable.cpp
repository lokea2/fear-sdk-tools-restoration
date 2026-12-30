// The file name is ours (see StringTable.h). Built without the precompiled header of stringeditcreatormgr.cpp.
#include "StringTable.h"

template<class TChar, class THashCompare>
uint32 CStringTableTemplate<TChar, THashCompare>::AddString(const TChar* szString)
{
	std::pair<typename TStringOffsets::iterator, bool> Entry;
	Entry = m_Offsets.insert(typename TStringOffsets::value_type(szString, SStringInfo()));
	if (!Entry.second)
		return Entry.first->second.m_nIndex;

	const uint32 knCharsPerDword = sizeof(uint32) / sizeof(TChar);
	const uint32 nChars = LTStrLen(szString) + 1;
	const uint32 nRemainder = nChars % knCharsPerDword;
	const uint32 nAlignedChars = nRemainder ? nChars + knCharsPerDword - nRemainder : nChars;

	const uint32 nOffset = GetSize();
	const uint32 nNewSize = nAlignedChars + nOffset;
	m_sStringTable.resize(nNewSize, 0);
	memcpy(&m_sStringTable[nOffset], szString, nChars * sizeof(TChar));
	Entry.first->second.m_nIndex = m_nStrings++;
	Entry.first->second.m_nOffset = nOffset;
	return Entry.first->second.m_nIndex;
}

template uint32 CStringTableTemplate<char, CStringTableHashCompare<char> >::AddString(const char* szString);
template uint32 CStringTableTemplate<wchar_t, CStringTableHashCompare<wchar_t> >::AddString(const wchar_t* szString);
