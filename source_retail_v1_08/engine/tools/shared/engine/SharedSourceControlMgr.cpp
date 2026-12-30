//------------------------------------------------------------------
// SharedSourceControlMgr.cpp
//
// Shares one source control manager between the parts of a tool. (Member names reconstructed.)
//------------------------------------------------------------------
#include "bdefs.h"
#include <atlbase.h>
#include "sourcecontrolprovider.h"
#include "sharedsourcecontrolmgr.h"
#include "projectdirinfo.h"

CSharedSourceControlMgr::CSharedSourceControlMgr() :
	m_pMgr(NULL),
	m_bOwnsMgr(false)
{
}

CSharedSourceControlMgr::~CSharedSourceControlMgr()
{
	if(m_pMgr && m_bOwnsMgr)
	{
		m_pMgr->Term();
		delete m_pMgr;
	}
}

CSharedSourceControlMgr& CSharedSourceControlMgr::GetSingleton()
{
	static CSharedSourceControlMgr s_Singleton;
	return s_Singleton;
}

void CSharedSourceControlMgr::SetNames(const wchar_t* pszAppName, const wchar_t* pszChangeSetDesc)
{
	m_sAppName = pszAppName;
	m_sChangeSetDesc = pszChangeSetDesc;
}

bool CSharedSourceControlMgr::SetMgr(CSourceControlMgr* pMgr)
{
	if(!pMgr)
		return false;

	if(m_pMgr && m_bOwnsMgr)
		delete m_pMgr;

	m_pMgr = pMgr;
	m_bOwnsMgr = false;
	return true;
}

void CSharedSourceControlMgr::Term()
{
	if(!m_pMgr)
		return;

	if(m_bOwnsMgr)
		m_pMgr->Term();

	if(m_pMgr && m_bOwnsMgr)
	{
		delete m_pMgr;
		m_pMgr = NULL;
	}
}

CSourceControlMgr* CSharedSourceControlMgr::GetMgr()
{
	if(!m_pMgr)
	{
		m_pMgr = new CSourceControlMgr;
		if(!m_pMgr)
			return NULL;

		m_bOwnsMgr = true;
	}

	if(!m_pMgr->IsConnected())
	{
		if(IsEqualGUID(m_ProviderID, GUID_NULL))
		{
			m_pMgr->Connect(m_sAppName, m_sChangeSetDesc, true, 0);
		}
		else
		{
			m_pMgr->SetDatabase(m_sDatabase);
			m_pMgr->SetProvider(m_ProviderID);
			m_pMgr->Connect(m_sAppName, m_sChangeSetDesc, false, 0);
		}
	}

	return m_pMgr;
}

bool CSharedSourceControlMgr::CheckOutFile(const TCHAR* szFile, long nFlags)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return false;

	return pMgr->CheckOutFile(szFile, nFlags);
}

bool CSharedSourceControlMgr::DeleteFile(const TCHAR* szFile)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return false;

	return pMgr->DeleteFile(szFile);
}

bool CSharedSourceControlMgr::SubmitFile(const TCHAR* szFile)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return false;

	return pMgr->SubmitFile(szFile);
}

bool CSharedSourceControlMgr::RevertFile(const TCHAR* szFile)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return false;

	return pMgr->RevertFile(szFile);
}

bool CSharedSourceControlMgr::AddFile(const TCHAR* szFile)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return false;

	return pMgr->AddFile(szFile, 0);
}

int CSharedSourceControlMgr::GetFileStatus(const TCHAR* szFile)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return CSourceControlMgr::SCSTATUS_UNKNOWN;

	return pMgr->GetFileStatus(szFile);
}

CSharedSourceControlMgr::EFileState CSharedSourceControlMgr::SourceControlStateForFile(const TCHAR* szFile)
{
	if(!szFile)
	{
#line 163
		LTASSERT(szFile, "CSharedSourceControlMgr::SourceControlStateForFile");
		return FILESTATE_ERROR;
	}

	if(!GetMgr())
		return FILESTATE_ERROR;

	int nStatus = GetFileStatus(szFile);
	if(nStatus == CSourceControlMgr::SCSTATUS_UNKNOWN)
		return FILESTATE_NOTCONTROLLED;

	if(!(nStatus & 0x01))
	{
		if(nStatus & 0x10)
		{
			if(nStatus & 0x02)
				return FILESTATE_CHECKEDOUT_OTHER;
			else if(nStatus & 0x04)
				return FILESTATE_CHECKEDOUT;
			else
				return FILESTATE_AVAILABLE;
		}
		else if(nStatus & 0x08)
		{
			if(nStatus & 0x02)
				return FILESTATE_CHECKEDOUT_OTHER;
			else if(nStatus & 0x04)
				return FILESTATE_CHECKEDOUT;
			else
				return FILESTATE_AVAILABLE;
		}
		else if(nStatus & 0x10000)
			return FILESTATE_CHECKEDOUT_OTHER;
		else if(nStatus & 0x20000)
			return FILESTATE_LOCKED;
	}

	if(nStatus & 0x02)
		return FILESTATE_CHECKEDOUT_OTHER;

	return FILESTATE_AVAILABLE;
}

bool CSharedSourceControlMgr::GetLatestFile(const TCHAR* szFile)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return false;

	return pMgr->GetLatestFile(szFile, 0);
}

bool CSharedSourceControlMgr::ShowHistory(const TCHAR* szFile)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return false;

	return pMgr->ShowHistory(szFile);
}

bool CSharedSourceControlMgr::EditFile(const TCHAR* szFile, long nFlags)
{
	CSourceControlMgr* pMgr = GetMgr();
	if(!pMgr)
		return false;

	return pMgr->EditFile(szFile, nFlags);
}

bool CSharedSourceControlMgr::IsConnected() const
{
	if(!m_pMgr)
		return false;

	return m_pMgr->IsConnected();
}

void CSharedSourceControlMgr::SetProvider(const TCHAR* pszProvider)
{
	GUID ProviderID;
	CLSIDFromString(CComBSTR(pszProvider), &ProviderID);
	SetProviderID(ProviderID);
}

bool CSharedSourceControlMgr::SetProject(const CProjectDirInfo& ProjectDir)
{
	if(IsConnected())
	{
		GUID ProviderID;
		CLSIDFromString(CComBSTR(ProjectDir.GetSourceControlProvider()), &ProviderID);

		GUID CurProviderID = GetProviderID();
		if(CurProviderID == ProviderID)
		{
			if(LTStrIEquals(GetDatabase(), ProjectDir.GetSourceControlDatabase()))
				return true;
		}

		Term();
	}

	SetProvider(ProjectDir.GetSourceControlProvider());
	SetDatabase(ProjectDir.GetSourceControlDatabase());
	return true;
}
