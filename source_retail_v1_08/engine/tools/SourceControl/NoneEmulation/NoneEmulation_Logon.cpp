// NoneEmulation_Logon.cpp
// There is no server to log on to
#include "stdafx.h"
#include <atlsafe.h>
#include "NoneEmulation.h"

#line 25
STDMETHODIMP CNoneEmulation::BrowseForDatabase(BSTR* pszDatabase)
{
	LTASSERT(pszDatabase, __FUNCTION__);
	if (!pszDatabase)
		return E_INVALIDARG;

	CComBSTR(L"").CopyTo(pszDatabase);
	return S_OK;
}

#line 37
STDMETHODIMP CNoneEmulation::LogOn(BSTR szDatabase, DWORD dwFlags)
{
	LTASSERT(szDatabase, __FUNCTION__);
	if (!szDatabase)
		return E_INVALIDARG;

	return S_OK;
}

#line 47
STDMETHODIMP CNoneEmulation::LogOnEx(SAFEARRAY* pszKey, SAFEARRAY* pszValue)
{
	LTASSERT(pszKey, __FUNCTION__);
	LTASSERT(pszValue, __FUNCTION__);
	if (!pszKey || !pszValue)
		return E_INVALIDARG;

	return S_OK;
}

STDMETHODIMP CNoneEmulation::LogOff()
{
	return S_OK;
}

#line 64
STDMETHODIMP CNoneEmulation::EnumerateLogOnExRequirements(SAFEARRAY** pszKey, SAFEARRAY** pszData, SAFEARRAY** pType)
{
	LTASSERT(pszKey, __FUNCTION__);
	LTASSERT(pszData, __FUNCTION__);
	LTASSERT(pType, __FUNCTION__);
	if (!pszKey || !pszData || !pType)
		return E_INVALIDARG;

	CComSafeArray<BSTR> aTypes;
	CComSafeArray<BSTR> aKeys;
	CComSafeArray<BSTR> aData;

	*pszKey = aKeys.Detach();
	*pszData = aData.Detach();
	*pType = aTypes.Detach();
	return S_OK;
}

#line 84
STDMETHODIMP CNoneEmulation::EnumerateLogOnRequirements(BSTR* pszKey, BSTR* pszData, DWORD* pType)
{
	LTASSERT(pszKey, __FUNCTION__);
	LTASSERT(pszData, __FUNCTION__);
	LTASSERT(pType, __FUNCTION__);

	// (the arguments are used without a test)
	CComBSTR(L"").CopyTo(pszKey);
	CComBSTR(L"").CopyTo(pszData);
	*pType = eControlType_String;
	return S_OK;
}

#line 103
STDMETHODIMP CNoneEmulation::GetLogonUserName(BSTR* pwszUser)
{
	LTASSERT(pwszUser, __FUNCTION__);
	if (!pwszUser)
		return E_INVALIDARG;

	WCHAR wszUser[300];
	DWORD dwSize = 299;
	GetUserNameW(wszUser, &dwSize);

	CComBSTR(wszUser).CopyTo(pwszUser);
	return S_OK;
}
