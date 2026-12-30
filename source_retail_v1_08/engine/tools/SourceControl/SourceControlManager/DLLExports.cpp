// DLLExports.cpp
// The exported functions of the DLL
// (the name of the file is ours)
#include "stdafx.h"
#include "COMServer.h"
#include "ClassFactory.h"

STDAPI DllRegisterServer()
{
	if (!g_Module.RegisterServer(true))
		return SELFREG_E_CLASS;

	return g_Module.RegisterTypeLibrary(true) ? S_OK : SELFREG_E_TYPELIB;
}

STDAPI DllUnregisterServer()
{
	if (!g_Module.RegisterServer(false))
		return SELFREG_E_CLASS;

	return g_Module.RegisterTypeLibrary(false) ? S_OK : SELFREG_E_TYPELIB;
}

STDAPI DllCanUnloadNow()
{
	return g_Module.IsLocked() ? S_FALSE : S_OK;
}

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID* ppv)
{
	if (rclsid == CLSID_SourceControlManager)
	{
		IClassFactory* pFactory = new CClassFactory;

		HRESULT hResult = pFactory->QueryInterface(riid, ppv);
		if (FAILED(hResult))
			delete pFactory;

		return hResult;
	}

	return CLASS_E_CLASSNOTAVAILABLE;
}
