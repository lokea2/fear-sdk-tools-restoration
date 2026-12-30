//------------------------------------------------------------------
// ThemeMgr.cpp
//
// Access to the visual styles of Windows XP
//------------------------------------------------------------------
#include "bdefs.h"
#include "thememgr.h"

#define THEME_LIBRARY		_T("uxtheme.dll")

bool CThemeMgr::IsAppThemed()
{
	HMODULE hLibrary = LoadLibrary(THEME_LIBRARY);
	if(!hLibrary)
		return false;

	bool bResult = false;

	typedef BOOL (WINAPI *TIsAppThemedFn)();
	TIsAppThemedFn pFn = (TIsAppThemedFn)GetProcAddress(hLibrary, "IsAppThemed");
	if(pFn)
		bResult = (pFn() == TRUE);

	FreeLibrary(hLibrary);
	return bResult;
}




HRESULT CThemeMgr::SetWindowTheme(CWnd* pWnd, LPCWSTR pszSubAppName, LPCWSTR pszSubIdList)
{
	if(!pWnd)
	{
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

bool CThemeMgr::EnableThemeDialogTexture(CWnd* pWnd, DWORD dwFlags)
{
	HMODULE hLibrary = LoadLibrary(THEME_LIBRARY);
	if(!hLibrary)
		return false;

	bool bResult = false;

	typedef HRESULT (WINAPI *TEnableThemeDialogTextureFn)(HWND, DWORD);
	TEnableThemeDialogTextureFn pFn = (TEnableThemeDialogTextureFn)GetProcAddress(hLibrary, "EnableThemeDialogTexture");
	if(pFn)
		bResult = SUCCEEDED(pFn(pWnd->GetSafeHwnd(), dwFlags));

	FreeLibrary(hLibrary);
	return bResult;
}




















bool CThemeMgr::DrawThemeBackground(CDC* pDC, LPCWSTR pszClassList, int nPartID, int nStateID, RECT rcPart, RECT rcClip)
{
	if(!pDC)
	{
		LTASSERT(pDC, "Invalid CDC pointer");
		return false;
	}

	HMODULE hLibrary = LoadLibrary(THEME_LIBRARY);
	if(!hLibrary)
		return false;

	typedef HRESULT (WINAPI *TDrawThemeBackgroundFn)(HANDLE, HDC, int, int, const RECT*, const RECT*);
	typedef HANDLE (WINAPI *TOpenThemeDataFn)(HWND, LPCWSTR);
	typedef HRESULT (WINAPI *TCloseThemeDataFn)(HANDLE);
	TDrawThemeBackgroundFn pDrawFn = (TDrawThemeBackgroundFn)GetProcAddress(hLibrary, "DrawThemeBackground");
	TOpenThemeDataFn pOpenFn = (TOpenThemeDataFn)GetProcAddress(hLibrary, "OpenThemeData");
	TCloseThemeDataFn pCloseFn = (TCloseThemeDataFn)GetProcAddress(hLibrary, "CloseThemeData");
	if(pDrawFn && pOpenFn && pCloseFn)
	{
		HANDLE hTheme = pOpenFn(GetDesktopWindow(), pszClassList);
		if(!hTheme)
		{
			FreeLibrary(hLibrary);
			return false;
		}
		bool bResult = SUCCEEDED(pDrawFn(hTheme, pDC->GetSafeHdc(), nPartID, nStateID, &rcPart, &rcClip));
		pCloseFn(hTheme);
		FreeLibrary(hLibrary);
		return bResult;
	}

	FreeLibrary(hLibrary);
	return false;
}
