#include "bdefs.h"
#include "IncludeResolver.h"
#include "ltstrutils.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>

static void RemoveStringPortion(char* pszFilename, uint32 nStartAt, uint32 nToRemove)
{
	LTASSERT(strlen(pszFilename) >= nStartAt + nToRemove, "Invalid parames to RemoveStringPortion");

	char* pszOut = pszFilename + nStartAt;
	while ((*pszOut = pszOut[nToRemove]) != '\0')
		++pszOut;
}

static void SimplifyPath(char* pszFilename)
{
	uint32 nPos = 0;
	if (!pszFilename[nPos])
		return;

	do
	{
		const char* pszPortion = pszFilename + nPos;
		if (strncmp(pszPortion, ".\\", 2) == 0 &&
			(nPos == 0 || pszFilename[nPos - 1] == '\\'))
		{
			RemoveStringPortion(pszFilename, nPos, 2);
			continue;
		}

		if (strncmp(pszPortion, "..\\", 3) == 0 &&
			(nPos == 0 || pszFilename[nPos - 1] == '\\'))
		{
			if (nPos < 2)
			{
				RemoveStringPortion(pszFilename, 0, nPos + 3);
				nPos = 0;
				continue;
			}

			uint32 nEnd = nPos + 2;
			nPos -= 2;
			while (pszFilename[nPos] != '\\' && nPos)
				--nPos;
			RemoveStringPortion(pszFilename, nPos, nEnd - nPos);
			continue;
		}

		++nPos;
	} while (pszFilename[nPos]);
}

void ExtractPath(const char* pszFilename, char* pszOutPath, uint32 nOutLen)
{
	uint32 nLastSlash = 0;
	for (uint32 nPos = 0; pszFilename[nPos] && nPos <= nOutLen; ++nPos)
	{
		char ch = pszFilename[nPos];
		pszOutPath[nPos] = ch;
		if (ch == '\\' || ch == '/')
			nLastSlash = nPos;
	}
	pszOutPath[nLastSlash] = '\0';
	LTStrCat(pszOutPath, "\\", nOutLen);
}

void ResolvePath(const char* pszBasePath, const char* pszRelPath, char* pszOutPath, uint32 nOutLen)
{
	while (*pszRelPath == '\\' || *pszRelPath == '/')
		++pszRelPath;

	LTStrCpy(pszOutPath, pszBasePath, nOutLen);
	LTStrCat(pszOutPath, pszRelPath, nOutLen);

	for (char* pszCur = pszOutPath; *pszCur; ++pszCur)
	{
		if (*pszCur == '/')
			*pszCur = '\\';
	}
	SimplifyPath(pszOutPath);
}

CIncludeResolver::~CIncludeResolver()
{
}

void CIncludeResolver::PushPath(const char* pszFilename)
{
	char szPath[MAX_PATH + 1];
	ExtractPath(pszFilename, szPath, LTARRAYSIZE(szPath));
	m_PathStack.resize(m_PathStack.size() + 1);
	m_PathStack[m_PathStack.size() - 1] = szPath;
}

void CIncludeResolver::PopPath()
{
#line 215
	LTASSERT(!m_PathStack.empty(), "Error: Tried to pop an empty stack");
	m_PathStack.resize(m_PathStack.size() - 1);
}

const char* CIncludeResolver::GetCurrentPath() const
{

	LTASSERT(!m_PathStack.empty(), "Error: Accessed an empty path stack");
	return m_PathStack[m_PathStack.size() - 1].c_str();
}

CIncludeResolver::CIncludeResolver(const char* pszFilename)
{
	m_PathStack.reserve(16);
	PushPath(pszFilename);
}

long __stdcall CIncludeResolver::Open(D3DXINCLUDE_TYPE, const char* pszFilename,
	const void*, const void** ppData, unsigned int* pBytes)
{
	if (!pszFilename || !ppData || !pBytes)
		return E_INVALIDARG;

	char szFilename[MAX_PATH + 1];
	ResolvePath(GetCurrentPath(), pszFilename, szFilename, LTARRAYSIZE(szFilename));

	FILE* pFile = fopen(szFilename, "rb");
	if (!pFile)
		return E_INVALIDARG;

	fseek(pFile, 0, SEEK_END);
	unsigned int nBytes = ftell(pFile);
	char* pData = new char[nBytes];
	if (!pData)
	{
		fclose(pFile);
		return E_OUTOFMEMORY;
	}

	fseek(pFile, 0, SEEK_SET);
	fread(pData, nBytes, 1, pFile);
	fclose(pFile);
	*ppData = pData;
	*pBytes = nBytes;
	PushPath(szFilename);
	return S_OK;
}

long __stdcall CIncludeResolver::Close(const void* pData)
{
	PopPath();
	delete[] static_cast<const char*>(pData);
	return S_OK;
}
