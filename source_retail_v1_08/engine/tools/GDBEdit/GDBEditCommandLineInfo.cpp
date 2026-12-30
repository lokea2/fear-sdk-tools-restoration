#include "stdafx.h"
#include "GDBEditCommandLineInfo.h"
#include "ltstrutils.h"
#include <atlconv.h>

CGDBEditCommandLineInfo::CGDBEditCommandLineInfo()
{
	m_eCommand = eCommand_None;
	m_bSilent = false;
	m_bPack = false;
}

void CGDBEditCommandLineInfo::MakeLongPathName(CString& sFileName)
{
	TCHAR szLongName[MAX_PATH];

	GetLongPathName(sFileName, szLongName, MAX_PATH);
	sFileName = szLongName;
}

void CGDBEditCommandLineInfo::ParseFlag(const char* pszParam)
{
	if(LTStrICmp(pszParam, "Output") == 0)
		m_eCommand = eCommand_Output;
	else if(LTStrICmp(pszParam, "Pack") == 0)
		m_bPack = true;
	else if(LTStrICmp(pszParam, "Window") == 0)
		m_eCommand = eCommand_Window;
	else if(LTStrICmp(pszParam, "BuildNumber") == 0)
		m_eCommand = eCommand_BuildNumber;
	else if(LTStrICmp(pszParam, "Log") == 0)
		m_eCommand = eCommand_Log;
	else if(LTStrIEquals(pszParam, "UpdateDependency"))
		m_eCommand = eCommand_UpdateDependency;
	else if(LTStrIEquals(pszParam, "Silent"))
		m_bSilent = true;
}

void CGDBEditCommandLineInfo::ParseNotFlag(const TCHAR* pszParam)
{
	if((m_eCommand == eCommand_Output) && m_sOutputFile.IsEmpty())
	{
		m_sOutputFile = pszParam;
		MakeLongPathName(m_sOutputFile);
	}
	else if((m_eCommand == eCommand_Window) && m_sWindow.IsEmpty())
	{
		m_sWindow = pszParam;
	}
	else if((m_eCommand == eCommand_BuildNumber) && m_sBuildNumber.IsEmpty())
	{
		m_sBuildNumber = pszParam;
	}
	else if((m_eCommand == eCommand_Log) && m_sLogFile.IsEmpty())
	{
		m_sLogFile = pszParam;
	}
	else if((m_eCommand == eCommand_UpdateDependency) && m_sDependencyDir.IsEmpty())
	{
		m_sDependencyDir = pszParam;
	}
	else if(m_strFileName.IsEmpty())
	{
		m_strFileName = pszParam;
		MakeLongPathName(m_strFileName);
	}
}

void CGDBEditCommandLineInfo::ParseNotFlag(const char* pszParam)
{
	if((m_eCommand == eCommand_Output) && m_sOutputFile.IsEmpty())
	{
		m_sOutputFile = pszParam;
		MakeLongPathName(m_sOutputFile);
	}
	else if((m_eCommand == eCommand_Window) && m_sWindow.IsEmpty())
	{
		m_sWindow = pszParam;
	}
	else if((m_eCommand == eCommand_BuildNumber) && m_sBuildNumber.IsEmpty())
	{
		m_sBuildNumber = pszParam;
	}
	else if((m_eCommand == eCommand_Log) && m_sLogFile.IsEmpty())
	{
		m_sLogFile = pszParam;
	}
	else if((m_eCommand == eCommand_UpdateDependency) && m_sDependencyDir.IsEmpty())
	{
		m_sDependencyDir = pszParam;
	}
	else if(m_strFileName.IsEmpty())
	{
		m_strFileName = pszParam;
		MakeLongPathName(m_strFileName);
	}
}

void CGDBEditCommandLineInfo::ParseParam(const TCHAR* pszParam, BOOL bFlag, BOOL bLast)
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

void CGDBEditCommandLineInfo::ParseParam(const char* pszParam, BOOL bFlag, BOOL bLast)
{
	if(bFlag)
		ParseFlag(pszParam);
	else
		ParseNotFlag(pszParam);

	ParseLast(bLast);
}
