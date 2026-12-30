// SourceControlManager.cpp
#include "stdafx.h"
#include <atlsafe.h>
#include "SourceControlManager.h"

// The registry key with a subkey for every source control module; its default value is the module to use
#define SOURCE_CONTROL_KEY L"SOFTWARE\\Monolith Productions\\Source Control"

// The structure GUID in the type library
static const GUID GUID_RecordGUID = { 0xacb78160, 0x82ad, 0x4135, { 0xb2, 0x4f, 0xa2, 0x36, 0x81, 0xb2, 0xd4, 0xba } };

CSourceControlManager::CSourceControlManager()
{
}

CSourceControlManager::~CSourceControlManager()
{
}

#line 43
STDMETHODIMP CSourceControlManager::EnumerateProviders(SAFEARRAY** pszDescription, SAFEARRAY** ppGUID)
{
	LTASSERT(pszDescription, __FUNCTION__);
	LTASSERT(ppGUID, __FUNCTION__);

	if (!pszDescription || !ppGUID)
		return E_INVALIDARG;

	FILETIME Time;
	std::vector<GUID> aGUIDs;
	CComSafeArray<BSTR> aDescriptions;

	HKEY hKey = NULL;
	if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, SOURCE_CONTROL_KEY, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hKey, NULL) == ERROR_SUCCESS)
	{
		WCHAR wszName[300];
		DWORD i = 0;
		DWORD dwSize = 300;

		for (; RegEnumKeyExW(hKey, i, wszName, &dwSize, NULL, NULL, NULL, &Time) == ERROR_SUCCESS; i++, dwSize = 300)
		{
			GUID ProviderID = { 0 };
			if (FAILED(CLSIDFromString(CComBSTR(wszName), &ProviderID)))
				continue;

			aGUIDs.push_back(ProviderID);

			LONG nResult;
			HKEY hProviderKey = NULL;
			nResult = RegCreateKeyExW(hKey, wszName, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hProviderKey, NULL);
			if (nResult == ERROR_SUCCESS)
			{
				dwSize = 300;
				nResult = RegQueryValueExW(hProviderKey, L"Description", NULL, NULL, (LPBYTE)wszName, &dwSize);
				if (nResult == ERROR_SUCCESS)
					aDescriptions.Add(CComBSTR(wszName));

				RegCloseKey(hProviderKey);
				hProviderKey = NULL;
			}

			if (nResult != ERROR_SUCCESS)
				aDescriptions.Add(CComBSTR(L"[Unknown Provider]"));
		}

		RegCloseKey(hKey);
		hKey = NULL;
	}

	*pszDescription = aDescriptions.Detach();
	return CreateRecordArray(LIBID_MPFSourceControl, GUID_RecordGUID, aGUIDs, ppGUID);
}

#line 105
STDMETHODIMP CSourceControlManager::CreateProvider(GUID guidProvider, ISourceControlProvider** ppProvider)
{
	LTASSERT(ppProvider, __FUNCTION__);
	if (!ppProvider)
		return E_INVALIDARG;

	IClassFactory* pFactory = NULL;
	HRESULT hResult = CoGetClassObject(guidProvider, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, NULL, IID_IClassFactory, (void**)&pFactory);
	if (FAILED(hResult))
		return hResult;

	hResult = pFactory->CreateInstance(NULL, IID_ISourceControlProvider, (void**)ppProvider);
	if (FAILED(hResult))
	{
		pFactory->Release();
		return hResult;
	}

	pFactory->Release();
	return S_OK;
}

#line 131
STDMETHODIMP CSourceControlManager::GetDefaultProvider(GUID* pguidProvider)
{
	LTASSERT(pguidProvider, __FUNCTION__);
	if (!pguidProvider)
		return E_INVALIDARG;

	HKEY hKey = NULL;
	if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, SOURCE_CONTROL_KEY, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hKey, NULL) == ERROR_SUCCESS)
	{
		WCHAR wszProvider[300];
		DWORD dwSize = 300;
		LONG nResult = RegQueryValueExW(hKey, NULL, NULL, NULL, (LPBYTE)wszProvider, &dwSize);

		RegCloseKey(hKey);
		hKey = NULL;

		*pguidProvider = GUID_NULL;

		if (nResult == ERROR_SUCCESS)
		{
			if (FAILED(CLSIDFromString(CComBSTR(wszProvider), pguidProvider)))
				*pguidProvider = GUID_NULL;
		}

		return S_OK;
	}

	return E_UNEXPECTED;
}
