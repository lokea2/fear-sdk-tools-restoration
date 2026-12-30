#ifndef __ASSERTWIN32MGR_H__
#define __ASSERTWIN32MGR_H__

#include "IAssertWin32Mgr.h"

class CAssertWin32Mgr : public IAssertWin32Mgr
{
public:
	CAssertWin32Mgr();

	virtual void				SetDisplayAssert(LTAssert::eDisplay display);
	virtual LTAssert::eDisplay	GetDisplayAssert();
	virtual void				SetGlobalData(void* pData);
	virtual void*				GetGlobalData();
	virtual void				RegisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData);
	virtual void				UnregisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData);
	virtual int					RunAssert(const char* sAssert, const char* sFilename, int nLine, const char* sFunction,
									bool bShowAssert, const char* sFmt, va_list* pArgs);
	virtual void				RegisterUnhandledExceptionHandler(unsigned int nDumpFlags, const char* pszEmail);
	virtual void				SetDefaultUnhandledExceptionComment(const char* pszComment);

private:
	LTAssert::eDisplay	m_Display;
	PFNASSERTCALLBACK	m_pfnCallback;
	void*				m_pUserData;
};

#endif
