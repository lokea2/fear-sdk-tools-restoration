// ltassert.cpp - LTAssert::RunAssert forwards to the assert manager of AssertWin32DLL.dll
// (reconstructed from AssetBuilder.exe 0x411490..0x411595, names of the internals are ours)
#include <windows.h>
#include <tchar.h>
#include <stdio.h>
#include <stdarg.h>
#include "ltassert.h"
#include "sys/win/versionutil.h"

#define ASSERTWIN32_DLL				"AssertWin32DLL.dll"

class IAssertWin32Mgr
{
public:
	virtual void	Reserved0() = 0;
	virtual void	SetMuteAsserts(bool bMute) = 0;
	virtual bool	GetMuteAsserts() = 0;
	virtual void	SetGlobalData(void* pData) = 0;
	virtual void	Reserved4() = 0;
	virtual void	RegisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData) = 0;
	virtual void	UnregisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData) = 0;
	virtual int		RunAssert(const char* sAssert, const char* sFilename, int nLine, const char* sFunction,
							  const char* sFmt, va_list* pArgs) = 0;
	virtual void	RegisterUnhandledExceptionHandler(unsigned int nDumpFlags) = 0;
};

typedef IAssertWin32Mgr*	(*TGetAssertWin32MgrFn)();

static bool				s_bTriedLoad = false;
static IAssertWin32Mgr*	s_pAssertMgr = NULL;

static IAssertWin32Mgr* GetAssertMgr()
{
	if(s_pAssertMgr && !GetModuleHandleA(ASSERTWIN32_DLL))
		return NULL;

	if(!s_pAssertMgr && !s_bTriedLoad)
	{
		s_bTriedLoad = true;

		HMODULE hModule = LoadLibraryA(ASSERTWIN32_DLL);
		if(!hModule)
			return NULL;

		if(!CVersionUtil::DoesModuleVersionMatchApplication(CVersionInfo(hModule)))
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

int LTAssert::RunAssert(const char* sAssert, const char* sFilename, int nLine, const char* sFunction, const char* sFmt, ...)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(!pMgr)
		return LT_ASSERT_RESULT_CONTINUE;

	va_list args;
	va_start(args, sFmt);
	return pMgr->RunAssert(sAssert, sFilename, nLine, sFunction, sFmt, &args);
}

void LTAssert::RegisterUnhandledExceptionHandler(unsigned int nDumpFlags)
{
	IAssertWin32Mgr* pMgr = GetAssertMgr();
	if(pMgr)
		pMgr->RegisterUnhandledExceptionHandler(nDumpFlags);
}
