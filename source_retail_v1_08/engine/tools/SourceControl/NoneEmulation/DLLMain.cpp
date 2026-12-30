// DLLMain.cpp
// The module object and the application object of the DLL
// (the names are ours)
#include "stdafx.h"
#include "COMServer.h"

class CNoneEmulationApp : public CWinApp
{
public:

	virtual BOOL	InitInstance();

	DECLARE_MESSAGE_MAP()
};

CCOMModule g_Module;

BEGIN_MESSAGE_MAP(CNoneEmulationApp, CWinApp)
END_MESSAGE_MAP()

CNoneEmulationApp theApp;

BOOL CNoneEmulationApp::InitInstance()
{
	CWinApp::InitInstance();

	g_Module.SetInstance(AfxGetInstanceHandle());
	return TRUE;
}
