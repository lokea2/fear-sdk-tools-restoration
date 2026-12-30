// NoneEmulation_Check.cpp
// Checking files in and out: only their read-only attribute changes
#include "stdafx.h"
#include <atlsafe.h>
#include "NoneEmulation.h"
#include "COMError.h"
#include "CheckInDlg.h"
#include "CheckOutDlg.h"
#include "UndoCheckOutDlg.h"

#line 25
STDMETHODIMP CNoneEmulation::CheckOutSingleFile(BSTR wszServerFile, BSTR wszComment, DWORD dwFlags)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
	AfxGetModuleState()->m_hCurrentResourceHandle = g_Module.GetInstance();

	LTASSERT(wszServerFile, __FUNCTION__);
	if (!wszServerFile)
		return E_INVALIDARG;

	DWORD dwAttributes = GetFileAttributes(MPW2A(wszServerFile));
	if (dwAttributes == INVALID_FILE_ATTRIBUTES)
		return E_INVALIDARG;

	if (dwAttributes & FILE_ATTRIBUTE_READONLY)
	{
		if (!(dwFlags & (eSourceControlFlags_NoPrompts | eSourceControlFlags_Silent)))
		{
			CCheckOutDlg Dialog(CWnd::FromHandle(m_hParentWnd));
			if (Dialog.DoModal(MPW2A(wszServerFile)) == IDCANCEL)
				return SetCOMError(E_SC_CHECKOUTFAILED, "E_SC_CHECKOUTFAILED - User Cancelled");
		}

		SetFileAttributes(MPW2A(wszServerFile), dwAttributes & ~FILE_ATTRIBUTE_READONLY);
	}

	return S_OK;
}

#line 57
STDMETHODIMP CNoneEmulation::CheckOutMultipleFiles(SAFEARRAY* pwszServerFiles, BSTR wszComment, DWORD dwFlags)
{
	LTASSERT(pwszServerFiles, __FUNCTION__);
	if (!pwszServerFiles)
		return E_INVALIDARG;

	CComSafeArray<BSTR> aServerFiles;
	aServerFiles.Attach(pwszServerFiles);

	std::vector<std::string> aFiles;
	for (LONG i = 0; i < (LONG)aServerFiles.GetCount(); i++)
	{
		DWORD dwAttributes = GetFileAttributes(MPW2A(aServerFiles[i]));
		if (dwAttributes != INVALID_FILE_ATTRIBUTES && (dwAttributes & FILE_ATTRIBUTE_READONLY))
			aFiles.push_back(MPW2A(aServerFiles[i]).c_str());
	}
	aServerFiles.Detach();

	if (aFiles.empty())
		return S_OK;

	if (!(dwFlags & (eSourceControlFlags_NoPrompts | eSourceControlFlags_Silent)))
	{
		AFX_MANAGE_STATE(AfxGetStaticModuleState());

		CCheckOutDlg Dialog(NULL);
		if (Dialog.DoModal(&aFiles) == IDCANCEL)
			return SetCOMError(E_SC_CHECKOUTFAILED, "E_SC_CHECKOUTFAILED - User Cancelled");
	}

	for (uint32 i = 0; i < aFiles.size(); i++)
	{
		DWORD dwAttributes = GetFileAttributes(aFiles[i].c_str());
		SetFileAttributes(aFiles[i].c_str(), dwAttributes & ~FILE_ATTRIBUTE_READONLY);
	}

	return S_OK;
}

#line 107
STDMETHODIMP CNoneEmulation::CheckInSingleFile(BSTR wszServerFile, BSTR wszComment, DWORD dwFlags)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	if (!wszServerFile)
		return E_INVALIDARG;

	DWORD dwAttributes = GetFileAttributes(MPW2A(wszServerFile));
	if (dwAttributes == INVALID_FILE_ATTRIBUTES)
		return E_INVALIDARG;

	if (!(dwAttributes & FILE_ATTRIBUTE_READONLY))
	{
		if (!(dwFlags & (eSourceControlFlags_NoPrompts | eSourceControlFlags_Silent)))
		{
			AFX_MANAGE_STATE(AfxGetStaticModuleState());

			CCheckInDlg Dialog(NULL);
			if (Dialog.DoModal(MPW2A(wszServerFile)) == IDCANCEL)
				return SetCOMError(E_SC_CHECKINFAILED, "E_SC_CHECKINFAILED - User Cancelled");
		}

		if (!(dwFlags & eSourceControlFlags_KeepCheckedOut))
			SetFileAttributes(MPW2A(wszServerFile), dwAttributes | FILE_ATTRIBUTE_READONLY);
	}

	return S_OK;
}

#line 141
STDMETHODIMP CNoneEmulation::CheckInMultipleFiles(SAFEARRAY* pwszServerFiles, BSTR wszComment, DWORD dwFlags)
{
	LTASSERT(pwszServerFiles, "CAlienBrain::CheckInMultipleFiles");
	if (!pwszServerFiles)
		return E_INVALIDARG;

	CComSafeArray<BSTR> aServerFiles;
	aServerFiles.Attach(pwszServerFiles);

	std::vector<std::string> aFiles;
	for (LONG i = 0; i < (LONG)aServerFiles.GetCount(); i++)
	{
		DWORD dwAttributes = GetFileAttributes(MPW2A(aServerFiles[i]));
		if (dwAttributes != INVALID_FILE_ATTRIBUTES && !(dwAttributes & FILE_ATTRIBUTE_READONLY))
			aFiles.push_back(MPW2A(aServerFiles[i]).c_str());
	}
	aServerFiles.Detach();

	if (!(dwFlags & (eSourceControlFlags_NoPrompts | eSourceControlFlags_Silent)))
	{
		AFX_MANAGE_STATE(AfxGetStaticModuleState());

		CCheckInDlg Dialog(NULL);
		if (Dialog.DoModal(&aFiles) == IDCANCEL)
			return SetCOMError(E_SC_CHECKINFAILED, "E_SC_CHECKINFAILED - User Cancelled");
	}

	if (!(dwFlags & eSourceControlFlags_KeepCheckedOut))
	{
		for (uint32 i = 0; i < aFiles.size(); i++)
		{
			DWORD dwAttributes = GetFileAttributes(aFiles[i].c_str());
			SetFileAttributes(aFiles[i].c_str(), dwAttributes | FILE_ATTRIBUTE_READONLY);
		}
	}

	return S_OK;
}

#line 190
STDMETHODIMP CNoneEmulation::UndoCheckOutSingleFile(BSTR wszServerFile, BSTR wszComment, DWORD dwFlags)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	if (!wszServerFile)
		return E_INVALIDARG;

	DWORD dwAttributes = GetFileAttributes(MPW2A(wszServerFile));
	if (dwAttributes == INVALID_FILE_ATTRIBUTES)
		return E_INVALIDARG;

	if (!(dwAttributes & FILE_ATTRIBUTE_READONLY))
	{
		if (!(dwFlags & (eSourceControlFlags_NoPrompts | eSourceControlFlags_Silent)))
		{
			AFX_MANAGE_STATE(AfxGetStaticModuleState());

			CUndoCheckOutDlg Dialog(NULL);
			if (Dialog.DoModal(MPW2A(wszServerFile)) == IDCANCEL)
				return SetCOMError(E_SC_UNDOCHECKOUTFAILED, "E_SC_UNDOCHECKOUTFAILED - User Cancelled");
		}

		SetFileAttributes(MPW2A(wszServerFile), dwAttributes | FILE_ATTRIBUTE_READONLY);
	}

	return S_OK;
}

#line 221
STDMETHODIMP CNoneEmulation::UndoCheckOutMultipleFiles(SAFEARRAY* pwszServerFiles, BSTR wszComment, DWORD dwFlags)
{
	LTASSERT(pwszServerFiles, "CAlienBrain::UndoCheckOutMultipleFiles");
	if (!pwszServerFiles)
		return E_INVALIDARG;

	CComSafeArray<BSTR> aServerFiles;
	aServerFiles.Attach(pwszServerFiles);

	std::vector<std::string> aFiles;
	for (LONG i = 0; i < (LONG)aServerFiles.GetCount(); i++)
	{
		DWORD dwAttributes = GetFileAttributes(MPW2A(aServerFiles[i]));
		if (dwAttributes != INVALID_FILE_ATTRIBUTES && !(dwAttributes & FILE_ATTRIBUTE_READONLY))
			aFiles.push_back(MPW2A(aServerFiles[i]).c_str());
	}
	aServerFiles.Detach();

	if (!(dwFlags & (eSourceControlFlags_NoPrompts | eSourceControlFlags_Silent)))
	{
		AFX_MANAGE_STATE(AfxGetStaticModuleState());

		CUndoCheckOutDlg Dialog(NULL);
		if (Dialog.DoModal(&aFiles) == IDCANCEL)
			return SetCOMError(E_SC_UNDOCHECKOUTFAILED, "E_SC_UNDOCHECKOUTFAILED - User Cancelled");
	}

	for (uint32 i = 0; i < aFiles.size(); i++)
	{
		DWORD dwAttributes = GetFileAttributes(aFiles[i].c_str());
		SetFileAttributes(aFiles[i].c_str(), dwAttributes | FILE_ATTRIBUTE_READONLY);
	}

	return S_OK;
}
