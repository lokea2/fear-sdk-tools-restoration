#include "stdafx.h"
#include "AssetSourceControl.h"
#include "PackingInterface.h"
#include "sourcecontrolmgr.h"

CAssetSourceControl::CAssetSourceControl(CWnd* pWnd) :
	m_pWnd(pWnd),
	m_pSourceControlMgr(NULL)
{
}

CAssetSourceControl::~CAssetSourceControl()
{
	Term();
}

bool CAssetSourceControl::Init(const CProjectDirInfo& ProjectDir, bool bSelectProvider)
{
	m_pSourceControlMgr = new CSourceControlMgr;
	if(!m_pSourceControlMgr)
		return false;

	return m_pSourceControlMgr->Init(ProjectDir, L"AssetBuilder", L"Change set created by Asset Builder", bSelectProvider, 3);
}

void CAssetSourceControl::Term()
{
	if(m_pSourceControlMgr)
		m_pSourceControlMgr->Term();
	delete m_pSourceControlMgr;
}

bool CAssetSourceControl::CheckOutFile(const char* pszFilename)
{
	if(!m_pSourceControlMgr)
	{
		POST_PACKING_MESSAGE(m_pWnd, eSeverity_Error, "Error: [Source Control] Not Initialized!");
		return false;
	}

	bool bResult = m_pSourceControlMgr->EditFile(pszFilename, 3);
	if(!bResult)
	{
		CString sError;
		sError.Format("Error: [Source Control] Unable to check out file: %s", pszFilename);
		const char* pszError = sError;
		POST_PACKING_MESSAGE(m_pWnd, eSeverity_Error, pszError);
	}
	return bResult;
}
