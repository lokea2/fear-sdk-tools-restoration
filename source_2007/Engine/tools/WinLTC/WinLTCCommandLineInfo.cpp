// WinLTCCommandLineInfo.cpp : the command line of the application
//

#include "stdafx.h"
#include "WinLTCCommandLineInfo.h"
#include "LTStrUtils.h"

void CWinLTCCommandLineInfo::MakeLongPathName(CString& sFileName)
{
	char szLongName[MAX_PATH];
	GetLongPathName(sFileName, szLongName, MAX_PATH);
	sFileName = szLongName;
}

void CWinLTCCommandLineInfo::ParseFlag(const char* pszParam)
{
	if (LTStrIEquals(pszParam, "vf"))
		m_bViewFloats = true;
}

void CWinLTCCommandLineInfo::ParseNotFlag(const char* pszParam)
{
	if (m_strFileName.IsEmpty())
	{
		m_strFileName = pszParam;
		MakeLongPathName(m_strFileName);
	}
}

void CWinLTCCommandLineInfo::ParseParam(const char* pszParam, BOOL bFlag, BOOL bLast)
{
	if (bFlag)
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
