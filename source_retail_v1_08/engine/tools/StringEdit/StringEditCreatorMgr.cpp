//------------------------------------------------------------------
// StringEditCreatorMgr.cpp
//
// Access to StringEditPacker.dll. (File and function names reconstructed.)
//------------------------------------------------------------------
#include "stdafx.h"
#include "bdefs.h"
#include "MFCUtil.h"
#include "resource.h"
#include "StringEditCreatorMgr.h"

static HMODULE g_hPacker = NULL;

typedef IStringEditCreatorMgr* (*TGetCreatorMgrFn)();

static bool LoadPacker()
{
	if(g_hPacker)
	{
		FreeLibrary(g_hPacker);
		g_hPacker = NULL;
	}

	wchar_t szFile[1024];
	wchar_t szDrive[_MAX_DRIVE + 1];
	wchar_t szDir[1024];
	GetModuleFileName(AfxGetInstanceHandle(), szFile, LTARRAYSIZE(szFile));
	_wsplitpath(szFile, szDrive, szDir, NULL, NULL);
	_wmakepath(szFile, szDrive, szDir, L"StringEditPacker.dll", NULL);

	g_hPacker = LoadLibrary(szFile);
	if(!g_hPacker)
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 154, 155, szFile);
		return false;
	}

	return true;
}

IStringEditCreatorMgr* LoadStringEditCreatorMgr()
{
	if(!g_hPacker && !LoadPacker())
		return NULL;

	TGetCreatorMgrFn pfnGetCreatorMgr = (TGetCreatorMgrFn)GetProcAddress(g_hPacker, "GetIStringEditCreatorMgr");
	if(!pfnGetCreatorMgr)
		return NULL;
	else
		return pfnGetCreatorMgr();
}
