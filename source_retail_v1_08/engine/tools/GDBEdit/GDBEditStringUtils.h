// Helpers for strings. (The file name, TokenizeString, wszString and wszTokens are the authors'.)
#ifndef __GDBEDITSTRINGUTILS_H__
#define __GDBEDITSTRINGUTILS_H__

#include <string>
#include <vector>

// Split a string at every character of wszTokens
inline void TokenizeString(const wchar_t* wszString, std::vector<std::wstring>& aParts, const wchar_t* wszTokens)
{
#line 57
	LTASSERT(wszString, "TokenizeString");
	LTASSERT(wszTokens, "TokenizeString");
	if (!wszString || !wszTokens)
		return;

	uint32 nLen = (uint32)wcslen(wszString);
	uint32 nNumTokens = (uint32)wcslen(wszTokens);
	if (!nLen || !nNumTokens)
		return;

	uint32 nStart = 0;
	for (uint32 i = 0; i < nLen; ++i)
	{
		for (uint32 j = 0; j < nNumTokens; ++j)
		{
			if (wszString[i] == wszTokens[j])
			{
				std::wstring sPart;
				sPart.insert(0, &wszString[nStart], i - nStart);
				aParts.push_back(sPart);
				nStart = i + 1;
				break;
			}
		}
	}

	std::wstring sPart;
	sPart.insert(0, &wszString[nStart], nLen - nStart);
	aParts.push_back(sPart);
}

#endif
