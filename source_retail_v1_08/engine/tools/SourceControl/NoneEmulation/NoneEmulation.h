// NoneEmulation.h
// The source control module for work without a source control server: a file is "checked out" when it can be written to
#ifndef __NONEEMULATION_H__
#define __NONEEMULATION_H__

#include "COMServer.h"

class CNoneEmulation : public CCOMServer<ISourceControlProvider, &IID_INoneEmulation, &LIBID_MPFSNoneEmulation, MPNoneEmulation_Version>
{
public:

	CNoneEmulation();
	virtual ~CNoneEmulation();

	// IMPVersion

	STDMETHODIMP GetVersion(GUID* riid, long* pdwVersion);

	// ISourceControlProvider

	STDMETHODIMP Create(void* hWndParent, DWORD dwFlags, BSTR szDatabase);
	STDMETHODIMP Destroy();
	STDMETHODIMP SetParentWindow(void* hWndParent);
	STDMETHODIMP BrowseForDatabase(BSTR* pszDatabase);
	STDMETHODIMP LogOn(BSTR szDatabase, DWORD dwFlags);
	STDMETHODIMP LogOnEx(SAFEARRAY* pszKey, SAFEARRAY* pszValue);
	STDMETHODIMP LogOff();
	STDMETHODIMP EnumerateLogOnExRequirements(SAFEARRAY** pszKey, SAFEARRAY** pszData, SAFEARRAY** pType);
	STDMETHODIMP EnumerateLogOnRequirements(BSTR* pszKey, BSTR* pszData, DWORD* pType);
	STDMETHODIMP GetLogonUserName(BSTR* pwszUser);
	STDMETHODIMP GetFileStatus(BSTR wszServerFile, DWORD* pdwStatusFlags);
	STDMETHODIMP EnumerateServerFiles(BSTR wszServerFolder, SAFEARRAY** pszName, SAFEARRAY** pFileArray);
	STDMETHODIMP GetLatestVersionSingleFile(BSTR wszServerFile, DWORD dwFlags);
	STDMETHODIMP GetLatestVersionMultipleFiles(SAFEARRAY* pwszServerFiles, DWORD dwFlags);
	STDMETHODIMP CheckOutSingleFile(BSTR wszServerFile, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP CheckOutMultipleFiles(SAFEARRAY* pwszServerFiles, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP CheckInSingleFile(BSTR wszServerFile, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP CheckInMultipleFiles(SAFEARRAY* pwszServerFiles, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP UndoCheckOutSingleFile(BSTR wszServerFile, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP UndoCheckOutMultipleFiles(SAFEARRAY* pwszServerFiles, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP DeleteSingleFile(BSTR wszServerFile, DWORD dwFlags);
	STDMETHODIMP DeleteMultipleFiles(SAFEARRAY* pwszServerFiles, DWORD dwFlags);
	STDMETHODIMP AddSingleFile(BSTR wszLocalFile, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP AddMultipleFiles(SAFEARRAY* pwszLocalFiles, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP CreateFolder(BSTR wszServerParent, BSTR wszNewFolderName, BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP ExistsLocalOnServer(BSTR wszLocalFile, VARIANT_BOOL* pbExists);
	STDMETHODIMP ExistsServerOnLocal(BSTR wszServerFile, VARIANT_BOOL* pbExists);
	STDMETHODIMP FileCheckedOut(BSTR wszLocalFile, VARIANT_BOOL* pbCheckedOut);
	STDMETHODIMP FileCheckedOutByThisUser(BSTR wszLocalFile, VARIANT_BOOL* pbCheckedOut);
	STDMETHODIMP FileCheckedOutByAnotherUser(BSTR wszLocalFile, VARIANT_BOOL* pbCheckedOut);
	STDMETHODIMP NewerFileOnServer(BSTR wszLocalFile, VARIANT_BOOL* pbNewer);
	STDMETHODIMP MapPathServerToLocal(BSTR wszServerFile, BSTR* pwszLocalFile);
	STDMETHODIMP MapPathLocalToServer(BSTR wszLocalFile, BSTR* pwszServerFile);
	STDMETHODIMP ConvertServerPathToURL(BSTR wszServerFile, BSTR* pwszServerFileURL);
	STDMETHODIMP RenameServerFile(BSTR wszServerFile, BSTR wszNewName);
	STDMETHODIMP MoveServerFile(BSTR wszOldServerFile, BSTR wszNewServerFile, DWORD dwFlags, BSTR* pwszResultPath);
	STDMETHODIMP GetSupportFlags(DWORD* pdwFlags);
	STDMETHODIMP GetAllCheckOutUsers(BSTR wszServerFile, SAFEARRAY** pwszUsers);
	STDMETHODIMP GetCheckOutComment(BSTR wszServerFile, BSTR wszUser, BSTR* pwszComment);
	STDMETHODIMP GetLatestVersionComment(BSTR wszServerFile, BSTR* pwszComment);
	STDMETHODIMP GetHistoryVersionNames(BSTR wszServerFile, SAFEARRAY** pwszNames);
	STDMETHODIMP GetHistoryVersionComments(BSTR wszServerFile, SAFEARRAY** pwszComments);
	STDMETHODIMP GetHistoryVersionUsers(BSTR wszServerFile, SAFEARRAY** pwszUsers);
	STDMETHODIMP GetHistoryVersionTime(BSTR wszServerFile, SAFEARRAY** pTime);
	STDMETHODIMP GetHistoryVersionCount(BSTR wszServerFile, long* lVersions);
	STDMETHODIMP GetHistoryVersions(BSTR wszServerFile, SAFEARRAY** pwszNames, SAFEARRAY** pwszComments, SAFEARRAY** pwszUsers, SAFEARRAY** pTime);
	STDMETHODIMP GetHistoryLastVersionTime(BSTR wszServerFile, DATE* pTime);
	STDMETHODIMP DisplayHistoryDialog(BSTR wszServerFile);
	STDMETHODIMP DisplayServerFile(BSTR wszServerFile);
	STDMETHODIMP EnableChangeSet(VARIANT_BOOL bEnable);
	STDMETHODIMP CreateChangeSet(BSTR wszName, BSTR wszDescription, DWORD dwFlags);
	STDMETHODIMP DeleteChangeSet(BSTR wszName, DWORD dwFlags);
	STDMETHODIMP GetWorkingChangeSet(BSTR* wszDefault);
	STDMETHODIMP SetWorkingChangeSet(BSTR wszName);
	STDMETHODIMP EnumerateChangeSets(SAFEARRAY** pwszName);
	STDMETHODIMP SubmitWorkingChangeSet(BSTR wszComment, DWORD dwFlags);
	STDMETHODIMP UndoWorkingChangeSet(DWORD dwFlags);
	STDMETHODIMP EnumerateFilesInChangeSet(SAFEARRAY** pszFiles);
	STDMETHODIMP CreateMenu(BSTR wszServerFile, long idBase, void** phMenu);
	STDMETHODIMP ExecuteMenuCommand(BSTR wszServerFile, long idMenuItem);
	STDMETHODIMP GetMenuItemHelp(BSTR wszServerFile, long idMenuItem, BSTR* wszHelp);
	STDMETHODIMP QueryChildList(BSTR wszServerFolder, SAFEARRAY** ppwszChildItems);

private:

	HWND	m_hParentWnd;
};

#endif  // __NONEEMULATION_H__
