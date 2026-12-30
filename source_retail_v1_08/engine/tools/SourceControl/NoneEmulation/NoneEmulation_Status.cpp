// NoneEmulation_Status.cpp
// What the read-only attribute of a file says about it
#include "stdafx.h"
#include <atlsafe.h>
#include "NoneEmulation.h"

#line 20
STDMETHODIMP CNoneEmulation::GetFileStatus(BSTR wszServerFile, DWORD* pdwStatusFlags)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	LTASSERT(pdwStatusFlags, __FUNCTION__);
	if (!wszServerFile || !pdwStatusFlags)
		return E_INVALIDARG;

	DWORD dwAttributes = GetFileAttributes(MPW2A(wszServerFile));
	if (dwAttributes == INVALID_FILE_ATTRIBUTES)
		return E_INVALIDARG;

	*pdwStatusFlags = eStatusFlags_NotManaged;
	if (!(dwAttributes & FILE_ATTRIBUTE_READONLY))
		*pdwStatusFlags = eStatusFlags_CheckedOut;

	return S_OK;
}

#line 40
STDMETHODIMP CNoneEmulation::ExistsLocalOnServer(BSTR wszLocalFile, VARIANT_BOOL* pbExists)
{
	LTASSERT(wszLocalFile, "CNoneEmulation::ExistsOnServer");
	LTASSERT(pbExists, "CNoneEmulation::ExistsOnServer");
	if (!wszLocalFile || !pbExists)
		return E_INVALIDARG;

	if (GetFileAttributes(MPW2A(wszLocalFile)) == INVALID_FILE_ATTRIBUTES)
		*pbExists = VARIANT_FALSE;
	else
		*pbExists = VARIANT_TRUE;
	return S_OK;
}

#line 56
STDMETHODIMP CNoneEmulation::ExistsServerOnLocal(BSTR wszServerFile, VARIANT_BOOL* pbExists)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	LTASSERT(pbExists, __FUNCTION__);
	if (!wszServerFile || !pbExists)
		return E_INVALIDARG;

	*pbExists = VARIANT_TRUE;
	return S_OK;
}

#line 69
STDMETHODIMP CNoneEmulation::FileCheckedOut(BSTR wszLocalFile, VARIANT_BOOL* pbCheckedOut)
{
	LTASSERT(wszLocalFile, __FUNCTION__);
	LTASSERT(pbCheckedOut, __FUNCTION__);
	if (!wszLocalFile || !pbCheckedOut)
		return E_INVALIDARG;

	DWORD dwAttributes = GetFileAttributes(MPW2A(wszLocalFile));
	if (dwAttributes == INVALID_FILE_ATTRIBUTES)
		return E_INVALIDARG;

	*pbCheckedOut = (dwAttributes & FILE_ATTRIBUTE_READONLY) ? VARIANT_FALSE : VARIANT_TRUE;
	return S_OK;
}

#line 86
STDMETHODIMP CNoneEmulation::FileCheckedOutByThisUser(BSTR wszLocalFile, VARIANT_BOOL* pbCheckedOut)
{
	LTASSERT(wszLocalFile, __FUNCTION__);
	LTASSERT(pbCheckedOut, __FUNCTION__);
	if (!wszLocalFile || !pbCheckedOut)
		return E_INVALIDARG;

	DWORD dwAttributes = GetFileAttributes(MPW2A(wszLocalFile));
	if (dwAttributes == INVALID_FILE_ATTRIBUTES)
		return E_INVALIDARG;

	*pbCheckedOut = (dwAttributes & FILE_ATTRIBUTE_READONLY) ? VARIANT_FALSE : VARIANT_TRUE;
	return S_OK;
}

#line 103
STDMETHODIMP CNoneEmulation::FileCheckedOutByAnotherUser(BSTR wszLocalFile, VARIANT_BOOL* pbCheckedOut)
{
	LTASSERT(wszLocalFile, __FUNCTION__);
	LTASSERT(pbCheckedOut, __FUNCTION__);
	if (!wszLocalFile || !pbCheckedOut)
		return E_INVALIDARG;

	*pbCheckedOut = VARIANT_FALSE;
	return S_OK;
}

#line 117
STDMETHODIMP CNoneEmulation::NewerFileOnServer(BSTR wszLocalFile, VARIANT_BOOL* pbNewer)
{
	LTASSERT(wszLocalFile, __FUNCTION__);
	LTASSERT(pbNewer, __FUNCTION__);
	if (!wszLocalFile || !pbNewer)
		return E_INVALIDARG;

	*pbNewer = VARIANT_FALSE;
	return S_OK;
}

#line 130
STDMETHODIMP CNoneEmulation::GetAllCheckOutUsers(BSTR wszServerFile, SAFEARRAY** pwszUsers)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	LTASSERT(pwszUsers, __FUNCTION__);
	if (!wszServerFile || !pwszUsers)
		return E_INVALIDARG;

	DWORD dwAttributes = GetFileAttributes(MPW2A(wszServerFile));
	if (dwAttributes == INVALID_FILE_ATTRIBUTES)
		return E_INVALIDARG;

	// (a file that is NOT checked out gets a user)
	CComSafeArray<BSTR> aUsers;
	if (dwAttributes & FILE_ATTRIBUTE_READONLY)
		aUsers.Add(CComBSTR(L"Unknown"));

	*pwszUsers = aUsers.Detach();
	return S_OK;
}
