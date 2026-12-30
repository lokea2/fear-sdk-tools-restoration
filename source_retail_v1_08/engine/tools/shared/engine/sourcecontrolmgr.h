// Access to the source control provider of the project. (Class and member names reconstructed.)
#ifndef __SOURCECONTROLMGR_H__
#define __SOURCECONTROLMGR_H__

#include <tchar.h>
#include <string>
#include <vector>
#include <comip.h>
#include "SourceControlProvider.h"


class CProjectDirInfo;

// A set of flags
class CFlagSet
{
public:
	CFlagSet()						{ m_nFlags = 0; }

	uint32	Get(uint32 nMask) const	{ return m_nFlags & nMask; }
	void	Set(uint32 nMask)		{ m_nFlags |= nMask; }
	void	Clear(uint32 nMask)		{ m_nFlags &= ~nMask; }

private:
	uint32	m_nFlags;
};

class CSourceControlMgr
{
public:
	// The state of a file is a combination of eStatusFlags, SCSTATUS_UNKNOWN if the provider does not know it
	enum { SCSTATUS_UNKNOWN = -1 };

	// Tells about operations. The file is NULL if more than one file changed.
	enum EEvent
	{
		EVENT_FILE_FIRST	= 0,

		EVENT_FILE_ADD		= 0,
		EVENT_FILE_EDIT		= 1,
		EVENT_FILE_DELETE	= 2,
		EVENT_FILE_SUBMIT	= 3,
		EVENT_FILE_REVERT	= 4,

		EVENT_FILE_LAST		= 4,
		EVENT_REFRESH		= 5
	};
	typedef void (*TCallbackFn)(uint32 nEvent, const TCHAR* pszFile, void* pUser);
	typedef std::vector<CString> TFileList;

	static CSourceControlMgr& GetSingleton();

	CSourceControlMgr();
	~CSourceControlMgr();

	// Connects to the provider named in the project
	bool Init(const CProjectDirInfo& ProjectDir, const wchar_t* pszAppName, const wchar_t* pszChangeSetDesc, bool bSelectProvider, long nFlags);
	bool Connect(const wchar_t* pszAppName, const wchar_t* pszChangeSetDesc, bool bSelectProvider, long nFlags);
	bool Term();

	void SetProvider(const TCHAR* pszProvider);
	void SetProvider(const GUID& ProviderID)	{ m_ProviderID = ProviderID; }
	void SetDatabase(const TCHAR* pszDatabase)	{ m_sDatabase = pszDatabase; }

	bool IsConnected() const		{ return m_Flags.Get(FLAG_CONNECTED) == FLAG_CONNECTED; }

	// Tells if there are changes that were not submitted yet
	bool IsChangeSetOpen() const	{ return m_Flags.Get(FLAG_CHANGESET) == FLAG_CHANGESET; }

	bool SubmitAllFiles();
	bool RevertAllFiles();
	void Refresh();

	uint32 GetCapabilities();
	bool GetUserName(CString& sName);

	int GetFileStatus(const TCHAR* pszFile);
	bool GetFileToolTip(CString& sToolTip, const TCHAR* pszFile);
	bool GetLocalPath(const TCHAR* pszPath, CString& sFile);

	// The users that have checked out the file
	bool GetCheckOutUsers(const TCHAR* pszFile, TFileList& Users);

	bool AddFile(const TCHAR* pszFile, long nFlags);
	bool AddFiles(const TFileList& Files);
	bool CheckOutFile(const TCHAR* pszFile, long nFlags);
	bool EditFiles(const TFileList& Files, long nFlags = 0);

	// Makes sure that a file can be changed
	bool EditFile(const TCHAR* pszFile, long nFlags = 0);
	bool DeleteFile(const TCHAR* pszFile);
	bool DeleteFiles(const TFileList& Files);
	bool SubmitFile(const TCHAR* pszFile);
	bool SubmitFiles(const TFileList& Files);
	bool RevertFile(const TCHAR* pszFile);
	bool RevertFiles(const TFileList& Files);
	bool GetLatestFile(const TCHAR* pszFile, long nFlags);
	bool GetLatestFiles(const TFileList& Files);
	bool MoveFile(const TCHAR* pszFile, const TCHAR* pszNewFile, long nFlags, CString* psResult);
	bool ShowHistory(const TCHAR* pszFile);

	bool AddCallback(TCallbackFn pfnCallback, void* pUser);
	bool RemoveCallback(TCallbackFn pfnCallback, void* pUser);

private:
	struct SCallback
	{
		bool operator==(const SCallback& Other) const	{ return (m_pfnCallback == Other.m_pfnCallback) && (m_pUser == Other.m_pUser); }

		TCallbackFn	m_pfnCallback;
		void*		m_pUser;
	};
	typedef std::vector<SCallback> TCallbackList;

	void SendEvent(EEvent eEvent, const TCHAR* pszFile);
	bool AppendUserNames(CString& sText, const TFileList& Users);

	// The directories that a file is in
	bool AddDirectories(const TCHAR* pszFile);
	bool SubmitDirectories(const TCHAR* pszFile);

	enum
	{
		FLAG_CONNECTED	= 0x01,
		FLAG_CHANGESET	= 0x02
	};

	CFlagSet					m_Flags;
	ISourceControlManagerPtr	m_pSelector;
	ISourceControlProviderPtr	m_pProvider;
	GUID						m_ProviderID;
	std::basic_string<TCHAR>					m_sDatabase;
	uint32						m_nUnused;
	TCallbackList				m_Callbacks;
	CStringW					m_sAppName;
	CStringW					m_sChangeSetDesc;
};

#endif // __SOURCECONTROLMGR_H__
