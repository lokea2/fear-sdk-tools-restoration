// DEditCommandLineInfo.cpp: the command line of the application
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "deditcommandlineinfo.h"

void CDEditCommandLineInfo::MakeLongPathName(CString& sFileName)
{
	char szLongName[MAX_PATH];

	if(GetLongPathName(sFileName, szLongName, MAX_PATH))
		sFileName = szLongName;
}

void CDEditCommandLineInfo::ParseFlag(const char* pszParam)
{
	if(LTStrIEquals(pszParam, "UpdateWorlds"))
	{
		m_eCommand = eCommand_UpdateWorlds;
	}
	else if(LTStrIEquals(pszParam, "CreateMaterialDependencies"))
	{
		m_eCommand = eCommand_CreateMaterialDependencies;
	}
	else if(LTStrIEquals(pszParam, "CreateTextureAnimationDependencies"))
	{
		m_eCommand = eCommand_CreateTextureAnimationDependencies;
	}

	ParseParamFlag(pszParam);
}

void CDEditCommandLineInfo::ParseNotFlag(const char* pszParam)
{
	if((m_eCommand == eCommand_UpdateWorlds) && m_sUpdateWorldsProject.IsEmpty())
	{
		m_sUpdateWorldsProject = pszParam;
		MakeLongPathName(m_sUpdateWorldsProject);
	}
	else if((m_eCommand == eCommand_CreateMaterialDependencies) && m_sMaterialDependenciesFile.IsEmpty())
	{
		m_sMaterialDependenciesFile = pszParam;
		MakeLongPathName(m_sMaterialDependenciesFile);
	}
	else if((m_eCommand == eCommand_CreateTextureAnimationDependencies) && m_sTextureAnimationDependenciesFile.IsEmpty())
	{
		m_sTextureAnimationDependenciesFile = pszParam;
		MakeLongPathName(m_sTextureAnimationDependenciesFile);
	}
	else if(m_strFileName.IsEmpty())
	{
		m_strFileName = pszParam;
		MakeLongPathName(m_strFileName);
	}
	else
	{
		ParseParamNotFlag(pszParam);
	}
}

void CDEditCommandLineInfo::ParseParam(const TCHAR* pszParam, BOOL bFlag, BOOL bLast)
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
