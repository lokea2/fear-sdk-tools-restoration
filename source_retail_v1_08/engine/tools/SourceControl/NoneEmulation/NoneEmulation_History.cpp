// NoneEmulation_History.cpp
// A file has no history
// (the name of the file is ours)
#include "stdafx.h"
#include "NoneEmulation.h"

STDMETHODIMP CNoneEmulation::GetHistoryVersionNames(BSTR wszServerFile, SAFEARRAY** pwszNames)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::GetHistoryVersionComments(BSTR wszServerFile, SAFEARRAY** pwszComments)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::GetHistoryVersionUsers(BSTR wszServerFile, SAFEARRAY** pwszUsers)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::GetHistoryVersionTime(BSTR wszServerFile, SAFEARRAY** pTime)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::GetHistoryVersionCount(BSTR wszServerFile, long* lVersions)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::GetHistoryVersions(BSTR wszServerFile, SAFEARRAY** pwszNames, SAFEARRAY** pwszComments, SAFEARRAY** pwszUsers, SAFEARRAY** pTime)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::GetHistoryLastVersionTime(BSTR wszServerFile, DATE* pTime)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::DisplayHistoryDialog(BSTR wszServerFile)
{
	return E_NOTIMPL;
}
