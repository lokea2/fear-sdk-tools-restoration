// The file and TokenizeString are named after the assertions of the build of 2007
#ifndef __ARCHIVESTRINGUTILS_H__
#define __ARCHIVESTRINGUTILS_H__

#include <string>
#include <vector>

// takes a string apart at any of the delimiters
inline void TokenizeString(const char* szString, std::vector<std::string>& Parts, const char* szTokens)
{
	if(!szString || !szTokens)
		return;

	uint32 nLength = strlen(szString);
	uint32 nTokens = strlen(szTokens);
	if(!nLength || !nTokens)
		return;

	uint32 nStart = 0;
	for(uint32 nChar = 0; nChar < nLength; ++nChar)
	{
		for(uint32 nToken = 0; nToken < nTokens; ++nToken)
		{
			if(szString[nChar] == szTokens[nToken])
			{
				std::string sPart;
				sPart.insert(0, &szString[nStart], nChar - nStart);
				Parts.push_back(sPart);
				nStart = nChar + 1;
				break;
			}
		}
	}

	std::string sPart;
	sPart.insert(0, &szString[nStart], nLength - nStart);
	Parts.push_back(sPart);
}

inline void TokenizeString(const wchar_t* wszString, std::vector<std::wstring>& Parts, const wchar_t* wszTokens)
{
	if(!wszString || !wszTokens)
		return;

	uint32 nLength = wcslen(wszString);
	uint32 nTokens = wcslen(wszTokens);
	if(!nLength || !nTokens)
		return;

	uint32 nStart = 0;
	for(uint32 nChar = 0; nChar < nLength; ++nChar)
	{
		for(uint32 nToken = 0; nToken < nTokens; ++nToken)
		{
			if(wszString[nChar] == wszTokens[nToken])
			{
				std::wstring sPart;
				sPart.insert(0, &wszString[nStart], nChar - nStart);
				Parts.push_back(sPart);
				nStart = nChar + 1;
				break;
			}
		}
	}

	std::wstring sPart;
	sPart.insert(0, &wszString[nStart], nLength - nStart);
	Parts.push_back(sPart);
}

#endif
