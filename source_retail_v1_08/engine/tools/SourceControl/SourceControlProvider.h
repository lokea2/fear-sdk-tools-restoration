// SourceControlProvider.h
// What MIDL makes of SourceControlProvider.idl
// The names, values, GUIDs and help strings are the authors' own (from the type library in the resources of the DLL);
// the names of this file and of the headers made of it are ours.
#ifndef __SOURCECONTROLPROVIDER_IDL_H__
#define __SOURCECONTROLPROVIDER_IDL_H__

#include <rpc.h>
#include <rpcndr.h>
#include <ole2.h>
#include <oaidl.h>

// (the structure GUID of the type library is the one of the Windows headers)

EXTERN_C const IID IID_IMPVersion;

MIDL_INTERFACE("fca15716-d04f-4e67-a15a-51f6a52a1081")
IMPVersion : public IDispatch
{
public:
	virtual HRESULT STDMETHODCALLTYPE GetVersion(/* [in] */ GUID *riid, /* [out] */ long *pdwVersion) = 0;
};

enum eErrorCodes
{
	E_SC_NOTINITIALIZED = 0x80040200,
	E_SC_NOTLOGGEDON = 0x80040201,
	E_SC_LOGON = 0x80040202,
	E_SC_NOTMANAGED = 0x80040203,
	E_SC_GETLATESTFAILED = 0x80040204,
	E_SC_INVALIDARRAY = 0x80040205,
	E_SC_DELETEFAILED = 0x80040206,
	E_SC_ADDFAILED = 0x80040207,
	E_SC_CREATEFOLDERFAILED = 0x80040208,
	E_SC_CHECKOUTFAILED = 0x80040209,
	E_SC_CHECKINFAILED = 0x8004020a,
	E_SC_UNDOCHECKOUTFAILED = 0x8004020b,
	E_SC_NOCOMMENT = 0x8004020c,
	E_SC_INVALIDTIMESTAMP = 0x8004020d,
	E_SC_ADDLABELFAILED = 0x8004020e,
	E_SC_GETALLCHECKOUTUSERSFAILED = 0x8004020f,
	E_SC_WORKOFFLINE = 0x80040210,
	E_SC_EXECUTEMENUCOMMAND = 0x80040211,
	E_SC_RENAMEFAILED = 0x80040212,
	E_SC_CREATEFAILED = 0x80040213,
	E_SC_MOVEFAILED = 0x80040214,
	S_SC_COMMENTNOTSUPPORTED = 0x0004c001,
	S_SC_NOTCHECKEDOUT = 0x0004c002
};

enum eVersionProviderInfo
{
	MPSourceControlProvider_Version = 0x00010001
};

enum eSupportFlags
{
	eSupportFlags_CheckOutComment = 1,
	eSupportFlags_CheckInComment = 2,
	eSupportFlags_UndoCheckOutComment = 4,
	eSupportFlags_LaunchServerFile = 8,
	eSupportFlags_HistoryDialog = 0x10,
	eSupportFlags_GetLatestVersion = 0x20,
	eSupportFlags_Synchronize = 0x40,
	eSupportFlags_ServerDelete = 0x80,
	eSupportFlags_ChangeSets = 0x100
};

enum eStatusFlags
{
	eStatusFlags_NotManaged = 1,
	eStatusFlags_CheckedOut = 2,
	eStatusFlags_InChangeSet = 4,
	eStatusFlags_Imported = 8,
	eStatusFlags_Moved = 0x10,
	eStatusFlags_CheckedOut_ThisUser = 0x00010000,
	eStatusFlags_CheckedOut_OtherUser = 0x00020000,
	eStatusFlags_CheckedOut_Exclusive = 0x00040000,
	eStatusFlags_CheckedOut_Multiple = 0x00080000
};

enum eControlType
{
	eControlType_String = 0,
	eControlType_Integer = 1,
	eControlType_Float = 2,
	eControlType_Port = 3,
	eControlType_Server = 4,
	eControlType_File = 5,
	eControlType_Password = 6
};

enum eSourceControlFlags
{
	eSourceControlFlags_NoPrompts = 1,
	eSourceControlFlags_Silent = 2,
	eSourceControlFlags_KeepCheckedOut = 4,
	eSourceControlFlags_Synchronize = 8,
	eSourceControlFlags_ForcePrompts = 0x10,
	eSourceControlFlags_ForceUpdate = 0x20,
	eSourceControlFlags_Safe = 0x40,
	eSourceControlFlags_AutoConnect = 0x80
};

enum eChangeListFlags
{
	eChangeListFlags_SetDefault = 1,
	eChangeListFlags_ShowDialog = 2,
	eChangeListFlags_KeepCheckedOut = 4
};

typedef struct DECLSPEC_UUID("ab54d169-28ca-4f1e-b8f8-7af6e477ab3c") SourceControlFile
{
	VARIANT_BOOL bFolder;
} SourceControlFile;

EXTERN_C const IID IID_ISourceControlProvider;

MIDL_INTERFACE("95763b47-182b-416f-aa43-6c863a69efcb")
ISourceControlProvider : public IDispatch
{
public:
	virtual HRESULT STDMETHODCALLTYPE Create(/* [in] */ void *hWndParent, /* [in] */ DWORD dwFlags, /* [in] */ BSTR szDatabase) = 0;
	virtual HRESULT STDMETHODCALLTYPE Destroy() = 0;
	virtual HRESULT STDMETHODCALLTYPE SetParentWindow(/* [in] */ void *hWndParent) = 0;
	virtual HRESULT STDMETHODCALLTYPE BrowseForDatabase(/* [out] */ BSTR *pszDatabase) = 0;
	virtual HRESULT STDMETHODCALLTYPE LogOn(/* [in] */ BSTR szDatabase, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE LogOnEx(/* [in] */ SAFEARRAY *pszKey, /* [in] */ SAFEARRAY *pszValue) = 0;
	virtual HRESULT STDMETHODCALLTYPE LogOff() = 0;
	virtual HRESULT STDMETHODCALLTYPE EnumerateLogOnExRequirements(/* [out] */ SAFEARRAY **pszKey, /* [out] */ SAFEARRAY **pszData, /* [out] */ SAFEARRAY **pType) = 0;
	virtual HRESULT STDMETHODCALLTYPE EnumerateLogOnRequirements(/* [out] */ BSTR *pszKey, /* [out] */ BSTR *pszData, /* [out] */ DWORD *pType) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetLogonUserName(/* [out] */ BSTR *pwszUser) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetFileStatus(/* [in] */ BSTR wszServerFile, /* [out] */ DWORD *pdwStatusFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE EnumerateServerFiles(/* [in] */ BSTR wszServerFolder, /* [out] */ SAFEARRAY **pszName, /* [out] */ SAFEARRAY **pFileArray) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetLatestVersionSingleFile(/* [in] */ BSTR wszServerFile, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetLatestVersionMultipleFiles(/* [in] */ SAFEARRAY *pwszServerFiles, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE CheckOutSingleFile(/* [in] */ BSTR wszServerFile, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE CheckOutMultipleFiles(/* [in] */ SAFEARRAY *pwszServerFiles, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE CheckInSingleFile(/* [in] */ BSTR wszServerFile, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE CheckInMultipleFiles(/* [in] */ SAFEARRAY *pwszServerFiles, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE UndoCheckOutSingleFile(/* [in] */ BSTR wszServerFile, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE UndoCheckOutMultipleFiles(/* [in] */ SAFEARRAY *pwszServerFiles, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE DeleteSingleFile(/* [in] */ BSTR wszServerFile, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE DeleteMultipleFiles(/* [in] */ SAFEARRAY *pwszServerFiles, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE AddSingleFile(/* [in] */ BSTR wszLocalFile, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE AddMultipleFiles(/* [in] */ SAFEARRAY *pwszLocalFiles, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE CreateFolder(/* [in] */ BSTR wszServerParent, /* [in] */ BSTR wszNewFolderName, /* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE ExistsLocalOnServer(/* [in] */ BSTR wszLocalFile, /* [out] */ VARIANT_BOOL *pbExists) = 0;
	virtual HRESULT STDMETHODCALLTYPE ExistsServerOnLocal(/* [in] */ BSTR wszServerFile, /* [out] */ VARIANT_BOOL *pbExists) = 0;
	virtual HRESULT STDMETHODCALLTYPE FileCheckedOut(/* [in] */ BSTR wszLocalFile, /* [out] */ VARIANT_BOOL *pbCheckedOut) = 0;
	virtual HRESULT STDMETHODCALLTYPE FileCheckedOutByThisUser(/* [in] */ BSTR wszLocalFile, /* [out] */ VARIANT_BOOL *pbCheckedOut) = 0;
	virtual HRESULT STDMETHODCALLTYPE FileCheckedOutByAnotherUser(/* [in] */ BSTR wszLocalFile, /* [out] */ VARIANT_BOOL *pbCheckedOut) = 0;
	virtual HRESULT STDMETHODCALLTYPE NewerFileOnServer(/* [in] */ BSTR wszLocalFile, /* [out] */ VARIANT_BOOL *pbNewer) = 0;
	virtual HRESULT STDMETHODCALLTYPE MapPathServerToLocal(/* [in] */ BSTR wszServerFile, /* [out] */ BSTR *pwszLocalFile) = 0;
	virtual HRESULT STDMETHODCALLTYPE MapPathLocalToServer(/* [in] */ BSTR wszLocalFile, /* [out] */ BSTR *pwszServerFile) = 0;
	virtual HRESULT STDMETHODCALLTYPE ConvertServerPathToURL(/* [in] */ BSTR wszServerFile, /* [out] */ BSTR *pwszServerFileURL) = 0;
	virtual HRESULT STDMETHODCALLTYPE RenameServerFile(/* [in] */ BSTR wszServerFile, /* [in] */ BSTR wszNewName) = 0;
	virtual HRESULT STDMETHODCALLTYPE MoveServerFile(/* [in] */ BSTR wszOldServerFile, /* [in] */ BSTR wszNewServerFile, /* [in] */ DWORD dwFlags, /* [out] */ BSTR *pwszResultPath) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetSupportFlags(/* [out] */ DWORD *pdwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetAllCheckOutUsers(/* [in] */ BSTR wszServerFile, /* [out] */ SAFEARRAY **pwszUsers) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetCheckOutComment(/* [in] */ BSTR wszServerFile, /* [in] */ BSTR wszUser, /* [out] */ BSTR *pwszComment) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetLatestVersionComment(/* [in] */ BSTR wszServerFile, /* [out] */ BSTR *pwszComment) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetHistoryVersionNames(/* [in] */ BSTR wszServerFile, /* [out] */ SAFEARRAY **pwszNames) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetHistoryVersionComments(/* [in] */ BSTR wszServerFile, /* [out] */ SAFEARRAY **pwszComments) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetHistoryVersionUsers(/* [in] */ BSTR wszServerFile, /* [out] */ SAFEARRAY **pwszUsers) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetHistoryVersionTime(/* [in] */ BSTR wszServerFile, /* [out] */ SAFEARRAY **pTime) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetHistoryVersionCount(/* [in] */ BSTR wszServerFile, /* [out] */ long *lVersions) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetHistoryVersions(/* [in] */ BSTR wszServerFile, /* [out] */ SAFEARRAY **pwszNames, /* [out] */ SAFEARRAY **pwszComments, /* [out] */ SAFEARRAY **pwszUsers, /* [out] */ SAFEARRAY **pTime) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetHistoryLastVersionTime(/* [in] */ BSTR wszServerFile, /* [out] */ DATE *pTime) = 0;
	virtual HRESULT STDMETHODCALLTYPE DisplayHistoryDialog(/* [in] */ BSTR wszServerFile) = 0;
	virtual HRESULT STDMETHODCALLTYPE DisplayServerFile(/* [in] */ BSTR wszServerFile) = 0;
	virtual HRESULT STDMETHODCALLTYPE EnableChangeSet(/* [in] */ VARIANT_BOOL bEnable) = 0;
	virtual HRESULT STDMETHODCALLTYPE CreateChangeSet(/* [in] */ BSTR wszName, /* [in] */ BSTR wszDescription, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE DeleteChangeSet(/* [in] */ BSTR wszName, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetWorkingChangeSet(/* [out] */ BSTR *wszDefault) = 0;
	virtual HRESULT STDMETHODCALLTYPE SetWorkingChangeSet(/* [in] */ BSTR wszName) = 0;
	virtual HRESULT STDMETHODCALLTYPE EnumerateChangeSets(/* [out] */ SAFEARRAY **pwszName) = 0;
	virtual HRESULT STDMETHODCALLTYPE SubmitWorkingChangeSet(/* [in] */ BSTR wszComment, /* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE UndoWorkingChangeSet(/* [in] */ DWORD dwFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE EnumerateFilesInChangeSet(/* [out] */ SAFEARRAY **pszFiles) = 0;
	virtual HRESULT STDMETHODCALLTYPE CreateMenu(/* [in] */ BSTR wszServerFile, /* [in] */ long idBase, /* [out] */ void **phMenu) = 0;
	virtual HRESULT STDMETHODCALLTYPE ExecuteMenuCommand(/* [in] */ BSTR wszServerFile, /* [in] */ long idMenuItem) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetMenuItemHelp(/* [in] */ BSTR wszServerFile, /* [in] */ long idMenuItem, /* [out] */ BSTR *wszHelp) = 0;
	virtual HRESULT STDMETHODCALLTYPE QueryChildList(/* [in] */ BSTR wszServerFolder, /* [out] */ SAFEARRAY **ppwszChildItems) = 0;
};

#endif  // __SOURCECONTROLPROVIDER_IDL_H__
