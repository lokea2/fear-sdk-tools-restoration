// The DLL itself. (Only the names of the two exported functions are the authors'.)
#include "stdafx.h"
#include "AssertDlg.h"

class CAssertWin32App : public CWinApp
{
public:
	CAssertWin32App();
	virtual BOOL InitInstance();
	DECLARE_MESSAGE_MAP()
};

extern "C" __declspec(dllexport) int GetModuleVersion()
{
	return 2;
}

BEGIN_MESSAGE_MAP(CAssertWin32App, CWinApp)
END_MESSAGE_MAP()

CAssertWin32App::CAssertWin32App()
{
}

CAssertWin32App theApp;

HINSTANCE g_hInstance;

BOOL CAssertWin32App::InitInstance()
{
	CWinApp::InitInstance();
	if (!AfxSocketInit())
		return FALSE;
	g_hInstance = AfxGetInstanceHandle();
	return TRUE;
}
