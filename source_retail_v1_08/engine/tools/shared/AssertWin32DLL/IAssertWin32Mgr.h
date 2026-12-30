// The assertion manager as the programs see it: ltassert.cpp gets it with GetAssertWin32Mgr.
// (The names of the methods come from LTAssert, those of the file and of the comment methods are ours.)
#ifndef __IASSERTWIN32MGR_H__
#define __IASSERTWIN32MGR_H__

#include <windows.h>
#include <stdarg.h>
#include "ltassert.h"

class IAssertWin32Mgr
{
public:
	virtual ~IAssertWin32Mgr() {}

	virtual void				SetDisplayAssert(LTAssert::eDisplay display) = 0;
	virtual LTAssert::eDisplay	GetDisplayAssert() = 0;
	virtual void				SetGlobalData(void* pData) = 0;		// the window of the program
	virtual void*				GetGlobalData() = 0;
	virtual void				RegisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData) = 0;
	virtual void				UnregisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData) = 0;
	virtual int					RunAssert(const char* sAssert, const char* sFilename, int nLine, const char* sFunction,
									bool bShowAssert, const char* sFmt, va_list* pArgs) = 0;
	virtual void				RegisterUnhandledExceptionHandler(unsigned int nDumpFlags, const char* pszEmail) = 0;
	virtual void				SetDefaultUnhandledExceptionComment(const char* pszComment) = 0;
};

#endif
