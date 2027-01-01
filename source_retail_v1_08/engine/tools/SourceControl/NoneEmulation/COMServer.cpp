// COMServer.cpp
// The module object of a source control DLL: registration, file name, use count
// (the names are ours)
#include "stdafx.h"
#include <statreg.h>
#include "COMServer.h"

CCOMModule::CCOMModule()
	: m_hInstance(NULL),
	  m_nLocks(0)
{
}

void CCOMModule::Lock()
{
	InterlockedIncrement(&m_nLocks);
}

void CCOMModule::Unlock()
{
	InterlockedDecrement(&m_nLocks);
}

bool CCOMModule::GetFileName(std::wstring& sFileName) const
{
	if (!m_hInstance)
		return false;

	char szFileName[401] = "";
	GetModuleFileName(m_hInstance, szFileName, 400);
	sFileName = MPA2WEX<400>(szFileName);
	return true;
}

// Writes the registry script of the resources into the registry or takes it out again
bool CCOMModule::RegisterServer(bool bRegister)
{
	std::wstring sFileName;
	if (!GetFileName(sFileName))
		return false;

	CRegObject Registrar;
	Registrar.AddReplacement(L"Module", sFileName.c_str());

	// (the result is not looked at)
	if (bRegister)
		Registrar.ResourceRegister(sFileName.c_str(), IDR_REGISTRY, L"REGISTRY");
	else
		Registrar.ResourceUnregister(sFileName.c_str(), IDR_REGISTRY, L"REGISTRY");

	return true;
}

bool CCOMModule::RegisterTypeLibrary(bool bRegister)
{
	if (bRegister)
	{
		std::wstring sFileName;
		if (!GetFileName(sFileName))
			return false;

		CComPtr<ITypeLib> pTypeLib;
		HRESULT hResult = LoadTypeLib(sFileName.c_str(), &pTypeLib);
		if (FAILED(hResult))
			return false;

		hResult = RegisterTypeLib(pTypeLib, (OLECHAR*)sFileName.c_str(), NULL);
		if (FAILED(hResult))
			return false;
	}
	else
	{
		if (FAILED(UnRegisterTypeLib(LIBID_MODULE, 1, 0, 0, SYS_WIN32)))
			return false;
	}

	return true;
}
