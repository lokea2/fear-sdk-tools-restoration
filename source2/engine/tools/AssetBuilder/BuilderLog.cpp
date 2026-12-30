#include "BuilderLog.h"
#include <iostream>

static const char* s_pszMessage	= "Message";
static const char* s_pszWarning	= "Warning";
static const char* s_pszError	= "Error";

static void WriteEntry(std::ostream& Stream, const char* pszFilename, const char* pszSeverity, const char* pszPlatform, const char* pszMessage)
{
	Stream << pszSeverity << ": (" << pszFilename << "): " << pszPlatform << ": " << pszMessage << std::endl;
}

CBuilderLog::CBuilderLog()
{
}

CBuilderLog::~CBuilderLog()
{
	m_File.close();
}

CBuilderLog& CBuilderLog::GetSingleton()
{
	static CBuilderLog s_Log;
	return s_Log;
}

bool CBuilderLog::Open(const char* pszFilename)
{
	m_File.close();
	m_File.clear();
	m_File.open(pszFilename);
	return m_File.is_open();
}

void CBuilderLog::SetStreams(bool bStdOut, bool bStdErr)
{
	m_bStdOut = bStdOut;
	m_bStdErr = bStdErr;
}

void CBuilderLog::LogMessage(const char* pszFilename, const char* pszPlatform, const char* pszMessage)
{
	if(m_File.is_open())
		WriteEntry(m_File, pszFilename, s_pszMessage, pszPlatform, pszMessage);
	if(m_bStdOut)
		WriteEntry(std::cout, pszFilename, s_pszMessage, pszPlatform, pszMessage);
}

void CBuilderLog::LogWarning(const char* pszFilename, const char* pszPlatform, const char* pszMessage)
{
	if(m_File.is_open())
		WriteEntry(m_File, pszFilename, s_pszWarning, pszPlatform, pszMessage);
	if(m_bStdErr)
		WriteEntry(std::cerr, pszFilename, s_pszWarning, pszPlatform, pszMessage);
}

void CBuilderLog::LogError(const char* pszFilename, const char* pszPlatform, const char* pszMessage)
{
	if(m_File.is_open())
		WriteEntry(m_File, pszFilename, s_pszError, pszPlatform, pszMessage);
	if(m_bStdErr)
		WriteEntry(std::cerr, pszFilename, s_pszError, pszPlatform, pszMessage);
}
