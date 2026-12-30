// Shares one source control manager between the parts of a tool, and connects it when it is needed first.
// (Member names reconstructed.)
#ifndef __SHAREDSOURCECONTROLMGR_H__
#define __SHAREDSOURCECONTROLMGR_H__

#include "sourcecontrolmgr.h"

class CSharedSourceControlMgr
{
public:
	// What can be done with a file
	enum EFileState
	{
		FILESTATE_ERROR				= 0,	// no source control, or no file
		FILESTATE_NOTCONTROLLED		= 1,	// the provider does not know the file
		FILESTATE_CHECKEDOUT		= 2,
		FILESTATE_CHECKEDOUT_OTHER	= 3,
		FILESTATE_AVAILABLE			= 4,
		FILESTATE_LOCKED			= 5
	};

	static CSharedSourceControlMgr& GetSingleton();
	void Term();

	CSharedSourceControlMgr();
	~CSharedSourceControlMgr();

	// Uses the source control of this project from now on
	bool SetProject(const CProjectDirInfo& ProjectDir);

	// The application and the description of its change set, as the provider shows them
	void SetNames(const wchar_t* pszAppName, const wchar_t* pszChangeSetDesc);

	// Uses this manager, which stays with the caller
	bool SetMgr(CSourceControlMgr* pMgr);

	void SetProviderID(const GUID& ProviderID)	{ m_ProviderID = ProviderID; }
	GUID GetProviderID() const	{ return m_ProviderID; }

	void SetDatabase(const TCHAR* pszDatabase)	{ m_sDatabase = pszDatabase; }
	const TCHAR* GetDatabase() const	{ return m_sDatabase; }

	bool IsConnected() const;

	bool AddFile(const TCHAR* szFile);
	bool CheckOutFile(const TCHAR* szFile, long nFlags = 0);
	bool DeleteFile(const TCHAR* szFile);
	bool RevertFile(const TCHAR* szFile);
	bool SubmitFile(const TCHAR* szFile);

	int GetFileStatus(const TCHAR* szFile);
	EFileState SourceControlStateForFile(const TCHAR* szFile);

	bool GetLatestFile(const TCHAR* szFile);
	bool ShowHistory(const TCHAR* szFile);

	// Makes sure that a file can be changed
	bool EditFile(const TCHAR* szFile, long nFlags = 0);

	// Creates the manager and connects it if that was not done yet
	CSourceControlMgr* GetMgr();

private:
	void SetProvider(const TCHAR* pszProvider);

	CSourceControlMgr*	m_pMgr;
	CStringW			m_sAppName;
	CStringW			m_sChangeSetDesc;
	GUID				m_ProviderID;
	CString				m_sDatabase;
	bool				m_bOwnsMgr;
};

#endif // __SHAREDSOURCECONTROLMGR_H__
