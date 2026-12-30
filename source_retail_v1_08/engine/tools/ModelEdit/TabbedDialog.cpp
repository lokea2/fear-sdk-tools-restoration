// TabbedDialog.cpp: base of the dialogs that are shown as a page in a tab control
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "TabbedDialog.h"
#include <uxtheme.h>

IMPLEMENT_DYNAMIC(CTabbedDialog, CDialog)

CTabbedDialog::CTabbedDialog(UINT nIDTemplate, CWnd* pParent /*=NULL*/)
	: CDialog(nIDTemplate, pParent)
{
}

CTabbedDialog::CTabbedDialog(LPCTSTR lpszTemplateName, CWnd* pParent /*=NULL*/)
	: CDialog(lpszTemplateName, pParent)
{
}

CTabbedDialog::~CTabbedDialog()
{
}

BEGIN_MESSAGE_MAP(CTabbedDialog, CDialog)
END_MESSAGE_MAP()

BOOL CTabbedDialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	return TRUE;
}

void CTabbedDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

bool CTabbedDialog::EnableTabTexture()
{
	typedef HRESULT (WINAPI *TEnableThemeDialogTexture)(HWND hWnd, DWORD dwFlags);

	HMODULE hLib = LoadLibrary("UxTheme.dll");
	if (!hLib)
		return false;

	TEnableThemeDialogTexture pfnEnable = (TEnableThemeDialogTexture)GetProcAddress(hLib, "EnableThemeDialogTexture");
	if (!pfnEnable)
		return false;

	if (pfnEnable(GetSafeHwnd(), ETDT_ENABLETAB) != S_OK)
		return false;

	return true;
}
