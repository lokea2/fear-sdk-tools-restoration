// ClassicTabCtrl.cpp: a tab control that is drawn without the visual styles
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ClassicTabCtrl.h"

IMPLEMENT_DYNAMIC(CClassicTabCtrl, CTabCtrl)

BEGIN_MESSAGE_MAP(CClassicTabCtrl, CTabCtrl)
	ON_WM_CREATE()
END_MESSAGE_MAP()

CClassicTabCtrl::CClassicTabCtrl()
{
}

CClassicTabCtrl::~CClassicTabCtrl()
{
}

bool CClassicTabCtrl::DisableTheme()
{
	typedef HRESULT (WINAPI *TSetWindowTheme)(HWND hWnd, LPCWSTR pszSubAppName, LPCWSTR pszSubIdList);

	HMODULE hLib = LoadLibrary("UxTheme.dll");
	if (!hLib)
		return false;

	TSetWindowTheme pfnSetTheme = (TSetWindowTheme)GetProcAddress(hLib, "SetWindowTheme");
	if (!pfnSetTheme)
		return false;

	if (pfnSetTheme(GetSafeHwnd(), L"", L"") != S_OK)
		return false;

	return true;
}

int CClassicTabCtrl::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CTabCtrl::OnCreate(lpCreateStruct) == -1)
		return -1;

	DisableTheme();
	return 0;
}

void CClassicTabCtrl::PreSubclassWindow()
{
	DisableTheme();
	CTabCtrl::PreSubclassWindow();
}
