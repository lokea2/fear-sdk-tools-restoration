// ltassert.cpp - LTAssert::RunAssert forwards to the assert manager of AssertWin32DLL.dll
// (FEAR; reconstructed from WorldPacker.dll 0x100752E0..0x10075473 and winpacker.exe 0x40F220..0x40F4DB,
// names of the internals are ours)
#include "ltbasedefs.h"
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include "ltassert.h"

#define ASSERTWIN32_DLL				"AssertWin32DLL.dll"
#define ASSERTWIN32_MODULE_VERSION	2

class IAssertWin32Mgr
{
public:
	virtual void	Reserved0() = 0;
	virtual void	SetDisplayAssert(LTAssert::eDisplay display) = 0;
	virtual LTAssert::eDisplay	GetDisplayAssert() = 0;
	virtual void	SetGlobalData(void* pData) = 0;
	virtual void	Reserved4() = 0;
	virtual void	RegisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData) = 0;
	virtual void	UnregisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData) = 0;
	virtual int		RunAssert(const char* sAssert, const char* sFilename, int nLine, const char* sFunction,
							  bool bShowAssert, const char* sFmt, va_list* pArgs) = 0;
	virtual void	RegisterUnhandledExceptionHandler(unsigned int nDumpFlags, const char* pszEmail) = 0;
	virtual void	SetDefaultUnhandledExceptionComment(const char* pszComment) = 0;
};

typedef int					(*TGetModuleVersionFn)();
typedef IAssertWin32Mgr*	(*TGetAssertWin32MgrFn)();

int ReportVersionMismatch(HMODULE hModule, int nExpectedVersion, int nModuleVersion)
{
	char szExeFile[MAX_PATH];
	char szModuleFile[MAX_PATH];
	char szMessage[512];

	GetModuleFileNameA(GetModuleHandleA(NULL), szExeFile, MAX_PATH);
	GetModuleFileNameA(hModule, szModuleFile, MAX_PATH);

	_snprintf(szMessage, sizeof(szMessage),
		"There is a version mismatch between the following two modules. Please synchronize to source control to get the latest files.\n\n"
		"File:   \t%s\nVersion:\t%d\n\nFile:   \t%s\nVersion:\t%d",
		szExeFile, nExpectedVersion, szModuleFile, nModuleVersion);

	return MessageBoxA(NULL, szMessage, "DLL Version Mismatch", MB_ICONERROR);
}

//determines if the module has the version that this one was made for
bool CheckModuleVersion(HMODULE hModule, int nExpectedVersion, bool bSilent)
{
	TGetModuleVersionFn pfnGetModuleVersion = (TGetModuleVersionFn)GetProcAddress(hModule, "GetModuleVersion");
	if(!pfnGetModuleVersion)
	{
		if(!bSilent)
			ReportVersionMismatch(hModule, nExpectedVersion, -1);
		return false;
	}

	int nVersion = pfnGetModuleVersion();
	if(nVersion != nExpectedVersion)
	{
		if(!bSilent)
			ReportVersionMismatch(hModule, nExpectedVersion, nVersion);
		return false;
	}

	return true;
}

inline IAssertWin32Mgr* GetAssertMgr()
{
	static bool				s_bTriedLoad = false;
	static IAssertWin32Mgr*	s_pAssertMgr = NULL;

	if(s_pAssertMgr && !GetModuleHandleA(ASSERTWIN32_DLL))
		return NULL;

	if(!s_pAssertMgr && !s_bTriedLoad)
	{
		s_bTriedLoad = true;

		HMODULE hModule = LoadLibraryA(ASSERTWIN32_DLL);
		if(!hModule)
			return NULL;

		if(!CheckModuleVersion(hModule, ASSERTWIN32_MODULE_VERSION, false))
		{
			FreeLibrary(hModule);
			return NULL;
		}

		TGetAssertWin32MgrFn pfnGetMgr = (TGetAssertWin32MgrFn)GetProcAddress(hModule, "GetAssertWin32Mgr");
		if(!pfnGetMgr || ((s_pAssertMgr = pfnGetMgr()) == NULL))
		{
			FreeLibrary(hModule);
			return NULL;
		}
	}

	return s_pAssertMgr;
}

int LTAssert::RunAssert(const char* sAssert, const char* sFilename, int nLine, const char* sFunction, bool bShowAssert, const char* sFmt, ...)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(!pMgr)
		return LT_ASSERT_RESULT_CONTINUE;

	va_list args;
	va_start(args, sFmt);
	return pMgr->RunAssert(sAssert, sFilename, nLine, sFunction, bShowAssert, sFmt, &args);
}

void LTAssert::SetDisplayAssert(eDisplay display)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(pMgr)
		pMgr->SetDisplayAssert(display);
}

LTAssert::eDisplay LTAssert::GetDisplayAssert()
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(!pMgr)
		return eDisplay_Default;

	return pMgr->GetDisplayAssert();
}

void LTAssert::SetGlobalData(void* pData)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(pMgr)
		pMgr->SetGlobalData(pData);
}

void LTAssert::RegisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(pMgr)
		pMgr->RegisterCallback(pfnCallback, pUserData);
}

void LTAssert::UnregisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(pMgr)
		pMgr->UnregisterCallback(pfnCallback, pUserData);
}

void LTAssert::RegisterUnhandledExceptionHandler(unsigned int nDumpFlags, const char* pszEmail)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(pMgr)
		pMgr->RegisterUnhandledExceptionHandler(nDumpFlags, pszEmail);
}

void LTAssert::SetDefaultUnhandledExceptionComment(const char* pszComment)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(pMgr)
		pMgr->SetDefaultUnhandledExceptionComment(pszComment);
}
