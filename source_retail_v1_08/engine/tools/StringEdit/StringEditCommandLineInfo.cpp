#include "stdafx.h"
#include "StringEditCommandLineInfo.h"
#include "ltstrutils.h"
#include <atlconv.h>

CStringEditCommandLineInfo::CStringEditCommandLineInfo()
{
	m_eCommand = eCommand_None;
	m_bSilent = false;
	m_bPack = false;
}

void CStringEditCommandLineInfo::MakeLongPathName(CString& sFileName)
{
	TCHAR szLongName[MAX_PATH];

	GetLongPathName(sFileName, szLongName, MAX_PATH);
	sFileName = szLongName;
}

void CStringEditCommandLineInfo::ParseFlag(const char* pszParam)
{
	if(LTStrIEquals(pszParam, "Output"))
		m_eCommand = eCommand_Output;
	else if(LTStrIEquals(pszParam, "UpdateDependency"))
		m_eCommand = eCommand_UpdateDependency;
	else if(LTStrIEquals(pszParam, "Pack"))
		m_bPack = true;
	else if(LTStrIEquals(pszParam, "Silent"))
		m_bSilent = true;
}

void CStringEditCommandLineInfo::ParseNotFlag(const TCHAR* pszParam)
{
	if((m_eCommand == eCommand_Output) && m_sOutputFile.IsEmpty())
	{
		m_sOutputFile = pszParam;
		MakeLongPathName(m_sOutputFile);
	}
	else if((m_eCommand == eCommand_UpdateDependency) && m_sDependencyDir.IsEmpty())
	{
		m_sDependencyDir = pszParam;
		MakeLongPathName(m_sDependencyDir);
	}
	else if(m_strFileName.IsEmpty())
	{
		m_strFileName = pszParam;
		MakeLongPathName(m_strFileName);
	}
}

void CStringEditCommandLineInfo::ParseNotFlag(const char* pszParam)
{
	if((m_eCommand == eCommand_Output) && m_sOutputFile.IsEmpty())
	{
		m_sOutputFile = pszParam;
		MakeLongPathName(m_sOutputFile);
	}
	else if((m_eCommand == eCommand_UpdateDependency) && m_sDependencyDir.IsEmpty())
	{
		m_sDependencyDir = pszParam;
		MakeLongPathName(m_sDependencyDir);
	}
	else if(m_strFileName.IsEmpty())
	{
		m_strFileName = pszParam;
		MakeLongPathName(m_strFileName);
	}
}

void CStringEditCommandLineInfo::ParseParam(const TCHAR* pszParam, BOOL bFlag, BOOL bLast)
{
	if(bFlag)
	{
		USES_CONVERSION;
		ParseFlag(T2CA(pszParam));
	}
	else
	{
		ParseNotFlag(pszParam);
	}

	ParseLast(bLast);
}

void CStringEditCommandLineInfo::ParseParam(const char* pszParam, BOOL bFlag, BOOL bLast)
{
	if(bFlag)
		ParseFlag(pszParam);
	else
		ParseNotFlag(pszParam);

	ParseLast(bLast);
}
