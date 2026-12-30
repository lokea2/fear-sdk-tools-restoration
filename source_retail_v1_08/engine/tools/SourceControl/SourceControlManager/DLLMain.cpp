// DLLMain.cpp
// The module object and the entry point of the DLL
// (the name of the file is ours)
#include "stdafx.h"
#include "COMServer.h"

CCOMModule g_Module;

BOOL APIENTRY DllMain(HINSTANCE hInstance, DWORD dwReason, LPVOID lpReserved)
{
	switch (dwReason)
	{
		case DLL_PROCESS_ATTACH:
		{
			g_Module.SetInstance(hInstance);
			DisableThreadLibraryCalls(hInstance);
			break;
		}
	}

	return TRUE;
}
