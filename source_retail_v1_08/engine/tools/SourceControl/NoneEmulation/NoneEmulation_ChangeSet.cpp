// NoneEmulation_ChangeSet.cpp
// Change sets are not supported
// (the name of the file is ours)
#include "stdafx.h"
#include "NoneEmulation.h"

STDMETHODIMP CNoneEmulation::EnableChangeSet(VARIANT_BOOL bEnable)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::CreateChangeSet(BSTR wszName, BSTR wszDescription, DWORD dwFlags)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::DeleteChangeSet(BSTR wszName, DWORD dwFlags)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::GetWorkingChangeSet(BSTR* wszDefault)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::SetWorkingChangeSet(BSTR wszName)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::EnumerateChangeSets(SAFEARRAY** pwszName)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::SubmitWorkingChangeSet(BSTR wszComment, DWORD dwFlags)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::UndoWorkingChangeSet(DWORD dwFlags)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::EnumerateFilesInChangeSet(SAFEARRAY** pszFiles)
{
	return E_NOTIMPL;
}
