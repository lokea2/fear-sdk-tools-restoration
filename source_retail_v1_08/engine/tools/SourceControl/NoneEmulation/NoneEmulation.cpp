// NoneEmulation.cpp
#include "stdafx.h"
#include <atlsafe.h>
#include "NoneEmulation.h"
#include "COMError.h"

// The structure SourceControlFile in the type library
static const GUID GUID_RecordSourceControlFile = { 0xab54d169, 0x28ca, 0x4f1e, { 0xb8, 0xf8, 0x7a, 0xf6, 0xe4, 0x77, 0xab, 0x3c } };

CNoneEmulation::CNoneEmulation()
	: m_hParentWnd(NULL)
{
}

CNoneEmulation::~CNoneEmulation()
{
	m_hParentWnd = NULL;
}

STDMETHODIMP CNoneEmulation::GetVersion(GUID* riid, long* pdwVersion)
{
	if (*riid == __uuidof(ISourceControlProvider))
	{
		*pdwVersion = MPSourceControlProvider_Version;
		return S_OK;
	}

	return CCOMServer<ISourceControlProvider, &IID_INoneEmulation, &LIBID_MPFSNoneEmulation, MPNoneEmulation_Version>::GetVersion(riid, pdwVersion);
}

STDMETHODIMP CNoneEmulation::Create(void* hWndParent, DWORD dwFlags, BSTR szDatabase)
{
	Destroy();
	m_hParentWnd = (HWND)hWndParent;
	return S_OK;
}

STDMETHODIMP CNoneEmulation::Destroy()
{
	m_hParentWnd = NULL;
	return S_OK;
}

STDMETHODIMP CNoneEmulation::SetParentWindow(void* hWndParent)
{
	m_hParentWnd = (HWND)hWndParent;
	return S_OK;
}

#line 67
STDMETHODIMP CNoneEmulation::EnumerateServerFiles(BSTR wszServerFolder, SAFEARRAY** pszName, SAFEARRAY** pFileArray)
{
	LTASSERT(wszServerFolder, __FUNCTION__);
	LTASSERT(pszName, __FUNCTION__);
	LTASSERT(pFileArray, __FUNCTION__);
	if (!wszServerFolder || !pszName || !pFileArray)
		return E_INVALIDARG;

	CComSafeArray<BSTR> aNames;
	std::vector<SourceControlFile> aFiles;

	std::string sFolder = MPW2A(wszServerFolder).c_str();

	// (npos - 1 is never the place of the last character, so the backslash at the end stays)
	std::string::size_type nPos = sFolder.find_last_of('\\');
	if (nPos == std::string::npos - 1)
		sFolder.erase(nPos);

	sFolder += "\\*.*";

	WIN32_FIND_DATA FindData = { 0 };

	// (the handle is never closed)
	HANDLE hFind = FindFirstFile(sFolder.c_str(), &FindData);
	if (hFind != INVALID_HANDLE_VALUE)
	{
		do
		{
			if (!(FindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (LTStrICmp(FindData.cFileName, ".") && LTStrICmp(FindData.cFileName, "..")))
			{
				aNames.Add(CComBSTR(FindData.cFileName));

				SourceControlFile File;
				File.bFolder = (FindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == FILE_ATTRIBUTE_DIRECTORY;
				aFiles.push_back(File);
			}
		}
		while (FindNextFile(hFind, &FindData));
	}

	*pszName = aNames.Detach();
	return CreateRecordArray(LIBID_MPFSNoneEmulation, GUID_RecordSourceControlFile, aFiles, pFileArray);
}

#line 112
STDMETHODIMP CNoneEmulation::GetLatestVersionSingleFile(BSTR wszServerFile, DWORD dwFlags)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	if (!wszServerFile)
		return E_INVALIDARG;

	return S_OK;
}

#line 124
STDMETHODIMP CNoneEmulation::GetLatestVersionMultipleFiles(SAFEARRAY* pwszServerFiles, DWORD dwFlags)
{
	LTASSERT(pwszServerFiles, __FUNCTION__);
	if (!pwszServerFiles)
		return E_INVALIDARG;

	return S_OK;
}

#line 137
STDMETHODIMP CNoneEmulation::DeleteSingleFile(BSTR wszServerFile, DWORD dwFlags)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	if (!wszServerFile)
		return E_INVALIDARG;

	if (GetFileAttributes(MPW2A(wszServerFile)) != INVALID_FILE_ATTRIBUTES)
	{
		SHFILEOPSTRUCT FileOp = { 0 };

		// The list of the files ends with two zeros
		uint32 nLength = LTStrLen(wszServerFile) + 2;
		char* pszFrom = new char[nLength];
		LTStrCpy(pszFrom, MPW2A(wszServerFile), nLength);
		pszFrom[nLength - 1] = 0;

		FileOp.hwnd = m_hParentWnd;
		FileOp.wFunc = FO_DELETE;
		FileOp.pFrom = pszFrom;
		FileOp.fFlags = FOF_ALLOWUNDO;

		if (dwFlags & eSourceControlFlags_Silent)
			FileOp.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
		else if (dwFlags & eSourceControlFlags_NoPrompts)
			FileOp.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT;

		if (SHFileOperation(&FileOp))
		{
			delete[] pszFrom;

			std::string sError;
			sError = "E_SC_DELETEFAILED - ";

			LPSTR pszMessage;
			FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), 0, (LPSTR)&pszMessage, 0, NULL);
			sError += pszMessage;
			LocalFree(pszMessage);

			return SetCOMError(E_SC_DELETEFAILED, sError.c_str());
		}

		delete[] pszFrom;
	}

	return S_OK;
}

#line 186
STDMETHODIMP CNoneEmulation::DeleteMultipleFiles(SAFEARRAY* pwszServerFiles, DWORD dwFlags)
{
	LTASSERT(pwszServerFiles, __FUNCTION__);
	if (!pwszServerFiles)
		return E_INVALIDARG;

	CComSafeArray<BSTR> aServerFiles;
	aServerFiles.Attach(pwszServerFiles);

	// The list of the files ends with two zeros
	uint32 nLength = 1;
	for (LONG i = 0; i < (LONG)aServerFiles.GetCount(); i++)
	{
		if (GetFileAttributes(MPW2A(aServerFiles[i])) != INVALID_FILE_ATTRIBUTES)
			nLength += LTStrLen(aServerFiles[i]) + 1;
	}

	char* pszFrom = new char[nLength];
	pszFrom[nLength - 1] = 0;

	uint32 nPos = 0;
	for (LONG i = 0; i < (LONG)aServerFiles.GetCount(); i++)
	{
		if (GetFileAttributes(MPW2A(aServerFiles[i])) != INVALID_FILE_ATTRIBUTES)
		{
			LTStrCpy(&pszFrom[nPos], MPW2A(aServerFiles[i]), nLength - nPos);
			nPos += LTStrLen(aServerFiles[i]) + 1;
		}
	}

	aServerFiles.Detach();

	SHFILEOPSTRUCT FileOp = { 0 };
	FileOp.hwnd = m_hParentWnd;
	FileOp.wFunc = FO_DELETE;
	FileOp.pFrom = pszFrom;
	FileOp.fFlags = FOF_ALLOWUNDO;

	if (dwFlags & eSourceControlFlags_Silent)
		FileOp.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
	else if (dwFlags & eSourceControlFlags_NoPrompts)
		FileOp.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT;

	if (SHFileOperation(&FileOp))
	{
		delete[] pszFrom;

		std::string sError;
		sError = "E_SC_DELETEFAILED - ";

		LPSTR pszMessage;
		FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), 0, (LPSTR)&pszMessage, 0, NULL);
		sError += pszMessage;
		LocalFree(pszMessage);

		return SetCOMError(E_SC_DELETEFAILED, sError.c_str());
	}

	delete[] pszFrom;
	return S_OK;
}

#line 255
STDMETHODIMP CNoneEmulation::AddSingleFile(BSTR wszLocalFile, BSTR wszComment, DWORD dwFlags)
{
	LTASSERT(wszLocalFile, __FUNCTION__);
	if (!wszLocalFile)
		return E_INVALIDARG;

	return S_OK;
}

#line 267
STDMETHODIMP CNoneEmulation::AddMultipleFiles(SAFEARRAY* pwszLocalFiles, BSTR wszComment, DWORD dwFlags)
{
	LTASSERT(pwszLocalFiles, __FUNCTION__);
	if (!pwszLocalFiles)
		return E_INVALIDARG;

	return S_OK;
}

#line 279
STDMETHODIMP CNoneEmulation::CreateFolder(BSTR wszServerParent, BSTR wszNewFolderName, BSTR wszComment, DWORD dwFlags)
{
	LTASSERT(wszServerParent, __FUNCTION__);
	LTASSERT(wszNewFolderName, __FUNCTION__);
	if (!wszServerParent || !wszNewFolderName)
		return E_INVALIDARG;

	std::string sFolder = MPW2A(wszServerParent).c_str();
	sFolder += "\\";
	sFolder += MPW2A(wszNewFolderName);

	if (!CreateDirectory(sFolder.c_str(), NULL))
	{
		std::string sError;
		sError = "E_SC_CREATEFOLDERFAILED - ";

		LPSTR pszMessage;
		FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), 0, (LPSTR)&pszMessage, 0, NULL);
		sError += pszMessage;
		LocalFree(pszMessage);

		return SetCOMError(E_SC_CREATEFOLDERFAILED, sError.c_str());
	}

	return S_OK;
}

#line 310
STDMETHODIMP CNoneEmulation::MapPathServerToLocal(BSTR wszServerFile, BSTR* pwszLocalFile)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	LTASSERT(pwszLocalFile, __FUNCTION__);
	if (!wszServerFile || !pwszLocalFile)
		return E_INVALIDARG;

	CComBSTR(wszServerFile).CopyTo(pwszLocalFile);
	return S_OK;
}

#line 324
STDMETHODIMP CNoneEmulation::MapPathLocalToServer(BSTR wszLocalFile, BSTR* pwszServerFile)
{
	LTASSERT(wszLocalFile, __FUNCTION__);
	LTASSERT(pwszServerFile, __FUNCTION__);
	if (!wszLocalFile || !pwszServerFile)
		return E_INVALIDARG;

	CComBSTR(wszLocalFile).CopyTo(pwszServerFile);
	return S_OK;
}

#line 338
STDMETHODIMP CNoneEmulation::ConvertServerPathToURL(BSTR wszServerFile, BSTR* pwszServerFileURL)
{
	LTASSERT(wszServerFile, "CNoneEmulation::ConvertServerPathToURL( IN BSTR, OUT BSTR * ) - Invalid Server File Path");
	LTASSERT(pwszServerFileURL, "CNoneEmulation::ConvertServerPathToURL( IN BSTR, OUT BSTR * ) - Invalid Server File URL Pointer");
	if (!wszServerFile || !pwszServerFileURL)
		return E_INVALIDARG;

	CComBSTR(wszServerFile).CopyTo(pwszServerFileURL);
	return S_OK;
}

#line 351
STDMETHODIMP CNoneEmulation::GetSupportFlags(DWORD* pdwFlags)
{
	LTASSERT(pdwFlags, __FUNCTION__);
	if (!pdwFlags)
		return E_INVALIDARG;

	*pdwFlags = 0;
	return S_OK;
}

#line 362
STDMETHODIMP CNoneEmulation::GetCheckOutComment(BSTR wszServerFile, BSTR wszUser, BSTR* pwszComment)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	LTASSERT(pwszComment, __FUNCTION__);
	if (!wszServerFile || !pwszComment)
		return E_INVALIDARG;

	return S_SC_COMMENTNOTSUPPORTED;
}

#line 373
STDMETHODIMP CNoneEmulation::GetLatestVersionComment(BSTR wszServerFile, BSTR* pwszComment)
{
	LTASSERT(wszServerFile, __FUNCTION__);
	LTASSERT(pwszComment, __FUNCTION__);
	if (!wszServerFile || !pwszComment)
		return E_INVALIDARG;

	return S_SC_COMMENTNOTSUPPORTED;
}

STDMETHODIMP CNoneEmulation::DisplayServerFile(BSTR wszServerFile)
{
	ShellExecute(m_hParentWnd, NULL, MPW2A(wszServerFile), NULL, NULL, SW_SHOWNORMAL);
	return S_OK;
}

// The list of the new names that SHFileOperation makes (the shell only says what it looks like)
struct SHNAMEMAPPINGS
{
	UINT				nMappings;
	LPSHNAMEMAPPING		pMappings;
};

#line 411
STDMETHODIMP CNoneEmulation::MoveServerFile(BSTR wszOldServerFile, BSTR wszNewServerFile, DWORD dwFlags, BSTR* pwszResultPath)
{
	LTASSERT(wszOldServerFile, __FUNCTION__);
	LTASSERT(wszNewServerFile, __FUNCTION__);
	if (!wszOldServerFile || !wszNewServerFile)
		return E_INVALIDARG;

	if (GetFileAttributes(MPW2A(wszOldServerFile)) != INVALID_FILE_ATTRIBUTES)
	{
		SHFILEOPSTRUCT FileOp = { 0 };

		uint32 nLength = LTStrLen(wszOldServerFile) + 2;
		char* pszFrom = new char[nLength];
		LTStrCpy(pszFrom, MPW2A(wszOldServerFile), nLength);
		pszFrom[nLength - 1] = 0;

		nLength = LTStrLen(wszNewServerFile) + 2;
		char* pszTo = new char[nLength];
		LTStrCpy(pszTo, MPW2A(wszNewServerFile), nLength);
		pszTo[nLength - 1] = 0;

		FileOp.hwnd = m_hParentWnd;
		FileOp.wFunc = FO_MOVE;
		FileOp.pFrom = pszFrom;
		FileOp.pTo = pszTo;
		FileOp.fFlags = FOF_ALLOWUNDO | FOF_WANTMAPPINGHANDLE | FOF_RENAMEONCOLLISION;

		if (SHFileOperation(&FileOp))
		{
			delete[] pszFrom;
			delete[] pszTo;

			std::string sError;
			sError = "E_SC_MOVEFAILED - ";

			LPSTR pszMessage;
			FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), 0, (LPSTR)&pszMessage, 0, NULL);
			sError += pszMessage;
			LocalFree(pszMessage);

			return SetCOMError(E_SC_MOVEFAILED, sError.c_str());
		}

		if (pwszResultPath)
		{
			bool bMapped = false;
			if (FileOp.hNameMappings)
			{
				OSVERSIONINFO Version;
				Version.dwOSVersionInfoSize = sizeof(Version);
				GetVersionEx(&Version);

				// The names are wide on Windows NT, whatever this module is built for
				SHNAMEMAPPINGS* pNames = (SHNAMEMAPPINGS*)FileOp.hNameMappings;
				if (Version.dwPlatformId == VER_PLATFORM_WIN32_NT)
				{
					if (pNames->nMappings)
					{
						CComBSTR((LPCWSTR)pNames->pMappings[0].pszNewPath).CopyTo(pwszResultPath);
						bMapped = true;
					}
				}
				else if (pNames->nMappings)
				{
					CComBSTR(pNames->pMappings[0].pszNewPath).CopyTo(pwszResultPath);
					bMapped = true;
				}
			}

			if (!bMapped)
			{
				wchar_t wszName[512];
				wchar_t wszExt[128];
				_wsplitpath(wszOldServerFile, NULL, NULL, wszName, wszExt);

				std::wstring sResult = wszNewServerFile;
				sResult += wszName;
				sResult += wszExt;
				CComBSTR(sResult.c_str()).CopyTo(pwszResultPath);
			}
		}

		delete[] pszFrom;
		delete[] pszTo;
	}

	return S_OK;
}

STDMETHODIMP CNoneEmulation::RenameServerFile(BSTR wszServerFile, BSTR wszNewName)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::QueryChildList(BSTR wszServerFolder, SAFEARRAY** ppwszChildItems)
{
	return E_NOTIMPL;
}
