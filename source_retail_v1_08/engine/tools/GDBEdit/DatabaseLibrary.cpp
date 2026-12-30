// The library of the game that writes databases. (File and function names are ours.)
#include "stdafx.h"
#include "DatabaseLibrary.h"
#include "projectdirinfo.h"

static HMODULE s_hLibrary = NULL;

IDatabaseCreatorMgr* GetDatabaseCreatorMgr(const CProjectDirInfo& ProjectDir)
{
	if (!s_hLibrary)
	{
		s_hLibrary = ::LoadLibrary(ProjectDir.m_sGameDatabase.c_str());
		if (!s_hLibrary)
			return NULL;
	}
	typedef IDatabaseCreatorMgr* (*GetMgrFn)();
	GetMgrFn pFn = (GetMgrFn)::GetProcAddress(s_hLibrary, "GetIDatabaseCreatorMgr");
	if (!pFn)
		return NULL;
	else
		return pFn();
}

IDatabaseCreatorUnpackedMgr* GetDatabaseCreatorUnpackedMgr(const CProjectDirInfo& ProjectDir)
{
	if (!s_hLibrary)
	{
		s_hLibrary = ::LoadLibrary(ProjectDir.m_sGameDatabase.c_str());
		if (!s_hLibrary)
			return NULL;
	}
	typedef IDatabaseCreatorUnpackedMgr* (*GetMgrFn)();
	GetMgrFn pFn = (GetMgrFn)::GetProcAddress(s_hLibrary, "GetIDatabaseCreatorUnpackedMgr");
	if (pFn == NULL)
		return NULL;
	else
		return pFn();
}
