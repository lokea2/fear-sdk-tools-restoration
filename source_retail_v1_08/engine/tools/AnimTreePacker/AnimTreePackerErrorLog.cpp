#include "stdafx.h"
#include "AnimTreePackerErrorLog.h"
#include "AnimTreeProcessor.h"
#include "ltstrutils.h"
#include <time.h>

CAnimTreePackerErrorLog* g_pErrorLog = NULL;

CAnimTreePackerErrorLog::CAnimTreePackerErrorLog()
{
	m_szDirectory = NULL;
	m_pFile = NULL;
	m_bError = false;
}

void CAnimTreePackerErrorLog::Init(const char* szDirectory)
{
	m_szDirectory = szDirectory;
	g_pErrorLog = this;
}

void CAnimTreePackerErrorLog::Open()
{
	std::string strFile = m_szDirectory;
	strFile += "AnimTreePackerError.log";
	m_pFile = fopen(strFile.c_str(), "w");

	char szDate[32];
	char szTime[32];
	_tzset();
	_strdate(szDate);
	_strtime(szTime);
	fprintf(m_pFile, "------------ AnimTreePacker Errors ------------\n");
	fprintf(m_pFile, "%s  %s\n\n", szDate, szTime);
}

void CAnimTreePackerErrorLog::Term()
{
	if (m_pFile)
	{
		fclose(m_pFile);
		m_pFile = NULL;
	}
}

void CAnimTreePackerErrorLog::Error(const char* szError)
{
	m_bError = true;
	printf("%s\n", szError);
	if (!m_pFile)
		Open();
	if (m_pFile)
		fprintf(m_pFile, "%s\n", szError);
}

void CAnimTreePackerErrorLog::AmbiguousMatches(const ANIM_PATTERN* pPattern, const std::vector<ANIM_PATTERN*>& lstDiscarded)
{
	if (!pPattern)
		return;

	char szError[128];
	sprintf(szError, "ERROR: Ambiguous matches found for record: %s", pPattern->strName.c_str());
	Error(szError);
	Error("Discarding records:");

	std::vector<ANIM_PATTERN*>::const_iterator it;
	for (it = lstDiscarded.begin(); it != lstDiscarded.end(); ++it)
	{
		sprintf(szError, "   %s\n", (*it)->strName.c_str());
		Error(szError);
	}
}
