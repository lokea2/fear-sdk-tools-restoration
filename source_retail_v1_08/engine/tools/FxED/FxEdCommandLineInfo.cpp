//------------------------------------------------------------------
//
//   MODULE  : FXEDCOMMANDLINEINFO.CPP
//
//   PURPOSE : Implements class CFxEdCommandLineInfo
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "FxEdCommandLineInfo.h"
#include "ltstrutils.h"

void CFxEdCommandLineInfo::MakeLongPath(CString &sPath)
{
	char sLongPath[MAX_PATH];
	if (GetLongPathName(sPath, sLongPath, sizeof(sLongPath)))
		sPath = sLongPath;
}

void CFxEdCommandLineInfo::ParseParamFlag(const char *pszParam)
{
	if (LTStrIEquals(pszParam, "UpdateFx"))
		m_bUpdateFx = TRUE;

	CCommandLineInfo::ParseParamFlag(pszParam);
}

void CFxEdCommandLineInfo::ParseParamNotFlag(const char *pszParam)
{
	if (m_bUpdateFx == TRUE && m_sUpdateDir.IsEmpty())
	{
		m_sUpdateDir = pszParam;
		MakeLongPath(m_sUpdateDir);
	}
	else if (m_strFileName.IsEmpty())
	{
		m_strFileName = pszParam;
		MakeLongPath(m_strFileName);
	}
	else
	{
		CCommandLineInfo::ParseParamNotFlag(pszParam);
	}
}

void CFxEdCommandLineInfo::ParseParam(const char *pszParam, BOOL bFlag, BOOL bLast)
{
	if (bFlag)
	{
		USES_CONVERSION;
		ParseParamFlag(T2CA(pszParam));
	}
	else
		ParseParamNotFlag(pszParam);

	ParseLast(bLast);
}
