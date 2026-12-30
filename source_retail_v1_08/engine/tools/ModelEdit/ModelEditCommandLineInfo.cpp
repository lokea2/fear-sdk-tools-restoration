// ModelEditCommandLineInfo.cpp: the command line of the application
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "modeleditcommandlineinfo.h"

void CModelEditCommandLineInfo::MakeLongPathName(CString& sFileName)
{
	char szLongName[MAX_PATH];

	if(GetLongPathName(sFileName, szLongName, MAX_PATH))
		sFileName = szLongName;
}

void CModelEditCommandLineInfo::ParseFlag(const char* pszParam)
{
	if(LTStrICmp(pszParam, "UpdateModels") == 0)
	{
		m_eCommand = eCommand_UpdateModels;
	}

	ParseParamFlag(pszParam);
}

void CModelEditCommandLineInfo::ParseNotFlag(const char* pszParam)
{
	if((m_eCommand == eCommand_UpdateModels) && m_sUpdateModelsDir.IsEmpty())
	{
		m_sUpdateModelsDir = pszParam;
		MakeLongPathName(m_sUpdateModelsDir);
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

void CModelEditCommandLineInfo::ParseParam(const TCHAR* pszParam, BOOL bFlag, BOOL bLast)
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
