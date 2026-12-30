#include "bdefs.h"
#include "genltstreams.h"

LTRESULT CGenLTInStream::ReadString(char* pStr, uint32 maxBytes)
{
	uint16 len;
	*this >> len;

	// Discard bytes when the output buffer is unavailable or full.
	if (maxBytes == 0)
	{
		char discard;
		for (uint32 i = 0; i < len; ++i)
			*this >> discard;
		return LT_OK;
	}

	const uint32 maxChars = maxBytes - 1;
	LTRESULT result;
	if (len > maxChars)
	{
		char* const pDest = pStr;
		result = Read(pDest, maxChars);
		pDest[maxChars] = 0;
		len -= (uint16)maxChars;
		char discard;
		while (len--)
			*this >> discard;
	}
	else
	{
		char* const pDest = pStr;
		result = Read(pDest, len);
		pDest[len] = 0;
	}
	return result;
}

LTRESULT CGenLTOutStream::WriteString(const char* pStr)
{
	if (pStr)
	{
		uint16 len = (uint16)strlen(pStr);
		*this << len;
		return Write(pStr, len);
	}
	*this << (uint16)0;
	return LT_OK;
}
