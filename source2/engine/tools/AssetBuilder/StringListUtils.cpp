#include "stdafx.h"
#include "StringListUtils.h"
#include <ctype.h>

// Finds the range of the next element, without the white space around it
static bool FindNextElement(const char* pszList, uint32& nPos, uint32& nStart, uint32& nEnd)
{
	nStart = nPos;
	nEnd = nPos;

	bool bFound = false;
	for(; pszList[nPos]; nPos++)
	{
		if(isspace(pszList[nPos]))
			continue;

		if(pszList[nPos] == ';')
		{
			nPos++;
			return true;
		}

		nEnd = nPos + 1;
		if(!bFound)
		{
			nStart = nPos;
			bFound = true;
		}
	}
	return bFound;
}

bool GetNextListElement(const char* pszList, uint32& nPos, char* pszElement, uint32 nElementLen)
{
	uint32 nStart, nEnd;
	if(!FindNextElement(pszList, nPos, nStart, nEnd))
		return false;

	LTSubStrCpy(pszElement, pszList + nStart, nElementLen, nEnd - nStart);
	return true;
}

bool IsInList(const char* pszElement, const char* pszList)
{
	uint32 nPos = 0;
	uint32 nElementLen = LTStrLen(pszElement);

	uint32 nStart, nEnd;
	while(FindNextElement(pszList, nPos, nStart, nEnd))
	{
		if((nEnd - nStart == nElementLen) && LTSubStrIEquals(pszList + nStart, pszElement, nElementLen))
			return true;
	}
	return false;
}
