// Source control of the files of the database. See GDBEditSourceControl.h about the names.
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEditSourceControl.h"
#include "GDBEditStringUtils.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditRecord.h"
#include "GDBEdit.h"
#include "MainFrm.h"
#include "SourceControlSyncDlg.h"
#include "resource.h"
#include "UndoMgr.h"
#include <atlbase.h>
#include <atlsafe.h>
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

#define SOURCECONTROL_CONNECT_ERROR		L"Failed to connect to source control.\n\nSource control modules may not have been installed.  Please run 'Monolith COM install.bat' to register the COM components required to run source control integration."

// The settings file keeps the files that this user has checked out, and why
#define SOURCECONTROL_SECTION			L"SourceControl.CheckedOut"

// Why a file is checked out. (The names are reconstructed.)
enum ECheckOut
{
	eCheckOut_None,
	eCheckOut_Not,
	eCheckOut_Edit,
	eCheckOut_Delete
};
const wchar_t* g_szCheckOut[] = { L"", L"Not", L"Edit", L"Delete" };

static bool FileExists(const wchar_t* szFileName)
{
	if (!szFileName)
		return false;
	if (!szFileName[0])
		return false;
	if (GetFileAttributes(MPW2CT(szFileName)) == INVALID_FILE_ATTRIBUTES)
		return false;
	return true;
}

// The file that a COM module is in
HRESULT GetModuleFileNameFromCLSID(const CLSID& ClassID, wchar_t* szFileName, uint32 nBufferLen)
{
	LPOLESTR szClassID = NULL;
	HRESULT hResult = StringFromCLSID(ClassID, &szClassID);
	if (FAILED(hResult))
		return hResult;

	CString sKey;
	sKey.Format(L"CLSID\\%s\\InprocServer32", szClassID);
	CoTaskMemFree(szClassID);

	hResult = E_FAIL;

	CRegKey Key;
	if (Key.Open(HKEY_CLASSES_ROOT, sKey, KEY_READ) == ERROR_SUCCESS)
	{
		ULONG nSize = nBufferLen;
		if (Key.QueryStringValue(NULL, szFileName, &nSize) == ERROR_SUCCESS)
			hResult = S_OK;
		Key.Close();
	}

	return hResult;
}

CGDBEditSourceControl::CGDBEditSourceControl()
{
	CoInitialize(NULL);
	m_pManager = NULL;
	m_pSrcCtrlPvdr = NULL;
}

CGDBEditSourceControl::~CGDBEditSourceControl()
{
	m_pSrcCtrlPvdr = NULL;
	m_pManager = NULL;
	CoUninitialize();
}

bool CGDBEditSourceControl::GetUserName(std::wstring& sUser)
{
	if (m_pSrcCtrlPvdr == NULL)
		return false;

	try
	{
		CComBSTR bstrUser;
		m_pSrcCtrlPvdr->GetLogonUserName(&bstrUser);
		sUser = bstrUser;
		return true;
	}
	catch (_com_error&)
	{
		return false;
	}
}

uint32 CGDBEditSourceControl::GetSupportFlags()
{
	unsigned long dwFlags = 0;
	try
	{
		m_pSrcCtrlPvdr->GetSupportFlags(&dwFlags);
	}
	catch (_com_error&)
	{
	}
	return dwFlags;
}

bool CGDBEditSourceControl::SetParentWindow(void* hWndParent)
{
	try
	{
		m_pSrcCtrlPvdr->SetParentWindow(hWndParent);
		return true;
	}
	catch (_com_error&)
	{
		return false;
	}
}

bool CGDBEditSourceControl::CloseProvider()
{
	m_pSrcCtrlPvdr = NULL;
	theApp.m_dwFlags &= ~OPTION_SOURCE_CONTROL;
	return true;
}

bool CGDBEditSourceControl::AddMultiple(const TFileList& aFiles, const wchar_t* szComment, uint32 dwFlags)
{
	try
	{
		CComSafeArray<BSTR> Array;
		for (uint32 i = 0; i < aFiles.size(); ++i)
			Array.Add(CComBSTR(aFiles[i].c_str()));
		m_pSrcCtrlPvdr->AddMultipleFiles(Array, szComment, dwFlags);
		return true;
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to add files to source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		return false;
	}
}

bool CGDBEditSourceControl::CheckOutForEdit(CGDBEditRecord* pRecord)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return true;

	CComBSTR bstrServer;
	VARIANT_BOOL bExists;
	try
	{
		m_pSrcCtrlPvdr->ExistsLocalOnServer(pRecord->GetFileName(), &bExists);
		if (bExists == VARIANT_FALSE)
			return true;

		m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->CheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
	}
	catch (_com_error&)
	{
		return false;
	}

	theApp.m_GDBEditMgr.GetSettings().WriteString(SOURCECONTROL_SECTION, pRecord->GetFileName(), g_szCheckOut[eCheckOut_Edit]);
	theApp.m_GDBEditMgr.SaveSettings();
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHECKED_OUT, pRecord);
	return true;
}

bool CGDBEditSourceControl::CheckOutForEdit(CGDBEditSchema* pSchema)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return true;

	CComBSTR bstrServer;
	VARIANT_BOOL bExists;
	try
	{
		m_pSrcCtrlPvdr->ExistsLocalOnServer(pSchema->GetFileName(), &bExists);
		if (bExists == VARIANT_FALSE)
			return true;

		m_pSrcCtrlPvdr->MapPathLocalToServer(pSchema->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->CheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
	}
	catch (_com_error&)
	{
		return false;
	}

	theApp.m_GDBEditMgr.GetSettings().WriteString(SOURCECONTROL_SECTION, pSchema->GetFileName(), g_szCheckOut[eCheckOut_Edit]);
	theApp.m_GDBEditMgr.SaveSettings();
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_SCHEMA_CHECKED_OUT, pSchema);
	return true;
}

bool CGDBEditSourceControl::CheckOut(const wchar_t* szFileName)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;
	if (m_pSrcCtrlPvdr == NULL)
		return true;

	CComBSTR bstrServer;
	try
	{
		VARIANT_BOOL bExists;
		m_pSrcCtrlPvdr->ExistsLocalOnServer(szFileName, &bExists);
		if (bExists == VARIANT_FALSE)
			return true;
		m_pSrcCtrlPvdr->MapPathLocalToServer(szFileName, &bstrServer);
		m_pSrcCtrlPvdr->CheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
	}
	catch (_com_error&)
	{
		return false;
	}
	return true;
}

bool CGDBEditSourceControl::CheckOutMultiple(const TFileList& aFiles, const wchar_t* szComment, uint32 dwFlags)
{
	if (aFiles.empty())
		return true;

	try
	{
		CComSafeArray<BSTR> Array;
		for (uint32 i = 0; i < aFiles.size(); ++i)
		{
			CComBSTR bstrServer;
			m_pSrcCtrlPvdr->MapPathLocalToServer(aFiles[i].c_str(), &bstrServer);
			Array.Add(bstrServer);
		}
		m_pSrcCtrlPvdr->CheckOutMultipleFiles(Array, szComment, dwFlags);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to check out files from source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		return false;
	}

	for (uint32 i = 0; i < aFiles.size(); ++i)
		theApp.m_GDBEditMgr.GetSettings().WriteString(SOURCECONTROL_SECTION, aFiles[i].c_str(), g_szCheckOut[eCheckOut_Edit]);
	theApp.m_GDBEditMgr.SaveSettings();
	return true;
}

bool CGDBEditSourceControl::CheckOutForDelete(CGDBEditRecord* pRecord)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	CComBSTR bstrServer;
	unsigned long dwFlags = 0;
	try
	{
		m_pSrcCtrlPvdr->GetSupportFlags(&dwFlags);
	}
	catch (_com_error&)
	{
		return false;
	}

	if (dwFlags & eSupportFlags_ChangeSets)
	{
		try
		{
			m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
			m_pSrcCtrlPvdr->DeleteSingleFile((const wchar_t*)bstrServer, 0);
		}
		catch (_com_error&)
		{
			return false;
		}

#line 785
		g_UndoMgr.BeginGroup(__FILE__, __LINE__);
		if (theApp.m_GDBEditMgr.DeleteRecord(pRecord, true))
		{
			CString sText;
			sText.Format(L"[%s]\tRecord Deleted", pRecord->GetName());
			g_UndoMgr.AcceptGroup(sText);
		}
		else
			g_UndoMgr.CancelGroup();
	}
	else
	{
		try
		{
			m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
			m_pSrcCtrlPvdr->CheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
		}
		catch (_com_error&)
		{
			return false;
		}

		if (dwFlags & eSupportFlags_ServerDelete)
		{
			theApp.m_GDBEditMgr.GetSettings().WriteString(SOURCECONTROL_SECTION, pRecord->GetFileName(), g_szCheckOut[eCheckOut_Delete]);
			theApp.m_GDBEditMgr.SaveSettings();
			theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHECKED_OUT_DELETE, pRecord);
		}
		else
		{
#line 819
			g_UndoMgr.BeginGroup(__FILE__, __LINE__);
			if (theApp.m_GDBEditMgr.DeleteRecord(pRecord, true))
			{
				CString sText;
				sText.Format(L"[%s]\tRecord Deleted", pRecord->GetName());
				g_UndoMgr.AcceptGroup(sText);
			}
			else
				g_UndoMgr.CancelGroup();
		}
	}
	return true;
}

bool CGDBEditSourceControl::CheckOutForDelete(CGDBEditCategory* pCategory)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	if (pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
	{
		CString sText;
		sText.LoadString(IDS_DELETE_SYSTEM_CATEGORY);
		if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Delete System Category", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDNO)
			return false;
	}

	CComBSTR bstrServer;
	unsigned long dwFlags = 0;
	try
	{
		m_pSrcCtrlPvdr->GetSupportFlags(&dwFlags);
	}
	catch (_com_error&)
	{
		return false;
	}

	if (dwFlags & eSupportFlags_ChangeSets)
	{
		try
		{
			m_pSrcCtrlPvdr->MapPathLocalToServer(pCategory->GetFileName(), &bstrServer);
			m_pSrcCtrlPvdr->DeleteSingleFile((const wchar_t*)bstrServer, 0);
		}
		catch (_com_error&)
		{
			return false;
		}

#line 877
		g_UndoMgr.BeginGroup(__FILE__, __LINE__);
		if (theApp.m_GDBEditMgr.DeleteCategory(pCategory, false))
		{
			CString sText;
			sText.Format(L"[%s]\tCategory Deleted", pCategory->GetName());
			g_UndoMgr.AcceptGroup(sText);
		}
		else
			g_UndoMgr.CancelGroup();
	}
	else
	{
		try
		{
			m_pSrcCtrlPvdr->MapPathLocalToServer(pCategory->GetFileName(), &bstrServer);
			m_pSrcCtrlPvdr->CheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
		}
		catch (_com_error&)
		{
			return false;
		}

		if (dwFlags & eSupportFlags_ServerDelete)
		{
			theApp.m_GDBEditMgr.GetSettings().WriteString(SOURCECONTROL_SECTION, pCategory->GetFileName(), g_szCheckOut[eCheckOut_Delete]);
			theApp.m_GDBEditMgr.SaveSettings();
			theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_CHECKED_OUT_DELETE, pCategory);
		}
		else
		{
#line 911
			g_UndoMgr.BeginGroup(__FILE__, __LINE__);
			if (theApp.m_GDBEditMgr.DeleteCategory(pCategory, false))
			{
				CString sText;
				sText.Format(L"[%s]\tCategory Deleted", pCategory->GetName());
				g_UndoMgr.AcceptGroup(sText);
			}
			else
				g_UndoMgr.CancelGroup();
		}
	}
	return true;
}

bool CGDBEditSourceControl::RemoveFromCheckOutList(const wchar_t* szLocalFile)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

#line 970
	LTASSERT(szLocalFile, "CGDBEditSourceControl::RemoveFromCheckOutList");
	if (!szLocalFile)
		return false;

	CComBSTR bstrServer;
	try
	{
		m_pSrcCtrlPvdr->MapPathLocalToServer(szLocalFile, &bstrServer);
	}
	catch (_com_error&)
	{
		return false;
	}

	theApp.m_GDBEditMgr.GetSettings().DeleteKey(SOURCECONTROL_SECTION, szLocalFile);
	theApp.m_GDBEditMgr.SaveSettings();
	return true;
}

bool CGDBEditSourceControl::CheckInMultiple(const TFileList& aFiles, const wchar_t* szComment, uint32 dwFlags)
{
	try
	{
		CComSafeArray<BSTR> Array;
		for (uint32 i = 0; i < aFiles.size(); ++i)
		{
			CComBSTR bstrServer;
			m_pSrcCtrlPvdr->MapPathLocalToServer(aFiles[i].c_str(), &bstrServer);
			Array.Add(bstrServer);
		}
		m_pSrcCtrlPvdr->CheckInMultipleFiles(Array, szComment, dwFlags);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to check in files to source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		return false;
	}

	for (uint32 i = 0; i < aFiles.size(); ++i)
		RemoveFromCheckOutList(aFiles[i].c_str());
	return true;
}

bool CGDBEditSourceControl::CheckIn(const wchar_t* szFileName)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(szFileName, &bstrServer);
		m_pSrcCtrlPvdr->CheckInSingleFile((const wchar_t*)bstrServer, L"", 0);
		return true;
	}
	catch (_com_error&)
	{
		return false;
	}
}

bool CGDBEditSourceControl::UndoCheckOutMultiple(const TFileList& aFiles, const wchar_t* szComment, uint32 dwFlags)
{
	try
	{
		CComSafeArray<BSTR> Array;
		for (uint32 i = 0; i < aFiles.size(); ++i)
		{
			CComBSTR bstrServer;
			m_pSrcCtrlPvdr->MapPathLocalToServer(aFiles[i].c_str(), &bstrServer);
			Array.Add(bstrServer);
		}
		m_pSrcCtrlPvdr->UndoCheckOutMultipleFiles(Array, szComment, dwFlags);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to undo check out files to source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		return false;
	}

	for (uint32 i = 0; i < aFiles.size(); ++i)
		RemoveFromCheckOutList(aFiles[i].c_str());
	return true;
}

bool CGDBEditSourceControl::UndoCheckOut(CGDBEditRecord* pRecord)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->UndoCheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
	}
	catch (_com_error&)
	{
		return false;
	}

	RemoveFromCheckOutList(pRecord->GetFileName());
	pRecord->LoadFromFile();
	pRecord->ResolveParentRecord();
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_UNDO_CHECK_OUT, pRecord);
	return true;
}

bool CGDBEditSourceControl::UndoCheckOut(CGDBEditCategory* pCategory)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(pCategory->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->UndoCheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
	}
	catch (_com_error&)
	{
		return false;
	}

	const wchar_t* szFile = pCategory->GetFileName();
	RemoveFromCheckOutList(szFile);
	pCategory->LoadFromFile();
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_UNDO_CHECK_OUT, pCategory);
	return true;
}

bool CGDBEditSourceControl::UndoCheckOut(const wchar_t* szFileName)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(szFileName, &bstrServer);
		m_pSrcCtrlPvdr->UndoCheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
		return true;
	}
	catch (_com_error&)
	{
		return false;
	}
}

bool CGDBEditSourceControl::GetLatest(CGDBEditRecord* pRecord)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->GetLatestVersionSingleFile((const wchar_t*)bstrServer, 0);
	}
	catch (_com_error&)
	{
		return false;
	}

	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_GET_LATEST, pRecord);
	return true;
}

bool CGDBEditSourceControl::GetLatest(CGDBEditCategory* pCategory)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(pCategory->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->GetLatestVersionSingleFile((const wchar_t*)bstrServer, 0);
	}
	catch (_com_error&)
	{
		return false;
	}

	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_GET_LATEST, pCategory);
	return true;
}

int CGDBEditSourceControl::GetCheckOut(const wchar_t* szFileName)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return CHECKOUT_UNKNOWN;

	CComBSTR bstrServer;
	VARIANT_BOOL bCheckedOut;
	try
	{
		m_pSrcCtrlPvdr->MapPathLocalToServer(szFileName, &bstrServer);
		m_pSrcCtrlPvdr->FileCheckedOutByThisUser(szFileName, &bCheckedOut);
		if (bCheckedOut == VARIANT_FALSE)
			return CHECKOUT_NONE;
	}
	catch (_com_error&)
	{
		return CHECKOUT_UNKNOWN;
	}

	std::wstring sReason;
	bool bFound = theApp.m_GDBEditMgr.GetSettings().ReadString(SOURCECONTROL_SECTION, szFileName, sReason);
	if (!bFound)
		return CHECKOUT_EDIT;
	if (LTStrIEquals(sReason.c_str(), g_szCheckOut[eCheckOut_Delete]))
		return CHECKOUT_DELETE;
	return CHECKOUT_EDIT;
}

int CGDBEditSourceControl::GetStatus(const wchar_t* szFileName)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return STATUS_UNKNOWN;

	CComBSTR bstrServer;
	try
	{
		VARIANT_BOOL bExists;
		m_pSrcCtrlPvdr->ExistsLocalOnServer(szFileName, &bExists);
		if (bExists == VARIANT_FALSE)
			return STATUS_NOT_MANAGED;

		unsigned long dwStatus;
		m_pSrcCtrlPvdr->MapPathLocalToServer(szFileName, &bstrServer);
		m_pSrcCtrlPvdr->GetFileStatus((const wchar_t*)bstrServer, &dwStatus);
		if (dwStatus & eStatusFlags_CheckedOut_ThisUser)
			return STATUS_CHECKED_OUT;
		if (dwStatus & eStatusFlags_CheckedOut_OtherUser)
			return STATUS_CHECKED_OUT_OTHER_USER;
		if (dwStatus & eStatusFlags_CheckedOut)
			return STATUS_CHECKED_OUT;
		return STATUS_AVAILABLE;
	}
	catch (_com_error&)
	{
		return STATUS_UNKNOWN;
	}
}

bool CGDBEditSourceControl::IsCheckedOutToThisUser(const wchar_t* wszPath)
{
#line 1604
	LTASSERT(wszPath, "CGDBEditSourceControl::IsCheckedOutToThisUser");
	if (!wszPath || !wszPath[0])
		return false;

	try
	{
		VARIANT_BOOL bResult;
		m_pSrcCtrlPvdr->FileCheckedOutByThisUser(wszPath, &bResult);
		if (bResult == VARIANT_TRUE)
			return true;
	}
	catch (_com_error&)
	{
	}
	return false;
}

bool CGDBEditSourceControl::IsUnderSourceControl(const wchar_t* wszPath)
{
#line 1658
	LTASSERT(wszPath, "CGDBEditSourceControl::IsUnderSourceControl");
	if (!wszPath || !wszPath[0])
		return false;

	try
	{
		VARIANT_BOOL bResult;
		m_pSrcCtrlPvdr->ExistsLocalOnServer(wszPath, &bResult);
		if (bResult == VARIANT_TRUE)
			return true;
	}
	catch (_com_error&)
	{
	}
	return false;
}

bool CGDBEditSourceControl::Rename(CGDBEditRecord* pRecord, const wchar_t* szName)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return false;

	std::wstring sName = szName;
	sName += L".record";
	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->RenameServerFile((const wchar_t*)bstrServer, sName.c_str());
	}
	catch (_com_error&)
	{
		return false;
	}
	return true;
}

bool CGDBEditSourceControl::DeleteMultiple(const TFileList& aFiles, uint32 dwFlags)
{
	try
	{
		CComSafeArray<BSTR> Array;
		for (uint32 i = 0; i < aFiles.size(); ++i)
		{
			CComBSTR bstrServer;
			m_pSrcCtrlPvdr->MapPathLocalToServer(aFiles[i].c_str(), &bstrServer);
			Array.Add(bstrServer);
		}
		m_pSrcCtrlPvdr->DeleteMultipleFiles(Array, dwFlags);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to delete files from source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		return false;
	}

	for (uint32 i = 0; i < aFiles.size(); ++i)
		RemoveFromCheckOutList(aFiles[i].c_str());
	return true;
}

bool CGDBEditSourceControl::Sync(const wchar_t* szPath, bool bRefresh)
{
	std::wstring sPath;
	if (szPath && szPath[0])
		sPath = szPath;
	else
	{
		if (!theApp.m_GDBEditMgr.m_sDirectory.c_str()[0])
			return false;
		sPath = theApp.m_GDBEditMgr.m_sDirectory.c_str();
	}

	theApp.m_dwFlags |= OPTION_MOVING;
	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(sPath.c_str(), &bstrServer);
		m_pSrcCtrlPvdr->GetLatestVersionSingleFile((const wchar_t*)bstrServer, eSourceControlFlags_Synchronize);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to get the latest version of files from source control.\n\n%s\n\n%s", (const wchar_t*)Error.Description(), (LPCTSTR)MPW2CT(sPath.c_str()));
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		theApp.m_dwFlags &= ~OPTION_MOVING;
		if (bRefresh)
			theApp.m_GDBEditMgr.Refresh();
		return false;
	}
	theApp.m_dwFlags &= ~OPTION_MOVING;

	if (bRefresh)
		theApp.m_GDBEditMgr.Refresh();
	return true;
}

bool CGDBEditSourceControl::GetLatest(const wchar_t* szPath)
{
	std::wstring sPath;
	if (szPath && szPath[0])
		sPath = szPath;
	else
	{
		if (!theApp.m_GDBEditMgr.m_sDirectory.c_str()[0])
			return false;
		sPath = theApp.m_GDBEditMgr.m_sDirectory.c_str();
	}

	theApp.m_dwFlags |= OPTION_MOVING;
	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(sPath.c_str(), &bstrServer);
		m_pSrcCtrlPvdr->GetLatestVersionSingleFile((const wchar_t*)bstrServer, 0);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to get the latest version of files from source control.\n\n%s\n\n%s", (const wchar_t*)Error.Description(), (LPCTSTR)MPW2CT(sPath.c_str()));
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		theApp.m_dwFlags &= ~OPTION_MOVING;
		theApp.m_GDBEditMgr.Refresh();
		return false;
	}
	theApp.m_dwFlags &= ~OPTION_MOVING;

	theApp.m_GDBEditMgr.Refresh();
	return true;
}

bool CGDBEditSourceControl::Move(CGDBEditRecord* pRecord, CGDBEditCategory* pDest)
{
#line 2224
	LTASSERT(pRecord, "CGDBEditSourceControl::Move");
	if (!pRecord)
		return false;

	LTASSERT(m_pSrcCtrlPvdr != NULL, "CGDBEditSourceControl::Move");
	if (m_pSrcCtrlPvdr == NULL)
		return false;

	if (!pRecord->GetFileName() || !pRecord->GetFileName()[0])
		return false;
	if (!pDest->GetFileName() || !pDest->GetFileName()[0])
		return false;

	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	wchar_t szPath[1024];
	_wsplitpath(pDest->GetFileName(), szDrive, szDir, NULL, NULL);
	_wmakepath(szPath, szDrive, szDir, NULL, NULL);

	CComBSTR bstrDest;
	CComBSTR bstrServer;
	CComBSTR bstrResult;
	try
	{
		m_pSrcCtrlPvdr->MapPathLocalToServer(szPath, &bstrDest);
		m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->MoveServerFile((const wchar_t*)bstrServer, (const wchar_t*)bstrDest, 0, &bstrResult);
		pRecord->m_sFileName = bstrResult;
		return true;
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to move the file in source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		return false;
	}
}

// Forget the files that are no longer checked out
bool CGDBEditSourceControl::Refresh()
{
	CUnicodeFileParse_ReadWrite::TSectionList::iterator itSection = std::find(theApp.m_GDBEditMgr.GetSettings().m_Sections.begin(), theApp.m_GDBEditMgr.GetSettings().m_Sections.end(), SOURCECONTROL_SECTION);
	if (itSection != theApp.m_GDBEditMgr.GetSettings().m_Sections.end())
	{
		CUnicodeFileParse_ReadWrite::TKeyList& aKeys = itSection->m_Keys;
		for (int i = (int)aKeys.size() - 1; i >= 0; --i)
		{
			CComBSTR bstrServer;
			try
			{
				unsigned long dwStatus;
				m_pSrcCtrlPvdr->MapPathLocalToServer(aKeys[i].m_sName.c_str(), &bstrServer);
				m_pSrcCtrlPvdr->GetFileStatus((const wchar_t*)bstrServer, &dwStatus);
				if (!(dwStatus & eStatusFlags_CheckedOut))
					theApp.m_GDBEditMgr.GetSettings().DeleteKey(SOURCECONTROL_SECTION, aKeys[i].m_sName.c_str());
			}
			catch (_com_error&)
			{
				theApp.m_GDBEditMgr.GetSettings().DeleteKey(SOURCECONTROL_SECTION, aKeys[i].m_sName.c_str());
			}
		}
		theApp.m_GDBEditMgr.SaveSettings();
	}
	return true;
}

bool CGDBEditSourceControl::CanFileBeCheckedOut(const wchar_t* wszFile)
{
#line 2355
	LTASSERT(wszFile, "CGDBEditSourceControl::CanFileBeCheckedOut");
	if (!wszFile)
		return false;

	if (!*wszFile)
		return false;
	bool bMissing = (::GetFileAttributes(wszFile) == INVALID_FILE_ATTRIBUTES);
	if (bMissing)
		return false;

	CComBSTR bstrServer;
	try
	{
		unsigned long dwStatus;
		m_pSrcCtrlPvdr->MapPathLocalToServer(wszFile, &bstrServer);
		m_pSrcCtrlPvdr->GetFileStatus((const wchar_t*)bstrServer, &dwStatus);
		if (!(dwStatus & eStatusFlags_CheckedOut_OtherUser))
			return true;
	}
	catch (_com_error&)
	{
	}
	return false;
}

bool CGDBEditSourceControl::GetCheckOutComment(const wchar_t* wszLocalFile, const wchar_t* wszUser, std::wstring& sComment)
{
#line 2422
	LTASSERT(wszLocalFile, "CGDBEditSourceControl::GetCheckOutComment");
	if (!wszLocalFile)
		return false;

	LTASSERT(wszUser, "CGDBEditSourceControl::GetCheckOutComment");
	if (!wszUser)
		return false;

	sComment.resize(0);
	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(wszLocalFile, &bstrServer);
		CComBSTR bstrComment;
		m_pSrcCtrlPvdr->GetCheckOutComment((const wchar_t*)bstrServer, wszUser, &bstrComment);
		sComment = bstrComment;
		return true;
	}
	catch (_com_error&)
	{
		return false;
	}
}

bool CGDBEditSourceControl::Init()
{
	CloseProvider();

	if (m_pManager == NULL)
	{
		HRESULT hResult = m_pManager.CreateInstance(__uuidof(SourceControlManager));
		if (FAILED(hResult))
		{
			CString sError;
			sError.Format(SOURCECONTROL_CONNECT_ERROR);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Source Control Error", MB_OK | MB_ICONERROR);
			return false;
		}
	}

	// The project does not need to use source control
	if (m_ProviderID == GUID_NULL)
		return true;

	if (theApp.m_bSilent)
		m_pManager->GetDefaultProvider(&m_ProviderID);

	// See if the provider is installed, the user can select another one
	LPOLESTR szProgID = NULL;
	HRESULT hResult = ProgIDFromCLSID(m_ProviderID, &szProgID);
	if (szProgID)
	{
		CoTaskMemFree(szProgID);
		szProgID = NULL;
	}
	if (FAILED(hResult))
	{
		m_pManager->GetDefaultProvider(&m_ProviderID);

		hResult = ProgIDFromCLSID(m_ProviderID, &szProgID);
		if (szProgID)
		{
			CoTaskMemFree(szProgID);
			szProgID = NULL;
		}
		if (FAILED(hResult))
		{
			CString sError;
			sError.Format(SOURCECONTROL_CONNECT_ERROR);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Source Control Error", MB_OK | MB_ICONERROR);
			return false;
		}
	}

	// Both retries are jumps in the original: a loop gives other code. The names of the labels are ours.
	bool bRetry = false;
	IMPVersionPtr pVersion;
Connect:
	try
	{
		m_pSrcCtrlPvdr.CreateInstance(m_ProviderID);

		// The module could be an old one
		pVersion = m_pSrcCtrlPvdr;
		if (pVersion == NULL)
		{
			wchar_t szModule[MAX_PATH];
			LTStrClear(szModule);
			GetModuleFileNameFromCLSID(m_ProviderID, szModule, MAX_PATH);
			wchar_t szApp[MAX_PATH];
			LTStrClear(szApp);
			GetModuleFileName(GetModuleHandle(NULL), szApp, MAX_PATH);

			CString sError;
			sError.Format(L"Failed to query IMPVersion interface.\n\nPlease make sure you have the latest source control DLLs.  Source control modules may not have been installed.  Please run 'Monolith COM install.bat' to register the COM components required to run source control integration.\n\nFile:   \t%s\n\nFile:   \t%s\n\n", szApp, szModule);
			AfxGetMainWnd()->MessageBox(sError, L"Source Control Error", MB_OK | MB_ICONERROR);
			_com_issue_error(E_FAIL);
		}

		long nVersion = 0;
		pVersion->GetVersion((GUID*)&__uuidof(ISourceControlProvider), &nVersion);
		if (nVersion != MPSourceControlProvider_Version)
		{
			wchar_t szModule[MAX_PATH];
			LTStrClear(szModule);
			GetModuleFileNameFromCLSID(m_ProviderID, szModule, MAX_PATH);
			wchar_t szApp[MAX_PATH];
			LTStrClear(szApp);
			GetModuleFileName(GetModuleHandle(NULL), szApp, MAX_PATH);

			CString sError;
			sError.Format(L"Source Control ISourceControlProvider interface version mismatch!\n\nPlease make sure you have the latest source control DLLs.  Source control modules may not have been installed.  Please run 'Monolith COM install.bat' to register the COM components required to run source control integration.\n\nFile:   \t%s\nVersion:\t0x%.8X\n\nFile:   \t%s\nVersion:\t0x%.8X\n\n", szApp, MPSourceControlProvider_Version, szModule, nVersion);
			AfxGetMainWnd()->MessageBox(sError, L"Source Control Error", MB_OK | MB_ICONERROR);
			_com_issue_error(E_FAIL);
		}

		bool bForceAsk = theApp.GetProfileInt(L"Source Control", L"WorkOffline.Dialog.ForceAsk", 0) != 0;
		theApp.WriteProfileInt(L"Source Control", L"WorkOffline.Dialog.ForceAsk", 0);

		long nFlags = 0;
		if (bForceAsk)
			nFlags |= eSourceControlFlags_ForcePrompts;
		m_pSrcCtrlPvdr->Create(AfxGetMainWnd()->GetSafeHwnd(), nFlags, m_sDatabase.c_str());
	}
	catch (_com_error& Error)
	{
		m_pSrcCtrlPvdr = NULL;

		if (Error.Error() == E_SC_WORKOFFLINE)
		{
			try
			{
				m_pManager->GetDefaultProvider(&m_ProviderID);
				goto Connect;
			}
			catch (_com_error& SelectError)
			{
				((CBaseFrame*)AfxGetMainWnd())->MessageBox(SelectError.Description(), L"Source Control Error", MB_OK | MB_ICONERROR);
				return false;
			}
		}

		if (Error.Description().length() == 0)
		{
			CString sError;
			sError.Format(SOURCECONTROL_CONNECT_ERROR);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Source Control Error", MB_OK | MB_ICONERROR);
		}
		else
		{
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(Error.Description(), L"Source Control Error", MB_OK | MB_ICONERROR);
		}

		if (!bRetry)
		{
			m_pManager->GetDefaultProvider(&m_ProviderID);
			bRetry = true;
			goto Connect;
		}

		return false;
	}

	// Open the database, the user can select another one
LogOn:
	try
	{
		m_pSrcCtrlPvdr->LogOn(m_sDatabase.c_str(), 0);
	}
	catch (_com_error&)
	{
		try
		{
			CComBSTR bstrDatabase;
			m_pSrcCtrlPvdr->BrowseForDatabase(&bstrDatabase);
			m_sDatabase = bstrDatabase;
			goto LogOn;
		}
		catch (_com_error&)
		{
			return false;
		}
	}

	// All our changes are in one change set
	if (GetSupportFlags() & eSupportFlags_ChangeSets)
	{
		m_bChangeSet = true;
		try
		{
			m_pSrcCtrlPvdr->CreateChangeSet(L"GDBEdit", L"Change set created by GDBEdit", 1);
			m_pSrcCtrlPvdr->EnableChangeSet(VARIANT_TRUE);
		}
		catch (_com_error&)
		{
			m_bChangeSet = false;
		}
	}
	else
	{
		m_bChangeSet = false;
	}

	if (GetSupportFlags() & (eSupportFlags_GetLatestVersion | eSupportFlags_Synchronize))
	{
		CSourceControlSyncDlg Dlg;
		switch (Dlg.DoModal())
		{
		case IDOK:
			Sync(NULL, false);
			break;
		}
	}

	theApp.m_dwFlags |= OPTION_SOURCE_CONTROL;
	return true;
}

int CGDBEditSourceControl::GetCheckOut(CGDBEditRecord* pRecord)
{
	return GetCheckOut(pRecord->GetFileName());
}

int CGDBEditSourceControl::GetCheckOut(CGDBEditCategory* pCategory)
{
	return GetCheckOut(pCategory->GetFileName());
}

bool CGDBEditSourceControl::IsCheckedOutToThisUser(CGDBEditRecord* pRecord)
{
#line 1574
	LTASSERT(pRecord, "CGDBEditSourceControl::IsCheckedOutToThisUser");
	if (!pRecord)
		return false;
	return IsCheckedOutToThisUser(pRecord->GetFileName());
}

bool CGDBEditSourceControl::IsCheckedOutToThisUser(CGDBEditCategory* pCategory)
{
#line 1584
	LTASSERT(pCategory, "CGDBEditSourceControl::IsCheckedOutToThisUser");
	if (!pCategory)
		return false;
	return IsCheckedOutToThisUser(pCategory->GetFileName());
}

bool CGDBEditSourceControl::IsCheckedOutToThisUser(CGDBEditSchema* pSchema)
{
#line 1594
	LTASSERT(pSchema, "CGDBEditSourceControl::IsCheckedOutToThisUser");
	if (!pSchema)
		return false;
	return IsCheckedOutToThisUser(pSchema->GetFileName());
}

bool CGDBEditSourceControl::IsUnderSourceControl(CGDBEditRecord* pRecord)
{
#line 1628
	LTASSERT(pRecord, "CGDBEditSourceControl::IsUnderSourceControl");
	if (!pRecord)
		return false;
	return IsUnderSourceControl(pRecord->GetFileName());
}

bool CGDBEditSourceControl::IsUnderSourceControl(CGDBEditCategory* pCategory)
{
#line 1638
	LTASSERT(pCategory, "CGDBEditSourceControl::IsUnderSourceControl");
	if (!pCategory)
		return false;
	return IsUnderSourceControl(pCategory->GetFileName());
}

bool CGDBEditSourceControl::IsUnderSourceControl(CGDBEditSchema* pSchema)
{
#line 1648
	LTASSERT(pSchema, "CGDBEditSourceControl::IsUnderSourceControl");
	if (!pSchema)
		return false;
	return IsUnderSourceControl(pSchema->GetFileName());
}

bool CGDBEditSourceControl::IsCheckedOutForDelete(CGDBEditRecord* pRecord)
{
	if (!pRecord)
		return false;

	std::wstring sReason;
	if (theApp.m_GDBEditMgr.GetSettings().ReadString(SOURCECONTROL_SECTION, pRecord->GetFileName(), sReason))
	{
		if (LTStrIEquals(sReason.c_str(), g_szCheckOut[eCheckOut_Delete]))
			return IsCheckedOutToThisUser(pRecord);
	}
	for (CGDBEditCategory* pCategory = pRecord->m_pParent; pCategory; pCategory = pCategory->m_pParent)
	{
		if (theApp.m_GDBEditMgr.GetSettings().ReadString(SOURCECONTROL_SECTION, pCategory->GetFileName(), sReason))
		{
			if (LTStrIEquals(sReason.c_str(), g_szCheckOut[eCheckOut_Delete]))
				return IsCheckedOutToThisUser(pCategory);
		}
	}
	return false;
}

bool CGDBEditSourceControl::IsCheckedOutForDelete(CGDBEditCategory* pCategory)
{
	if (!pCategory)
		return false;

	std::wstring sReason;
	for (; pCategory; pCategory = pCategory->m_pParent)
	{
		if (theApp.m_GDBEditMgr.GetSettings().ReadString(SOURCECONTROL_SECTION, pCategory->GetFileName(), sReason))
		{
			if (LTStrIEquals(sReason.c_str(), g_szCheckOut[eCheckOut_Delete]))
				return IsCheckedOutToThisUser(pCategory);
		}
	}
	return false;
}

bool CGDBEditSourceControl::CanChildrenBeCheckedOut(CGDBEditCategory* pCategory)
{
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if (FileExists(pCategory->m_aRecords[i]->GetFileName()))
		{
			if (!CanFileBeCheckedOut(pCategory->m_aRecords[i]->GetFileName()))
				return false;
		}
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!CanChildrenBeCheckedOut(pCategory->m_aCategories[i]))
			return false;
	}
	return true;
}

// The files that are checked out, and those that are not under source control yet
struct SSchemaContext
{
	SSchemaContext(CGDBEditSourceControl* pSourceControl, CGDBEditSourceControl::TSchemaList* pCheckedOut, CGDBEditSourceControl::TSchemaList* pNew) : m_pSourceControl(pSourceControl), m_pCheckedOut(pCheckedOut), m_pNew(pNew) {}
	CGDBEditSourceControl*					m_pSourceControl;
	CGDBEditSourceControl::TSchemaList*		m_pCheckedOut;
	CGDBEditSourceControl::TSchemaList*		m_pNew;
};

struct SRecordContext
{
	SRecordContext(CGDBEditSourceControl* pSourceControl, CGDBEditSourceControl::TRecordList* pCheckedOut, CGDBEditSourceControl::TRecordList* pNew) : m_pSourceControl(pSourceControl), m_pCheckedOut(pCheckedOut), m_pNew(pNew) {}
	CGDBEditSourceControl*					m_pSourceControl;
	CGDBEditSourceControl::TRecordList*		m_pCheckedOut;
	CGDBEditSourceControl::TRecordList*		m_pNew;
};

struct SCategoryContext
{
	SCategoryContext(CGDBEditSourceControl* pSourceControl, CGDBEditSourceControl::TCategoryList* pCheckedOut, CGDBEditSourceControl::TCategoryList* pNew) : m_pSourceControl(pSourceControl), m_pCheckedOut(pCheckedOut), m_pNew(pNew) {}
	CGDBEditSourceControl*					m_pSourceControl;
	CGDBEditSourceControl::TCategoryList*	m_pCheckedOut;
	CGDBEditSourceControl::TCategoryList*	m_pNew;
};

static bool CollectSchemas(CGDBEditSchema* pSchema, void* pUser)
{
	SSchemaContext* pContext = (SSchemaContext*)pUser;
	CGDBEditSourceControl::TSchemaList* pNew = pContext->m_pNew;
	CGDBEditSourceControl::TSchemaList* pCheckedOut = pContext->m_pCheckedOut;
	if (pContext->m_pSourceControl->IsCheckedOutToThisUser(pSchema))
		pCheckedOut->push_back(pSchema);
	if (pNew && !pContext->m_pSourceControl->IsUnderSourceControl(pSchema))
		pNew->push_back(pSchema);
	return true;
}

static bool CollectRecords(CGDBEditRecord* pRecord, void* pUser)
{
	SRecordContext* pContext = (SRecordContext*)pUser;
	CGDBEditSourceControl::TRecordList* pNew = pContext->m_pNew;
	CGDBEditSourceControl::TRecordList* pCheckedOut = pContext->m_pCheckedOut;
	if (pContext->m_pSourceControl->IsCheckedOutToThisUser(pRecord))
		pCheckedOut->push_back(pRecord);
	if (pNew && !pContext->m_pSourceControl->IsUnderSourceControl(pRecord))
		pNew->push_back(pRecord);
	return true;
}

static bool CollectCategories(CGDBEditCategory* pCategory, void* pUser)
{
	SCategoryContext* pContext = (SCategoryContext*)pUser;
	CGDBEditSourceControl::TCategoryList* pNew = pContext->m_pNew;
	CGDBEditSourceControl::TCategoryList* pCheckedOut = pContext->m_pCheckedOut;
	if (pContext->m_pSourceControl->IsCheckedOutToThisUser(pCategory))
		pCheckedOut->push_back(pCategory);
	if (pNew && !pContext->m_pSourceControl->IsUnderSourceControl(pCategory))
		pNew->push_back(pCategory);
	return true;
}

bool CGDBEditSourceControl::CanCategoryBeCheckedOut(CGDBEditCategory* pCategory)
{
#line 2306
	LTASSERT(pCategory, "CGDBEditSourceControl::CanCategoryBeCheckedOut");
	if (!pCategory)
		return false;

	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;

	if (pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
	{
		if (!FileExists(pCategory->GetFileName()))
			return true;
		return CanFileBeCheckedOut(pCategory->GetFileName());
	}
	return CanChildrenBeCheckedOut(pCategory) ? true : false;
}

// Make the folders of a file on the server
bool CGDBEditSourceControl::CreateFolders(const wchar_t* szFileName)
{
	std::vector<std::wstring> aParts;
	TokenizeString(szFileName, aParts, L"\\/");
	try
	{
		std::wstring sPath;
		std::wstring sParent;
		VARIANT_BOOL bExists;
		uint32 i;
		for (i = 0; i < aParts.size() - 1; ++i)
		{
			sPath += aParts[i];
			sPath += L"\\";
			sParent = sPath;
			m_pSrcCtrlPvdr->ExistsLocalOnServer(sPath.c_str(), &bExists);
			if (bExists == VARIANT_TRUE)
				break;
		}
		for (++i; i < aParts.size() - 1; ++i)
		{
			sPath += aParts[i];
			sPath += L"\\";
			m_pSrcCtrlPvdr->ExistsLocalOnServer(sPath.c_str(), &bExists);
			if (bExists == VARIANT_FALSE)
			{
				CComBSTR bstrParent;
				m_pSrcCtrlPvdr->MapPathLocalToServer(sParent.c_str(), &bstrParent);
				m_pSrcCtrlPvdr->CreateFolder((const wchar_t*)bstrParent, aParts[i].c_str(), L"", 0);
			}
			sParent = sPath;
		}
	}
	catch (_com_error&)
	{
		return false;
	}
	return true;
}

// Check in the folders of a file that exist only for this user
bool CGDBEditSourceControl::CheckInFolders(const wchar_t* szFileName)
{
	std::vector<std::wstring> aParts;
	TokenizeString(szFileName, aParts, L"\\/");
	try
	{
		std::wstring sPath;
		for (uint32 i = 0; i < aParts.size() - 1; ++i)
		{
			sPath += aParts[i];
			sPath += L"\\";

			VARIANT_BOOL bExists;
			m_pSrcCtrlPvdr->ExistsLocalOnServer(sPath.c_str(), &bExists);
			if (bExists == VARIANT_TRUE)
			{
				CComBSTR bstrServer;
				m_pSrcCtrlPvdr->MapPathLocalToServer(sPath.c_str(), &bstrServer);
				unsigned long dwStatus = 0;
				m_pSrcCtrlPvdr->GetFileStatus((const wchar_t*)bstrServer, &dwStatus);
				if (dwStatus & eStatusFlags_Imported)
					m_pSrcCtrlPvdr->CheckInSingleFile((const wchar_t*)bstrServer, L"", 0);
			}
		}
	}
	catch (_com_error&)
	{
		return false;
	}
	return true;
}

bool CGDBEditSourceControl::GetCategoryFiles(CGDBEditCategory* pCategory, TFileList& aFiles, TRecordList& aRecords)
{
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if (FileExists(pCategory->m_aRecords[i]->GetFileName()) && IsUnderSourceControl(pCategory->m_aRecords[i]))
		{
			aFiles.push_back(pCategory->m_aRecords[i]->GetFileName());
			aRecords.push_back(pCategory->m_aRecords[i]);
		}
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		GetCategoryFiles(pCategory->m_aCategories[i], aFiles, aRecords);
	return true;
}

bool CGDBEditSourceControl::CheckIn(CGDBEditRecord* pRecord)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	theApp.m_GDBEditMgr.SaveRecord(pRecord, true);

	switch (GetCheckOut(pRecord->GetFileName()))
	{
	case CHECKOUT_DELETE:
		try
		{
			CComBSTR bstrServer;
			m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
			m_pSrcCtrlPvdr->DeleteSingleFile((const wchar_t*)bstrServer, 0);
		}
		catch (_com_error& Error)
		{
			// (this code of the server gives no message)
			if (Error.Error() != 0x80040206)
			{
				CString sText;
				sText.Format(L"Failed to delete files from source control.\n\n%s", (const wchar_t*)Error.Description());
				((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
			}
			return false;
		}
		return theApp.m_GDBEditMgr.DeleteRecord(pRecord, true);
	}

	// The file has the old name of a renamed record
	if (pRecord->GetFileName()[0])
	{
		wchar_t szDrive[_MAX_DRIVE];
		wchar_t szDir[256];
		wchar_t szName[256];
		wchar_t szExt[256];
		_wsplitpath(pRecord->GetFileName(), szDrive, szDir, szName, szExt);
		if (!LTStrIEquals(szName, pRecord->GetName()))
		{
			wchar_t szPath[MAX_PATH];
			_wmakepath(szPath, szDrive, szDir, pRecord->GetName(), szExt);
			Rename(pRecord, pRecord->GetName());
			pRecord->m_sFileName = szPath;
		}
	}

	try
	{
		CheckInFolders(pRecord->GetFileName());

		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(pRecord->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->CheckInSingleFile((const wchar_t*)bstrServer, L"", 0);
	}
	catch (_com_error&)
	{
		return false;
	}

	std::wstring sFileName = pRecord->GetFileName();
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHECKED_IN, pRecord);
	RemoveFromCheckOutList(sFileName.c_str());
	return true;
}

bool CGDBEditSourceControl::CheckIn(CGDBEditCategory* pCategory)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	theApp.m_GDBEditMgr.SaveCategory(pCategory, NULL);

	switch (GetCheckOut(pCategory->GetFileName()))
	{
	case CHECKOUT_DELETE:
		try
		{
			CComBSTR bstrServer;
			m_pSrcCtrlPvdr->MapPathLocalToServer(pCategory->GetFileName(), &bstrServer);
			m_pSrcCtrlPvdr->DeleteSingleFile((const wchar_t*)bstrServer, 0);
		}
		catch (_com_error& Error)
		{
			// (this code of the server gives no message)
			if (Error.Error() != 0x80040206)
			{
				CString sText;
				sText.Format(L"Failed to delete files from source control.\n\n%s", (const wchar_t*)Error.Description());
				((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
			}
			return false;
		}
		return theApp.m_GDBEditMgr.DeleteCategory(pCategory, true);
	}

	try
	{
		CheckInFolders(pCategory->GetFileName());

		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(pCategory->GetFileName(), &bstrServer);
		m_pSrcCtrlPvdr->CheckInSingleFile((const wchar_t*)bstrServer, L"", 0);
	}
	catch (_com_error&)
	{
		return false;
	}

	RemoveFromCheckOutList(pCategory->GetFileName());
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_CHECKED_IN, pCategory);
	return true;
}

bool CGDBEditSourceControl::SubmitAll()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return false;

	if (!m_bChangeSet)
	{
		TSchemaList aCheckedOutSchemas;
		TSchemaList aNewSchemas;
		TRecordList aCheckedOutRecords;
		TRecordList aNewRecords;
		TCategoryList aCheckedOutCategories;
		TCategoryList aNewCategories;

		SSchemaContext SchemaContext(this, &aCheckedOutSchemas, &aNewSchemas);
		theApp.m_GDBEditMgr.EnumerateSchemas(CollectSchemas, &SchemaContext);

		SRecordContext RecordContext(this, &aCheckedOutRecords, &aNewRecords);
		theApp.m_GDBEditMgr.EnumerateRecords(CollectRecords, &RecordContext);

		SCategoryContext CategoryContext(this, &aCheckedOutCategories, &aNewCategories);
		theApp.m_GDBEditMgr.EnumerateCategories(CollectCategories, &CategoryContext);

		// Add the new files
		TFileList aAddFiles;
		TRecordList aAddRecords;
		for (uint32 i = 0; i < aNewRecords.size(); ++i)
		{
			if (theApp.m_GDBEditMgr.SaveRecord(aNewRecords[i], false))
			{
				aAddFiles.push_back(aNewRecords[i]->GetFileName());
				aAddRecords.push_back(aNewRecords[i]);
			}
		}
		TCategoryList aAddCategories;
		for (uint32 i = 0; i < aNewCategories.size(); ++i)
		{
			if (theApp.m_GDBEditMgr.SaveCategory(aNewCategories[i], NULL))
			{
				aAddFiles.push_back(aNewCategories[i]->GetFileName());
				aAddCategories.push_back(aNewCategories[i]);
			}
		}
		TSchemaList aAddSchemas;
		for (uint32 i = 0; i < aNewSchemas.size(); ++i)
		{
			if (theApp.m_GDBEditMgr.SaveSchema(aNewSchemas[i]))
			{
				aAddFiles.push_back(aNewSchemas[i]->GetFileName());
				aAddSchemas.push_back(aNewSchemas[i]);
			}
		}
		if (!aAddFiles.empty())
		{
			if (AddMultiple(aAddFiles, L"", 0) == true)
			{
				for (uint32 i = 0; i < aAddSchemas.size(); ++i)
					theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_SCHEMA_ADDED_TO_SOURCE_CONTROL, aAddSchemas[i]);
				for (uint32 i = 0; i < aAddRecords.size(); ++i)
					theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_ADDED_TO_SOURCE_CONTROL, aAddRecords[i]);
				for (uint32 i = 0; i < aAddCategories.size(); ++i)
					theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED_TO_SOURCE_CONTROL, aAddCategories[i]);
			}
		}

		// Check in or delete the others
		TFileList aCheckInFiles;
		TFileList aDeleteFiles;
		TRecordList aDeleteRecords;
		TRecordList aCheckInRecords;
		for (uint32 i = 0; i < aCheckedOutRecords.size(); ++i)
		{
			if (theApp.m_GDBEditMgr.SaveRecord(aCheckedOutRecords[i], false))
			{
				if (GetCheckOut(aCheckedOutRecords[i]->GetFileName()) != CHECKOUT_DELETE)
				{
					aCheckInFiles.push_back(aCheckedOutRecords[i]->GetFileName());
					aCheckInRecords.push_back(aCheckedOutRecords[i]);
				}
				else
					aDeleteRecords.push_back(aCheckedOutRecords[i]);
			}
		}
		TCategoryList aDeleteCategories;
		TCategoryList aCheckInCategories;
		for (uint32 i = 0; i < aCheckedOutCategories.size(); ++i)
		{
			if (theApp.m_GDBEditMgr.SaveCategory(aCheckedOutCategories[i], NULL))
			{
				if (GetCheckOut(aCheckedOutCategories[i]->GetFileName()) != CHECKOUT_DELETE)
				{
					aCheckInFiles.push_back(aCheckedOutCategories[i]->GetFileName());
					aCheckInCategories.push_back(aCheckedOutCategories[i]);
				}
				else
					aDeleteCategories.push_back(aCheckedOutCategories[i]);
			}
		}
		TSchemaList aCheckInSchemas;
		for (uint32 i = 0; i < aCheckedOutSchemas.size(); ++i)
		{
			const wchar_t* szFile = aCheckedOutSchemas[i]->GetFileName();
			bool bFailed = !aCheckedOutSchemas[i]->SaveToFile(szFile, false);
			if (!bFailed)
			{
				aCheckInSchemas.push_back(aCheckedOutSchemas[i]);
				aCheckInFiles.push_back(aCheckedOutSchemas[i]->GetFileName());
			}
		}
		if (!m_bChangeSet)
		{
			if (!aCheckInFiles.empty())
			{
				if (CheckInMultiple(aCheckInFiles, L"", 0) == true)
				{
					for (uint32 i = 0; i < aCheckInRecords.size(); ++i)
						theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHECKED_IN, aCheckInRecords[i]);
					for (uint32 i = 0; i < aCheckInCategories.size(); ++i)
						theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_CHECKED_IN, aCheckInCategories[i]);
					for (uint32 i = 0; i < aCheckInSchemas.size(); ++i)
						theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_SCHEMA_CHECKED_IN, aCheckInSchemas[i]);
				}
			}
		}
		if (!aDeleteRecords.empty() || !aDeleteCategories.empty())
		{
			for (uint32 i = 0; i < aDeleteRecords.size(); ++i)
				aDeleteFiles.push_back(aDeleteRecords[i]->GetFileName());
			for (uint32 i = 0; i < aDeleteCategories.size(); ++i)
				aDeleteFiles.push_back(aDeleteCategories[i]->GetFileName());
			DeleteMultiple(aDeleteFiles, 0);
		}
	}
	else
	{
		try
		{
			m_pSrcCtrlPvdr->SubmitWorkingChangeSet(L"", 2);
			m_pSrcCtrlPvdr->CreateChangeSet(L"GDBEdit", L"Change set created by GDBEdit", 1);
		}
		catch (_com_error& Error)
		{
			CString sText;
			sText.Format(L"Failed to submit change set to source control.\n\n%s", (const wchar_t*)Error.Description());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
			return false;
		}
		theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CHANGE_SET_SUBMITTED, NULL);
	}
	return true;
}

bool CGDBEditSourceControl::UndoCheckOutAll()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return false;

	if (!m_bChangeSet)
	{
		TSchemaList aCheckedOutSchemas;
		TRecordList aCheckedOutRecords;
		TCategoryList aCheckedOutCategories;

		SSchemaContext SchemaContext(this, &aCheckedOutSchemas, NULL);
		theApp.m_GDBEditMgr.EnumerateSchemas(CollectSchemas, &SchemaContext);

		SRecordContext RecordContext(this, &aCheckedOutRecords, NULL);
		theApp.m_GDBEditMgr.EnumerateRecords(CollectRecords, &RecordContext);

		SCategoryContext CategoryContext(this, &aCheckedOutCategories, NULL);
		theApp.m_GDBEditMgr.EnumerateCategories(CollectCategories, &CategoryContext);

		TFileList aFiles;
		for (uint32 i = 0; i < aCheckedOutRecords.size(); ++i)
			aFiles.push_back(aCheckedOutRecords[i]->GetFileName());
		for (uint32 i = 0; i < aCheckedOutCategories.size(); ++i)
			aFiles.push_back(aCheckedOutCategories[i]->GetFileName());
		for (uint32 i = 0; i < aCheckedOutSchemas.size(); ++i)
			aFiles.push_back(aCheckedOutSchemas[i]->GetFileName());
		if (!aFiles.empty())
		{
			if (UndoCheckOutMultiple(aFiles, L"", 0) == true)
			{
				for (uint32 i = 0; i < aCheckedOutRecords.size(); ++i)
				{
					aCheckedOutRecords[i]->LoadFromFile();
					aCheckedOutRecords[i]->ResolveParentRecord();
					theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_UNDO_CHECK_OUT, aCheckedOutRecords[i]);
				}
				for (uint32 i = 0; i < aCheckedOutCategories.size(); ++i)
					theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_UNDO_CHECK_OUT, aCheckedOutCategories[i]);
				for (uint32 i = 0; i < aCheckedOutSchemas.size(); ++i)
					theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_SCHEMA_UNDO_CHECK_OUT, aCheckedOutSchemas[i]);
			}
		}
	}
	else
	{
		try
		{
			m_pSrcCtrlPvdr->UndoWorkingChangeSet(2);
			m_pSrcCtrlPvdr->CreateChangeSet(L"GDBEdit", L"Change set created by GDBEdit", 1);
		}
		catch (_com_error& Error)
		{
			CString sText;
			sText.Format(L"Failed to undo change set from source control.\n\n%s", (const wchar_t*)Error.Description());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
			return false;
		}
		theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CHANGE_SET_UNDONE, NULL);
	}
	return true;
}

bool CGDBEditSourceControl::GetCheckOutUsers(const wchar_t* wszLocalFile, TFileList& aUsers)
{
#line 2383
	LTASSERT(wszLocalFile, "CGDBEditSourceControl::GetCheckOutUsers");
	if (!wszLocalFile)
		return false;

	aUsers.resize(0);
	try
	{
		CComBSTR bstrServer;
		m_pSrcCtrlPvdr->MapPathLocalToServer(wszLocalFile, &bstrServer);
		SAFEARRAY* pUsers = NULL;
		m_pSrcCtrlPvdr->GetAllCheckOutUsers((const wchar_t*)bstrServer, &pUsers);
		if (pUsers)
		{
			CComSafeArray<BSTR> Users;
			Users.Attach(pUsers);
			for (int i = 0; i < (int)Users.GetCount(); ++i)
				aUsers.push_back((const wchar_t*)Users.GetAt(i));
			Users.Detach();
			SafeArrayDestroy(pUsers);
		}
		return true;
	}
	catch (_com_error&)
	{
		return false;
	}
}

bool CGDBEditSourceControl::Add(CGDBEditRecord* pRecord)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	if (!theApp.m_GDBEditMgr.SaveRecord(pRecord, false))
		return false;

	CreateFolders(pRecord->GetFileName());
	try
	{
		m_pSrcCtrlPvdr->AddSingleFile(pRecord->GetFileName(), L"", 0);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to add record to source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		return false;
	}

	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_ADDED_TO_SOURCE_CONTROL, pRecord);
	return true;
}

bool CGDBEditSourceControl::Add(CGDBEditCategory* pCategory)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	if (!theApp.m_GDBEditMgr.SaveCategory(pCategory, NULL))
		return false;

	CreateFolders(pCategory->GetFileName());
	try
	{
		m_pSrcCtrlPvdr->AddSingleFile(pCategory->GetFileName(), L"", 0);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to add category to source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
		return false;
	}

	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED_TO_SOURCE_CONTROL, pCategory);
	return false;
}

bool CGDBEditSourceControl::Add(const wchar_t* szFileName)
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return false;

	CreateFolders(szFileName);
	try
	{
		m_pSrcCtrlPvdr->AddSingleFile(szFileName, L"", 0);
	}
	catch (_com_error& Error)
	{
		CString sText;
		sText.Format(L"Failed to add file to source control.\n\n%s", (const wchar_t*)Error.Description());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Source Control Error", MB_ICONERROR);
	}
	return false;
}

bool CGDBEditSourceControl::CheckOutForEdit(CGDBEditCategory* pCategory)
{
#line 546
	LTASSERT(pCategory, "CGDBEditSourceControl::CheckOutForEdit - CGDBEditCategory");
	if (!pCategory)
		return false;

	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || m_pSrcCtrlPvdr == NULL)
		return true;

	if (pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
	{
		CComBSTR bstrServer;
		VARIANT_BOOL bExists;
		try
		{
			m_pSrcCtrlPvdr->ExistsLocalOnServer(pCategory->GetFileName(), &bExists);
			if (bExists == VARIANT_FALSE)
				return true;

			m_pSrcCtrlPvdr->MapPathLocalToServer(pCategory->GetFileName(), &bstrServer);
			m_pSrcCtrlPvdr->CheckOutSingleFile((const wchar_t*)bstrServer, L"", 0);
		}
		catch (_com_error&)
		{
			return false;
		}

		theApp.m_GDBEditMgr.GetSettings().WriteString(SOURCECONTROL_SECTION, pCategory->GetFileName(), g_szCheckOut[eCheckOut_Edit]);
		theApp.m_GDBEditMgr.SaveSettings();
		theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_CHECKED_OUT, pCategory);
	}
	else
	{
		TFileList aFiles;
		TRecordList aRecords;
		if (!GetCategoryFiles(pCategory, aFiles, aRecords))
			return false;
		if (!CheckOutMultiple(aFiles, L"", 0))
			return false;
		for (uint32 i = 0; i < aRecords.size(); ++i)
			theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHECKED_OUT, aRecords[i]);
	}
	return true;
}

bool CGDBEditSourceControl::AddCategoryTree(CGDBEditCategory* pCategory)
{
#line 2453
	LTASSERT(pCategory, "CGDBEditSourceControl::AddCategoryTree");
	if (!pCategory)
		return false;

	for (; pCategory; pCategory = pCategory->m_pParent)
	{
		if (pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
		{
			if (IsUnderSourceControl(pCategory))
				return true;
			theApp.m_GDBEditMgr.SaveCategory(pCategory, NULL);
			CreateFolders(pCategory->GetFileName());
			Add(pCategory);
		}
	}
	return true;
}
