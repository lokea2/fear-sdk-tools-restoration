//------------------------------------------------------------------
// ThemeMgr.cpp
//
// Access to the visual styles of Windows XP
//------------------------------------------------------------------
#include "stdafx.h"
#include "ThemeMgr.h"

#define THEME_LIBRARY		_T("uxtheme.dll")

HRESULT CThemeMgr::SetWindowTheme(CWnd* pWnd, LPCWSTR pszSubAppName, LPCWSTR pszSubIdList)
{
	if(!pWnd)
	{
#line 29
		LTASSERT(pWnd, "CThemeMgr::SetWindowTheme");
		return E_INVALIDARG;
	}

	HMODULE hLibrary = LoadLibrary(THEME_LIBRARY);
	if(!hLibrary)
		return S_FALSE;

	HRESULT hResult = S_FALSE;

	typedef HRESULT (WINAPI *TSetWindowThemeFn)(HWND, LPCWSTR, LPCWSTR);
	TSetWindowThemeFn pFn = (TSetWindowThemeFn)GetProcAddress(hLibrary, "SetWindowTheme");
	if(pFn)
		hResult = pFn(pWnd->GetSafeHwnd(), pszSubAppName, pszSubIdList);

	FreeLibrary(hLibrary);
	return hResult;
}
