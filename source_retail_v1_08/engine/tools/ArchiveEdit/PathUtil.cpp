//------------------------------------------------------------------
// PathUtil.cpp
//
// Paths
//------------------------------------------------------------------
#include "stdafx.h"
#include "PathUtil.h"
#include "ltstrutils.h"

// removes a ".." and the folder before it
static bool RemoveParent(std::vector<std::wstring>& Folders, int& nFolder)
{
	if(LTStrIEquals(Folders[nFolder].c_str(), L".."))
	{
		Folders.erase(Folders.begin() + nFolder--);
		if(nFolder >= 0)
		{
			RemoveParent(Folders, nFolder);
			if(nFolder >= 0)
				Folders.erase(Folders.begin() + nFolder--);
		}
		return true;
	}
	return false;
}

bool NormalizePath(const wchar_t* pszPath, std::wstring& sResult)
{
	std::wstring sSeparator(L"/");
	if(wcschr(pszPath, L'\\'))
		sSeparator = L"\\";

	wchar_t szDrive[4];
	wchar_t szDir[1024];
	wchar_t szName[256];
	wchar_t szExt[256];
	_wsplitpath(pszPath, szDrive, szDir, szName, szExt);

	std::vector<std::wstring> Folders;

	wchar_t szDelimiters[] = L"\\/";
	wchar_t* pszFolder = wcstok(szDir, szDelimiters);
	while(pszFolder)
	{
		Folders.push_back(pszFolder);
		pszFolder = wcstok(NULL, szDelimiters);
	}

	int nFolder = (int)Folders.size() - 1;
	while(nFolder >= 0)
	{
		if(LTStrIEquals(Folders[nFolder].c_str(), L"."))
			Folders.erase(Folders.begin() + nFolder--);
		else if(!RemoveParent(Folders, nFolder))
			--nFolder;
	}

	sResult = szDrive;
	sResult += sSeparator;
	for(uint32 i = 0; i < Folders.size(); ++i)
	{
		sResult += Folders[i];
		sResult += sSeparator;
	}
	sResult += szName;
	sResult += szExt;
	return true;
}
