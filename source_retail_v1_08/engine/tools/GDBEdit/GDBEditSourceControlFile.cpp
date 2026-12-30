// A file that is saved and checked out with the database. See GDBEditSourceControlFile.h about the names.
#include "stdafx.h"
#include "GDBEditSourceControlFile.h"
#include "GDBEdit.h"

bool CGDBEditSourceControlFile::SaveAndCheckIn()
{
	if (!Save())
		return false;
	if (!(GetStatus() & STATUS_CHECKED_OUT))
		return true;
	return CheckIn();
}

bool CGDBEditSourceControlFile::UndoIfCheckedOut()
{
	if (!(GetStatus() & STATUS_CHECKED_OUT))
		return true;
	return UndoCheckOut();
}

uint32 CGDBEditSourceControlFile::GetStatus()
{
	uint32 nStatus = STATUS_MANAGED;
	std::wstring sFile;
	GetFileName(sFile);
	switch (theApp.m_GDBEditMgr.GetSourceControl().GetStatus(sFile.c_str()))
	{
	case CGDBEditSourceControl::STATUS_CHECKED_OUT:
	case CGDBEditSourceControl::STATUS_UNUSED:
		nStatus |= STATUS_CHECKED_OUT;
		break;
	case CGDBEditSourceControl::STATUS_AVAILABLE:
		nStatus |= STATUS_AVAILABLE;
		break;
	}
	return nStatus;
}

bool CGDBEditSourceControlFile::Add()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;
	std::wstring sFile;
	GetFileName(sFile);
	if (theApp.m_GDBEditMgr.GetSourceControl().IsUnderSourceControl(sFile.c_str()))
		return true;
	return theApp.m_GDBEditMgr.GetSourceControl().Add(sFile.c_str());
}

bool CGDBEditSourceControlFile::CheckIn()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;
	std::wstring sFile;
	GetFileName(sFile);
	switch (theApp.m_GDBEditMgr.GetSourceControl().GetStatus(sFile.c_str()))
	{
	case CGDBEditSourceControl::STATUS_CHECKED_OUT:
	case CGDBEditSourceControl::STATUS_UNUSED:
		return theApp.m_GDBEditMgr.GetSourceControl().CheckIn(sFile.c_str());
	case CGDBEditSourceControl::STATUS_AVAILABLE:
		return true;
	}
	return false;
}

bool CGDBEditSourceControlFile::CheckOut()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;
	std::wstring sFile;
	GetFileName(sFile);
	switch (theApp.m_GDBEditMgr.GetSourceControl().GetStatus(sFile.c_str()))
	{
	case CGDBEditSourceControl::STATUS_CHECKED_OUT:
	case CGDBEditSourceControl::STATUS_UNUSED:
		return true;
	case CGDBEditSourceControl::STATUS_AVAILABLE:
		return theApp.m_GDBEditMgr.GetSourceControl().CheckOut(sFile.c_str());
	}
	return false;
}

bool CGDBEditSourceControlFile::UndoCheckOut()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;
	std::wstring sFile;
	GetFileName(sFile);
	switch (theApp.m_GDBEditMgr.GetSourceControl().GetStatus(sFile.c_str()))
	{
	case CGDBEditSourceControl::STATUS_CHECKED_OUT:
	case CGDBEditSourceControl::STATUS_UNUSED:
		return theApp.m_GDBEditMgr.GetSourceControl().UndoCheckOut(sFile.c_str());
	case CGDBEditSourceControl::STATUS_AVAILABLE:
		return true;
	}
	return false;
}

void CGDBEditSourceControlFile::SetModified(bool bModified)
{
	m_bModified = bModified;
	if (bModified)
		theApp.m_GDBEditMgr.m_bModified = true;
}

bool CGDBEditSourceControlFile::GetFileTime(uint32* pTime)
{
	*pTime = 0;
	std::wstring sFile;
	GetFileName(sFile);
	if (sFile.empty() || !sFile[0])
		return false;
	const wchar_t* szFileName = sFile.c_str();
	HANDLE hFile = ::CreateFile(szFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile != INVALID_HANDLE_VALUE)
	{
		FILETIME Time;
		::GetFileTime(hFile, NULL, NULL, &Time);
		::CloseHandle(hFile);
		::FileTimeToDosDateTime(&Time, (LPWORD)pTime + 1, (LPWORD)pTime);
	}
	else
		*pTime = 0;
	return true;
}

// Whether the file has been changed by another program
bool CGDBEditSourceControlFile::Refresh()
{
	uint32 nFileTime;
	if (!GetFileTime(&nFileTime))
		return false;
	if (m_nFileTime == nFileTime)
		return false;
	m_nFileTime = nFileTime;
	return true;
}
