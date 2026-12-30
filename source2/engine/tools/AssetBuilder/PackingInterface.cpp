#include "stdafx.h"
#include "PackingInterface.h"
#include "AssetSourceControl.h"

CPackingInterface::CPackingInterface(CWnd* pWnd, IAssetSourceControl* pSourceControl, const CProjectDirInfo* pProjectDir) :
	m_pProjectDir(pProjectDir),
	m_pWnd(pWnd),
	m_pSourceControl(pSourceControl)
{
}

CPackingInterface::~CPackingInterface()
{
}

bool CPackingInterface::CheckOutFile(const char* pszFilename)
{
	if(m_pSourceControl)
		return m_pSourceControl->CheckOutFile(pszFilename);
	return false;
}

void CPackingInterface::SetFile(const char* pszFilename, const char* pszPlatform)
{
	if(!m_pWnd)
		return;

	char* pszNewFilename = LTStrDup(pszFilename);
	if(!pszNewFilename)
		return;

	char* pszNewPlatform = LTStrDup(pszPlatform);
	if(!pszNewPlatform)
	{
		delete [] pszNewFilename;
		return;
	}

	m_pWnd->PostMessage(WM_PACKING_FILE, (WPARAM)pszNewPlatform, (LPARAM)pszNewFilename);
}

void CPackingInterface::SendError(CWnd* pWnd, const char* pszMessage)
{
	POST_PACKING_MESSAGE(pWnd, eSeverity_Error, pszMessage);
}

void CPackingInterface::LogError(const char* pszMessage)
{
	POST_PACKING_MESSAGE(m_pWnd, eSeverity_Error, pszMessage);
}

void CPackingInterface::LogWarning(const char* pszMessage)
{
	POST_PACKING_MESSAGE(m_pWnd, eSeverity_Warning, pszMessage);
}

void CPackingInterface::LogMessage(const char* pszMessage)
{
	POST_PACKING_MESSAGE(m_pWnd, eSeverity_Message, pszMessage);
}

void CPackingInterface::SetProgress(float fProgress)
{
	m_pWnd->PostMessage(WM_PACKING_PROGRESS, (uint32)(LTCLAMP(fProgress, 0.0f, 1.0f) * PACKING_PROGRESS_RANGE), 0);
}
