//------------------------------------------------------------------
// TokenStringUtils.h
//
// Splits strings
//------------------------------------------------------------------
#ifndef __TOKENSTRINGUTILS_H__
#define __TOKENSTRINGUTILS_H__

#include <string>
#include <vector>

typedef std::vector<std::string> TStringTokens;
typedef std::vector<std::wstring> TWStringTokens;





// Splits the string at all the characters of the second one. The last token is
// always there, even if it is empty.
inline void TokenizeString(const char* szString, TStringTokens& Tokens, const char* szTokens)
{
	LTASSERT(szString, "TokenizeString");
	LTASSERT(szTokens, "TokenizeString");

	if(!szString || !szTokens)
		return;

	uint32 nStringLen = (uint32)strlen(szString);
	uint32 nTokensLen = (uint32)strlen(szTokens);
	if(!nStringLen || !nTokensLen)
		return;

	uint32 nStart = 0;
	for(uint32 nChar = 0; nChar < nStringLen; nChar++)
	{
		for(uint32 nToken = 0; nToken < nTokensLen; nToken++)
		{
			if(szString[nChar] == szTokens[nToken])
			{
				std::string sToken;
				sToken.insert(0, szString + nStart, nChar - nStart);
				Tokens.push_back(sToken);
				nStart = nChar + 1;
				break;
			}
		}
	}

	std::string sToken;
	sToken.insert(0, szString + nStart, nStringLen - nStart);
	Tokens.push_back(sToken);
}




inline void TokenizeString(const wchar_t* wszString, TWStringTokens& Tokens, const wchar_t* wszTokens)
{
	LTASSERT(wszString, "TokenizeString");
	LTASSERT(wszTokens, "TokenizeString");

	if(!wszString || !wszTokens)
		return;

	uint32 nStringLen = (uint32)wcslen(wszString);
	uint32 nTokensLen = (uint32)wcslen(wszTokens);
	if(!nStringLen || !nTokensLen)
		return;

	uint32 nStart = 0;
	for(uint32 nChar = 0; nChar < nStringLen; nChar++)
	{
		for(uint32 nToken = 0; nToken < nTokensLen; nToken++)
		{
			if(wszString[nChar] == wszTokens[nToken])
			{
				std::wstring sToken;
				sToken.insert(0, wszString + nStart, nChar - nStart);
				Tokens.push_back(sToken);
				nStart = nChar + 1;
				break;
			}
		}
	}

	std::wstring sToken;
	sToken.insert(0, wszString + nStart, nStringLen - nStart);
	Tokens.push_back(sToken);
}








//------------------------------------------------------------------
// The same for the strings of MFC
//------------------------------------------------------------------
#ifdef __AFXSTR_H__
inline void TokenizeString(const char* szString, std::vector<CString>& Tokens, const char* szTokens)
{
	LTASSERT(szString, "TokenizeString");
	LTASSERT(szTokens, "TokenizeString");

	if(!szString || !szTokens)
		return;

	uint32 nStringLen = (uint32)strlen(szString);
	uint32 nTokensLen = (uint32)strlen(szTokens);
	if(!nStringLen || !nTokensLen)
		return;

	uint32 nStart = 0;
	for(uint32 nChar = 0; nChar < nStringLen; nChar++)
	{
		for(uint32 nToken = 0; nToken < nTokensLen; nToken++)
		{
			if(szString[nChar] == szTokens[nToken])
			{
				std::string sToken;
				sToken.insert(0, szString + nStart, nChar - nStart);
				Tokens.push_back(sToken.c_str());
				nStart = nChar + 1;
				break;
			}
		}
	}

	std::string sToken;
	sToken.insert(0, szString + nStart, nStringLen - nStart);
	Tokens.push_back(sToken.c_str());
}
#endif

#endif
