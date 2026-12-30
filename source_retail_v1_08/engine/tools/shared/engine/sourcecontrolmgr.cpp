//------------------------------------------------------------------
// SourceControlMgr.cpp
//
// Access to the source control provider of the project. (Class and member names reconstructed.)
//------------------------------------------------------------------
#include <tchar.h>
#include "bdefs.h"
#include "sourcecontrolprovider.h"
#include "sourcecontrolmgr.h"
#include "projectdirinfo.h"
#include "TokenStringUtils.h"
#include "sys/win/mpstrconv.h"
#include <atlsafe.h>
#include <algorithm>

#define SOURCECONTROL_CONNECT_ERROR		_T("Failed to connect to source control.\n\nSource control modules may not have been installed.  Please run 'Monolith COM install.bat' to register the COM components required to run source control integration.")

//the file that a COM module is in
HRESULT GetModuleFileNameFromCLSID(const CLSID& ClassID, TCHAR* pszFilename, uint32 nBufferLen)
{
	LPOLESTR pszClassID = NULL;
	HRESULT hResult = StringFromCLSID(ClassID, &pszClassID);
	if(FAILED(hResult))
		return hResult;

	CString sKey;
	sKey.Format(_T("CLSID\\%s\\InprocServer32"), (const TCHAR*)MPW2CT(pszClassID));
	CoTaskMemFree(pszClassID);

	hResult = E_FAIL;

	CRegKey Key;
	if(Key.Open(HKEY_CLASSES_ROOT, sKey, KEY_READ) == ERROR_SUCCESS)
	{
		ULONG nSize = nBufferLen;
		if(Key.QueryStringValue(NULL, pszFilename, &nSize) == ERROR_SUCCESS)
			hResult = S_OK;
		Key.Close();
	}

	return hResult;
}

CSourceControlMgr& CSourceControlMgr::GetSingleton()
{
	static CSourceControlMgr s_SourceControlMgr;
	return s_SourceControlMgr;
}

CSourceControlMgr::CSourceControlMgr()
{
	CoInitialize(NULL);
	m_pSelector = NULL;
	m_pProvider = NULL;
}

CSourceControlMgr::~CSourceControlMgr()
{
	Term();
	m_pProvider = NULL;
	m_pSelector = NULL;
	CoUninitialize();
}

bool CSourceControlMgr::Term()
{
	if(m_pProvider != NULL)
		m_pProvider = NULL;

	m_Flags.Clear(FLAG_CONNECTED | FLAG_CHANGESET);
	return true;
}

void CSourceControlMgr::SetProvider(const TCHAR* pszProvider)
{
	CLSID ProviderID;
	CLSIDFromString(CComBSTR(pszProvider), &ProviderID);
	SetProvider(ProviderID);
}

bool CSourceControlMgr::Init(const CProjectDirInfo& ProjectDir, const wchar_t* pszAppName, const wchar_t* pszChangeSetDesc, bool bSelectProvider, long nFlags)
{
	SetProvider(ProjectDir.GetSourceControlProvider());
	SetDatabase(ProjectDir.GetSourceControlDatabase());
	return Connect(pszAppName, pszChangeSetDesc, bSelectProvider, nFlags);
}

bool CSourceControlMgr::Connect(const wchar_t* pszAppName, const wchar_t* pszChangeSetDesc, bool bSelectProvider, long nFlags)
{
	Term();

	m_sAppName = pszAppName;
	m_sChangeSetDesc = pszChangeSetDesc;

	if(m_pSelector == NULL)
	{
		HRESULT hResult = m_pSelector.CreateInstance(__uuidof(SourceControlManager));
		if(FAILED(hResult))
		{
			CString sError;
			sError.Format(SOURCECONTROL_CONNECT_ERROR);
			AfxGetMainWnd()->MessageBox(sError, _T("Source Control Error"), MB_OK | MB_ICONERROR);
			return false;
		}
	}

	if(bSelectProvider)
		m_pSelector->GetDefaultProvider(&m_ProviderID);

	//the project does not need to use source control
	if(m_ProviderID == GUID_NULL)
		return true;

	//see if the provider is installed, the user can select another one
	LPOLESTR pszProgID = NULL;
	HRESULT hResult = ProgIDFromCLSID(m_ProviderID, &pszProgID);
	if(pszProgID)
	{
		CoTaskMemFree(pszProgID);
		pszProgID = NULL;
	}
	if(FAILED(hResult))
	{
		m_pSelector->GetDefaultProvider(&m_ProviderID);

		hResult = ProgIDFromCLSID(m_ProviderID, &pszProgID);
		if(pszProgID)
		{
			CoTaskMemFree(pszProgID);
			pszProgID = NULL;
		}
		if(FAILED(hResult))
		{
			CString sError;
			sError.Format(SOURCECONTROL_CONNECT_ERROR);
			AfxGetMainWnd()->MessageBox(sError, _T("Source Control Error"), MB_OK | MB_ICONERROR);
			return false;
		}
	}

	bool bRetry = false;
	IMPVersionPtr pVersion;
	for(;;)
	{
		try
		{
			m_pProvider.CreateInstance(m_ProviderID);

			//the module could be an old one
			pVersion = m_pProvider;
			if(pVersion == NULL)
			{
				TCHAR szModule[MAX_PATH];
				LTStrClear(szModule);
				GetModuleFileNameFromCLSID(m_ProviderID, szModule, MAX_PATH);
				TCHAR szApp[MAX_PATH];
				LTStrClear(szApp);
				GetModuleFileName(GetModuleHandle(NULL), szApp, MAX_PATH);

				CString sError;
				sError.Format(_T("Failed to query IMPVersion interface.\n\nPlease make sure you have the latest source control DLLs.  Source control modules may not have been installed.  Please run 'Monolith COM install.bat' to register the COM components required to run source control integration.\n\nFile:   \t%s\n\nFile:   \t%s\n\n"), szApp, szModule);
				AfxGetMainWnd()->MessageBox(sError, _T("Source Control Error"), MB_OK | MB_ICONERROR);
				_com_issue_error(E_FAIL);
			}

			long nVersion = 0;
			pVersion->GetVersion((GUID*)&__uuidof(ISourceControlProvider), &nVersion);
			if(nVersion != MPSourceControlProvider_Version)
			{
				TCHAR szModule[MAX_PATH];
				LTStrClear(szModule);
				GetModuleFileNameFromCLSID(m_ProviderID, szModule, MAX_PATH);
				TCHAR szApp[MAX_PATH];
				LTStrClear(szApp);
				GetModuleFileName(GetModuleHandle(NULL), szApp, MAX_PATH);

				CString sError;
				sError.Format(_T("Source Control ISourceControlProvider interface version mismatch!\n\nPlease make sure you have the latest source control DLLs.  Source control modules may not have been installed.  Please run 'Monolith COM install.bat' to register the COM components required to run source control integration.\n\nFile:   \t%s\nVersion:\t0x%.8X\n\nFile:   \t%s\nVersion:\t0x%.8X\n\n"), szApp, MPSourceControlProvider_Version, szModule, nVersion);
				AfxGetMainWnd()->MessageBox(sError, _T("Source Control Error"), MB_OK | MB_ICONERROR);
				_com_issue_error(E_FAIL);
			}

			m_pProvider->Create(AfxGetMainWnd()->GetSafeHwnd(), nFlags, m_sDatabase.c_str());
		}
		catch(_com_error& Error)
		{
			m_pProvider = NULL;

			if(Error.Error() == E_SC_WORKOFFLINE)
			{
				try
				{
					m_pSelector->GetDefaultProvider(&m_ProviderID);
					continue;
				}
				catch(_com_error& SelectError)
				{
					AfxGetMainWnd()->MessageBox(SelectError.Description(), _T("Source Control Error"), MB_OK | MB_ICONERROR);
					return false;
				}
			}

			if(Error.Description().length() == 0)
			{
				CString sError;
				sError.Format(SOURCECONTROL_CONNECT_ERROR);
				AfxGetMainWnd()->MessageBox(sError, _T("Source Control Error"), MB_OK | MB_ICONERROR);
			}
			else
			{
				AfxGetMainWnd()->MessageBox(Error.Description(), _T("Source Control Error"), MB_OK | MB_ICONERROR);
			}

			if(!bRetry)
			{
				m_pSelector->GetDefaultProvider(&m_ProviderID);
				bRetry = true;
				continue;
			}

			return false;
		}

		break;
	}

	//open the database, the user can select another one
	for(;;)
	{
		try
		{
			m_pProvider->LogOn(m_sDatabase.c_str(), nFlags);
		}
		catch(_com_error&)
		{
			for(;;)
			{
				try
				{
					CComBSTR bsDatabase;
					m_pProvider->BrowseForDatabase(&bsDatabase);
					m_sDatabase = (const TCHAR*)MPW2CT(bsDatabase);
					break;
				}
				catch(_com_error&)
				{
					return false;
				}
			}

			continue;
		}

		break;
	}

	m_Flags.Set(FLAG_CONNECTED);

	//all our changes are in one change set
	if(GetCapabilities() & eSupportFlags_ChangeSets)
	{
		m_Flags.Set(FLAG_CHANGESET);
		try
		{
			if(!m_sAppName.IsEmpty())
			{
				m_pProvider->CreateChangeSet((const wchar_t*)m_sAppName, (const wchar_t*)m_sChangeSetDesc, 1);
				m_pProvider->EnableChangeSet(VARIANT_TRUE);
			}
		}
		catch(_com_error&)
		{
			m_Flags.Clear(FLAG_CHANGESET);
		}
	}
	else
	{
		m_Flags.Clear(FLAG_CHANGESET);
	}

	return true;
}

uint32 CSourceControlMgr::GetCapabilities()
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return 0;

	unsigned long nCapabilities = 0;
	try
	{
		m_pProvider->GetSupportFlags(&nCapabilities);
	}
	catch(_com_error&)
	{
	}
	return nCapabilities;
}

bool CSourceControlMgr::GetUserName(CString& sName)
{
	if(m_Flags.Get(FLAG_CONNECTED))
	{
		try
		{
			CComBSTR bsName;
			m_pProvider->GetLogonUserName(&bsName);
			sName = (const TCHAR*)MPW2CT(bsName);
			return true;
		}
		catch(_com_error&)
		{
		}
	}

	return false;
}

void CSourceControlMgr::SendEvent(EEvent eEvent, const TCHAR* pszFile)
{
	for(uint32 nCallback = 0; nCallback < m_Callbacks.size(); nCallback++)
	{
		m_Callbacks[nCallback].m_pfnCallback(eEvent, pszFile, m_Callbacks[nCallback].m_pUser);
	}
}

bool CSourceControlMgr::AddCallback(TCallbackFn pfnCallback, void* pUser)
{
	SCallback Callback;
	Callback.m_pfnCallback = pfnCallback;
	Callback.m_pUser = pUser;

	std::vector<SCallback>::iterator it = std::find(m_Callbacks.begin(), m_Callbacks.end(), Callback);
	if(it != m_Callbacks.end())
		return false;

	m_Callbacks.push_back(Callback);
	return true;
}

bool CSourceControlMgr::RemoveCallback(TCallbackFn pfnCallback, void* pUser)
{
	SCallback Callback;
	Callback.m_pfnCallback = pfnCallback;
	Callback.m_pUser = pUser;

	TCallbackList::iterator it = std::find(m_Callbacks.begin(), m_Callbacks.end(), Callback);
	if(it != m_Callbacks.end())
		return false;

	m_Callbacks.erase(it);
	return true;
}

void CSourceControlMgr::Refresh()
{
	CWaitCursor WaitCursor;
	SendEvent(EVENT_REFRESH, NULL);
}

int CSourceControlMgr::GetFileStatus(const TCHAR* pszFile)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return 0;

	unsigned long nStatus = 0;
	CComBSTR bsPath;
	VARIANT_BOOL bControlled = VARIANT_TRUE;
	try
	{
		MPT2CW wsFile(pszFile);
		m_pProvider->ExistsLocalOnServer((const wchar_t*)wsFile, &bControlled);
		m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
		m_pProvider->GetFileStatus((const wchar_t*)bsPath, &nStatus);

		if((bControlled == VARIANT_FALSE) && !(nStatus & eStatusFlags_Imported))
			return SCSTATUS_UNKNOWN;
	}
	catch(_com_error&)
	{
		if(bControlled == VARIANT_FALSE)
			return SCSTATUS_UNKNOWN;
		return 0;
	}

	return nStatus;
}

bool CSourceControlMgr::GetLocalPath(const TCHAR* pszPath, CString& sFile)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return false;

	CComBSTR bsFile;
	try
	{
		MPT2CW wsPath(pszPath);
		m_pProvider->ConvertServerPathToURL((const wchar_t*)wsPath, &bsFile);
		sFile = bsFile;
		return true;
	}
	catch(_com_error&)
	{
	}

	return false;
}

bool CSourceControlMgr::CheckOutFile(const TCHAR* pszFile, long nFlags)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	CComBSTR bsPath;
	try
	{
		MPT2CW wsFile(pszFile);

		VARIANT_BOOL bControlled;
		m_pProvider->ExistsLocalOnServer((const wchar_t*)wsFile, &bControlled);
		if(bControlled == VARIANT_FALSE)
			return false;

		m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
		m_pProvider->CheckOutSingleFile((const wchar_t*)bsPath, L"", nFlags);
	}
	catch(_com_error&)
	{
		return false;
	}
	SendEvent(EVENT_FILE_EDIT, pszFile);

	return true;
}

bool CSourceControlMgr::DeleteFile(const TCHAR* pszFile)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	CComBSTR bsPath;
	try
	{
		MPT2CW wsFile(pszFile);

		VARIANT_BOOL bControlled;
		m_pProvider->ExistsLocalOnServer((const wchar_t*)wsFile, &bControlled);
		if(bControlled == VARIANT_FALSE)
			return false;

		m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
		m_pProvider->DeleteSingleFile((const wchar_t*)bsPath, 0);
	}
	catch(_com_error&)
	{
		return false;
	}
	SendEvent(EVENT_FILE_DELETE, pszFile);

	return true;
}

//makes sure that a file can be changed
bool CSourceControlMgr::EditFile(const TCHAR* pszFile, long nFlags)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	int nStatus = GetFileStatus(pszFile);
	if(nStatus == SCSTATUS_UNKNOWN)
		return true;
	if(nStatus & eStatusFlags_CheckedOut_OtherUser)
		return false;
	if(nStatus & eStatusFlags_CheckedOut)
		return true;

	return CheckOutFile(pszFile, nFlags);
}

bool CSourceControlMgr::RevertFile(const TCHAR* pszFile)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	CComBSTR bsPath;
	try
	{
		MPT2CW wsFile(pszFile);
		m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
		m_pProvider->UndoCheckOutSingleFile((const wchar_t*)bsPath, L"", 0);
	}
	catch(_com_error&)
	{
		return false;
	}
	SendEvent(EVENT_FILE_REVERT, pszFile);

	return true;
}

bool CSourceControlMgr::GetLatestFile(const TCHAR* pszFile, long nFlags)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	CComBSTR bsPath;
	try
	{
		MPT2CW wsFile(pszFile);
		m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
		m_pProvider->GetLatestVersionSingleFile((const wchar_t*)bsPath, nFlags);
	}
	catch(_com_error&)
	{
		return false;
	}

	return true;
}

bool CSourceControlMgr::ShowHistory(const TCHAR* pszFile)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	CComBSTR bsPath;
	try
	{
		MPT2CW wsFile(pszFile);
		m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
		m_pProvider->DisplayHistoryDialog((const wchar_t*)bsPath);
	}
	catch(_com_error&)
	{
		return false;
	}

	return true;
}

//lists the users that have the file, without ourselves
bool CSourceControlMgr::AppendUserNames(CString& sText, const TFileList& Users)
{
	CString sUserName;
	GetUserName(sUserName);

	for(uint32 nUser = 0; nUser < Users.size(); nUser++)
	{
		if(!LTStrIEquals(Users[nUser], sUserName))
		{
			sText += Users[nUser];
			if(nUser != Users.size() - 1)
				sText += _T(", ");
		}
	}

	if(Users.size() == 0)
		sText += _T("unknown user");

	return true;
}

bool CSourceControlMgr::SubmitAllFiles()
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return false;

	if(m_Flags.Get(FLAG_CHANGESET))
	{
	try
	{
		m_pProvider->SubmitWorkingChangeSet(L"", 2);
		m_pProvider->CreateChangeSet((const wchar_t*)m_sAppName, (const wchar_t*)m_sChangeSetDesc, 1);
	}
	catch(_com_error&)
	{
		return false;
	}

	Refresh();
	}
	return true;
}

bool CSourceControlMgr::RevertAllFiles()
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return false;

	if(m_Flags.Get(FLAG_CHANGESET))
	{
	try
	{
		m_pProvider->UndoWorkingChangeSet(2);
		m_pProvider->CreateChangeSet((const wchar_t*)m_sAppName, (const wchar_t*)m_sChangeSetDesc, 1);
	}
	catch(_com_error&)
	{
		return false;
	}

	Refresh();
	}
	return true;
}

bool CSourceControlMgr::AddFiles(const TFileList& Files)
{
	try
	{
		VARIANT_BOOL bControlled;
		CComSafeArray<BSTR> Array;
		CComBSTR bsPath;
		TFileList ChangedFiles;

		for(uint32 nFile = 0; nFile < Files.size(); nFile++)
		{
			if(GetFileAttributes(Files[nFile]) == INVALID_FILE_ATTRIBUTES)
				continue;

			MPT2CW wsFile(Files[nFile]);
			m_pProvider->ExistsLocalOnServer((const wchar_t*)wsFile, &bControlled);
			if(bControlled == VARIANT_FALSE)
			{
				Array.Add(CComBSTR((const wchar_t*)wsFile));
				ChangedFiles.push_back(Files[nFile]);
			}
		}

		if(Array.m_psa)
		{
			m_pProvider->AddMultipleFiles(Array, L"", 0);
			for(uint32 nFile = 0; nFile < ChangedFiles.size(); nFile++)
			{
				SendEvent(EVENT_FILE_ADD, ChangedFiles[nFile]);
			}
		}

		return true;
	}
	catch(_com_error&)
	{
		return false;
	}
}

bool CSourceControlMgr::EditFiles(const TFileList& Files, long nFlags)
{
	try
	{
		VARIANT_BOOL bControlled;
		CComSafeArray<BSTR> Array;
		CComBSTR bsPath;
		TFileList ChangedFiles;

		for(uint32 nFile = 0; nFile < Files.size(); nFile++)
		{
			MPT2CW wsFile(Files[nFile]);
			m_pProvider->ExistsLocalOnServer((const wchar_t*)wsFile, &bControlled);
			if(bControlled == VARIANT_TRUE)
			{
				m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
				Array.Add(bsPath);
				ChangedFiles.push_back(Files[nFile]);
			}
		}

		bool bResult;
		if(Array.m_psa)
		{
			bResult = (m_pProvider->CheckOutMultipleFiles(Array, L"", nFlags) == S_OK);
			for(uint32 nFile = 0; nFile < ChangedFiles.size(); nFile++)
			{
				SendEvent(EVENT_FILE_EDIT, ChangedFiles[nFile]);
			}
		}
		else
		{
			bResult = true;
		}

		return bResult;
	}
	catch(_com_error&)
	{
		return false;
	}
}

bool CSourceControlMgr::DeleteFiles(const TFileList& Files)
{
	try
	{
		CComSafeArray<BSTR> Array;
		CComBSTR bsPath;
		TFileList ChangedFiles;

		for(uint32 nFile = 0; nFile < Files.size(); nFile++)
		{
			MPT2CW wsFile(Files[nFile]);
			VARIANT_BOOL bControlled;
			m_pProvider->ExistsLocalOnServer((const wchar_t*)wsFile, &bControlled);
			if(bControlled == VARIANT_TRUE)
			{
				m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
				Array.Add(bsPath);
				ChangedFiles.push_back(Files[nFile]);
			}
		}

		if(Array.m_psa)
		{
			m_pProvider->DeleteMultipleFiles(Array, 0);
			for(uint32 nFile = 0; nFile < ChangedFiles.size(); nFile++)
			{
				SendEvent(EVENT_FILE_DELETE, ChangedFiles[nFile]);
			}
		}

		return true;
	}
	catch(_com_error&)
	{
		return false;
	}
}

bool CSourceControlMgr::SubmitFiles(const TFileList& Files)
{
	try
	{
		VARIANT_BOOL bControlled;
		CComSafeArray<BSTR> Array;
		CComSafeArray<BSTR> NewArray;
		TFileList ChangedFiles;
		TFileList NewFiles;
		CComBSTR bsPath;
		uint32 nFile;

		for(nFile = 0; nFile < Files.size(); nFile++)
		{
			if(GetFileAttributes(Files[nFile]) == INVALID_FILE_ATTRIBUTES)
				continue;

			MPT2CW wsFile(Files[nFile]);
			m_pProvider->ExistsLocalOnServer((const wchar_t*)wsFile, &bControlled);
			if(bControlled == VARIANT_FALSE)
			{
				NewArray.Add(CComBSTR((const wchar_t*)wsFile));
				NewFiles.push_back(Files[nFile]);
			}

			m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
			Array.Add(bsPath);
			ChangedFiles.push_back(Files[nFile]);
		}

		if(NewArray.m_psa)
		{
			m_pProvider->AddMultipleFiles(NewArray, L"", 0);
			for(nFile = 0; nFile < NewFiles.size(); nFile++)
			{
				SendEvent(EVENT_FILE_ADD, NewFiles[nFile]);
			}
		}

		if(Array.m_psa)
		{
			m_pProvider->CheckInMultipleFiles(Array, L"", 0);
			for(nFile = 0; nFile < ChangedFiles.size(); nFile++)
			{
				SendEvent(EVENT_FILE_SUBMIT, ChangedFiles[nFile]);
			}
		}

		return true;
	}
	catch(_com_error&)
	{
		return false;
	}
}

bool CSourceControlMgr::RevertFiles(const TFileList& Files)
{
	try
	{
		VARIANT_BOOL bCheckedOut;
		CComSafeArray<BSTR> Array;
		TFileList ChangedFiles;
		CComBSTR bsPath;

		for(uint32 nFile = 0; nFile < Files.size(); nFile++)
		{
			MPT2CW wsFile(Files[nFile]);
			m_pProvider->FileCheckedOutByThisUser((const wchar_t*)wsFile, &bCheckedOut);
			if(bCheckedOut == VARIANT_TRUE)
			{
				m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
				Array.Add(bsPath);
				ChangedFiles.push_back(Files[nFile]);
			}
			else
			{
				int nStatus = GetFileStatus(Files[nFile]);
				if((nStatus != SCSTATUS_UNKNOWN) && (nStatus & eStatusFlags_InChangeSet))
				{
					m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
					Array.Add(bsPath);
					ChangedFiles.push_back(Files[nFile]);
				}
			}
		}

		if(!ChangedFiles.empty())
		{
			m_pProvider->UndoCheckOutMultipleFiles(Array, L"", 0);
			for(uint32 nFile = 0; nFile < ChangedFiles.size(); nFile++)
			{
				SendEvent(EVENT_FILE_SUBMIT, ChangedFiles[nFile]);
			}
		}

		return true;
	}
	catch(_com_error&)
	{
		return false;
	}
}

bool CSourceControlMgr::GetLatestFiles(const TFileList& Files)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	try
	{
		CComSafeArray<BSTR> Array;
		CComBSTR bsPath;
		TFileList ChangedFiles;

		for(uint32 nFile = 0; nFile < Files.size(); nFile++)
		{
			MPT2CW wsFile(Files[nFile]);
			VARIANT_BOOL bControlled;
			m_pProvider->ExistsLocalOnServer((const wchar_t*)wsFile, &bControlled);
			if(bControlled == VARIANT_TRUE)
			{
				m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
				Array.Add(bsPath);
				ChangedFiles.push_back(Files[nFile]);
			}
		}

		if(Array.m_psa)
			m_pProvider->GetLatestVersionMultipleFiles(Array, 0);
	}
	catch(_com_error&)
	{
		return false;
	}

	return true;
}

bool CSourceControlMgr::GetCheckOutUsers(const TCHAR* pszFile, TFileList& Users)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	CComBSTR bsPath;
	try
	{
		MPT2CW wsFile(pszFile);
		m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);

		SAFEARRAY* pArray = NULL;
		m_pProvider->GetAllCheckOutUsers((const wchar_t*)bsPath, &pArray);
		if(pArray)
		{
			CComSafeArray<BSTR> Array;
			Array.Attach(pArray);
			for(int nUser = 0; nUser < (int)Array.GetCount(); nUser++)
			{
				Users.push_back((const TCHAR*)MPW2CT(Array.GetAt(nUser)));
			}
			Array.Detach();
			SafeArrayDestroy(pArray);
		}
	}
	catch(_com_error&)
	{
		return false;
	}

	return true;
}

//adds the directories of a file that are not in the database yet
bool CSourceControlMgr::AddDirectories(const TCHAR* pszFile)
{
	std::vector<std::basic_string<TCHAR> > Tokens;
	TokenizeString(pszFile, Tokens, _T("\\/"));

	try
	{
		std::basic_string<TCHAR> sPath;
		std::basic_string<TCHAR> sParent;
		VARIANT_BOOL bControlled;

		//find the first one that is there
		uint32 nToken;
		for(nToken = 0; nToken < Tokens.size() - 1; nToken++)
		{
			sPath += Tokens[nToken];
			sPath += _T("\\");
			sParent = sPath;

			m_pProvider->ExistsLocalOnServer(sPath.c_str(), &bControlled);
			if(bControlled == VARIANT_TRUE)
				break;
		}

		for(nToken++; nToken < Tokens.size() - 1; nToken++)
		{
			sPath += Tokens[nToken];
			sPath += _T("\\");

			m_pProvider->ExistsLocalOnServer(sPath.c_str(), &bControlled);
			if(bControlled == VARIANT_FALSE)
			{
				CComBSTR bsParent;
				m_pProvider->MapPathLocalToServer(sParent.c_str(), &bsParent);
				m_pProvider->CreateFolder((const wchar_t*)bsParent, Tokens[nToken].c_str(), L"", 0);
			}

			sParent = sPath;
		}
	}
	catch(_com_error&)
	{
		return false;
	}

	return true;
}

//submits the directories of a file that were added
bool CSourceControlMgr::SubmitDirectories(const TCHAR* pszFile)
{
	std::vector<std::basic_string<TCHAR> > Tokens;
	TokenizeString(pszFile, Tokens, _T("\\/"));

	try
	{
		std::basic_string<TCHAR> sPath;
		for(uint32 nToken = 0; nToken < Tokens.size() - 1; nToken++)
		{
			sPath += Tokens[nToken];
			sPath += _T("\\");

			VARIANT_BOOL bControlled;
			m_pProvider->ExistsLocalOnServer(sPath.c_str(), &bControlled);
			if(bControlled == VARIANT_TRUE)
			{
				CComBSTR bsPath;
				m_pProvider->MapPathLocalToServer(sPath.c_str(), &bsPath);

				unsigned long nStatus = 0;
				m_pProvider->GetFileStatus((const wchar_t*)bsPath, &nStatus);
				if(nStatus & eStatusFlags_Imported)
					m_pProvider->CheckInSingleFile((const wchar_t*)bsPath, L"", 0);
			}
		}
	}
	catch(_com_error&)
	{
		return false;
	}

	return true;
}

bool CSourceControlMgr::SubmitFile(const TCHAR* pszFile)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	CComBSTR bsPath;
	try
	{
		SubmitDirectories(pszFile);

		MPT2CW wsFile(pszFile);
		m_pProvider->MapPathLocalToServer((const wchar_t*)wsFile, &bsPath);
		m_pProvider->CheckInSingleFile((const wchar_t*)bsPath, L"", 0);
	}
	catch(_com_error&)
	{
		return false;
	}
	SendEvent(EVENT_FILE_SUBMIT, pszFile);

	return true;
}

bool CSourceControlMgr::AddFile(const TCHAR* pszFile, long nFlags)
{
	if(!m_Flags.Get(FLAG_CONNECTED))
		return true;

	if(GetFileAttributes(pszFile) == INVALID_FILE_ATTRIBUTES)
		return false;

	AddDirectories(pszFile);

	try
	{
		MPT2CW wsFile(pszFile);
		m_pProvider->AddSingleFile((const wchar_t*)wsFile, L"", nFlags);
	}
	catch(_com_error&)
	{
		return false;
	}
	SendEvent(EVENT_FILE_ADD, pszFile);

	return true;
}

bool CSourceControlMgr::GetFileToolTip(CString& sToolTip, const TCHAR* pszFile)
{
	int nStatus = GetFileStatus(pszFile);

	if(nStatus == SCSTATUS_UNKNOWN)
	{
		sToolTip = _T("Not under source control");
	}
	else if(nStatus & eStatusFlags_NotManaged)
	{
		if(nStatus & eStatusFlags_CheckedOut)
			sToolTip = _T("Checked out for edit");
		else
			sToolTip = _T("Checked in");
	}
	else if(nStatus & eStatusFlags_Moved)
	{
		if(nStatus & eStatusFlags_CheckedOut)
			sToolTip = _T("Moved/Renamed, Checked out for edit");
		else if(nStatus & eStatusFlags_InChangeSet)
			sToolTip = _T("Moved/Renamed");
		else
			sToolTip = _T("Checked in");
	}
	else if(nStatus & eStatusFlags_Imported)
	{
		if(nStatus & eStatusFlags_CheckedOut)
			sToolTip = _T("Imported/Created, Checked out for edit");
		else
			sToolTip = _T("Imported/Created");
	}
	else if(nStatus & eStatusFlags_CheckedOut_ThisUser)
	{
		if(nStatus & eStatusFlags_CheckedOut_Multiple)
		{
			TFileList Users;
			GetCheckOutUsers(pszFile, Users);
			sToolTip = _T("Checked out by you and ");
			AppendUserNames(sToolTip, Users);
		}
		else
		{
			sToolTip = _T("Checked out for edit");
		}
	}
	else if(nStatus & eStatusFlags_CheckedOut_OtherUser)
	{
		TFileList Users;
		GetCheckOutUsers(pszFile, Users);
		sToolTip = _T("Checked out by ");
		AppendUserNames(sToolTip, Users);
	}
	else if(nStatus & eStatusFlags_CheckedOut)
	{
		sToolTip = _T("Checked out for edit");
	}
	else
	{
		sToolTip = _T("Checked in");
	}

	return true;
}

bool CSourceControlMgr::MoveFile(const TCHAR* pszFile, const TCHAR* pszNewFile, long nFlags, CString* psResult)
{
	if(m_Flags.Get(FLAG_CONNECTED))
	{
		try
		{
			CComBSTR bsPath;
			m_pProvider->MapPathLocalToServer(pszFile, &bsPath);
			CComBSTR bsNewPath;
			m_pProvider->MapPathLocalToServer(pszNewFile, &bsNewPath);

			AddDirectories(pszNewFile);

			CComBSTR bsResult;
			m_pProvider->MoveServerFile((const wchar_t*)bsPath, (const wchar_t*)bsNewPath, nFlags, &bsResult);
			if(psResult)
				*psResult = (const TCHAR*)MPW2CT(bsResult);
			return true;
		}
		catch(_com_error&)
		{
		}
	}

	return false;
}
