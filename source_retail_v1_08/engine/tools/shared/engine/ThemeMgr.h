//------------------------------------------------------------------
// ThemeMgr.h
//
// Access to the visual styles of Windows XP. The library is loaded when it is needed, so the tools still work on
// the older systems.
//------------------------------------------------------------------
#ifndef __THEMEMGR_H__
#define __THEMEMGR_H__

class CThemeMgr
{
public:

	//sees if the application uses the visual styles
	static bool		IsAppThemed();

	static HRESULT	SetWindowTheme(CWnd* pWnd, LPCWSTR pszSubAppName, LPCWSTR pszSubIdList);

	//draws the window in the old way
	static HRESULT	DisableTheme(CWnd* pWnd)		{ return SetWindowTheme(pWnd, L"", L""); }

	//gives a dialog the background of a tab
	static bool		EnableThemeDialogTexture(CWnd* pWnd, DWORD dwFlags);

	static bool		DrawThemeBackground(CDC* pDC, LPCWSTR pszClassList, int nPartID, int nStateID, RECT rcPart, RECT rcClip);
};

#endif
