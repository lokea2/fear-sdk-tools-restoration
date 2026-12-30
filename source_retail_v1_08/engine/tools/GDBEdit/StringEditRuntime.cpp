//------------------------------------------------------------------
// StringEditRuntime.cpp
//
// Loads StringEditRuntime.dll, which gives the names and texts of the string database. (All names are ours.)
//------------------------------------------------------------------
#include "stdafx.h"
#include "StringEditRuntime.h"

static HMODULE s_hRuntime = NULL;

bool LoadStringEditRuntime(const wchar_t* szPath)
{
	if (s_hRuntime)
	{
		::FreeLibrary(s_hRuntime);
		s_hRuntime = NULL;
	}
	std::wstring sPath;
	const wchar_t* pSlash = wcsrchr(szPath, L'\\');
	if (!pSlash)
		pSlash = wcsrchr(szPath, L'/');
	if (pSlash)
	{
		sPath.assign(szPath, pSlash - szPath + 1);
		sPath += L"StringEditRuntime.dll";
	}
	else
		sPath = L"StringEditRuntime.dll";
	s_hRuntime = ::LoadLibrary(sPath.c_str());
	if (!s_hRuntime)
		return false;
	return true;
}

IStringEditMgr* GetStringEditMgr(const wchar_t* szPath)
{
	typedef IStringEditMgr* (*GetStringEditMgrFn)();
	if (!s_hRuntime)
	{
		if (!LoadStringEditRuntime(szPath))
			return NULL;
	}
	GetStringEditMgrFn pGetMgr = reinterpret_cast<GetStringEditMgrFn>(::GetProcAddress(s_hRuntime, "GetIStringEditMgr"));
	if (!pGetMgr)
		return NULL;
	else
		return pGetMgr();
}
