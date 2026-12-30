// MPFSNoneEmulation.h
// What MIDL makes of MPFSNoneEmulation.idl
// The names, values, GUIDs and help strings are the authors' own (from the type library in the resources of the DLL);
// the names of this file and of the headers made of it are ours.
#ifndef __MPFSNONEEMULATION_H__
#define __MPFSNONEEMULATION_H__

#include "..\SourceControlProvider.h"

enum eVersionInfo
{
	MPNoneEmulation_Version = 0x00010000
};

EXTERN_C const IID LIBID_MPFSNoneEmulation;

EXTERN_C const IID IID_INoneEmulation;

MIDL_INTERFACE("7c7b16df-6993-442a-b5df-31b2dadf9cd9")
INoneEmulation : public IDispatch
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

EXTERN_C const CLSID CLSID_NoneEmulation;

class DECLSPEC_UUID("2a258d42-4f88-4ec6-bb94-a264c0f9ee9c") NoneEmulation;

#endif  // __MPFSNONEEMULATION_H__
