//------------------------------------------------------------------
// ThemeMgr.h
//
// Access to the visual styles of Windows XP (the editor has its own, older copy of the shared file)
//------------------------------------------------------------------
#ifndef __THEMEMGR_H__
#define __THEMEMGR_H__

class CThemeMgr
{
public:
	static HRESULT	SetWindowTheme(CWnd* pWnd, LPCWSTR pszSubAppName, LPCWSTR pszSubIdList);

	//draws the window in the old way
	static HRESULT	DisableTheme(CWnd* pWnd)		{ return SetWindowTheme(pWnd, L"", L""); }
};

#endif
