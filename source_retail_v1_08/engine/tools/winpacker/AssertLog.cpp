//-----------------------------------------------------------------------------------------
// AssertLog.cpp
//
// Writes every assert that fires into <application>_AssertNN.log next to the executable.
// (Reconstructed from winpacker.exe 1.08 0x4013D0..0x403245; the same code is in the other
// FEAR tools. The original name of this file and of its functions is not known.)
//
//-----------------------------------------------------------------------------------------
#include "stdafx.h"
#include "ltassert.h"
#include "ltstrutils.h"
#include "resourceextensions.h"
#include "ltmath.h"
#include <stdio.h>
#include <time.h>
#include <string>

//the file that the asserts are written to, opened when the first assert fires
static FILE*	s_pAssertLog = NULL;

//closes the assert log
bool TermAssertLog()
{
	if(s_pAssertLog)
	{
		char szTime[9];
		_strtime(szTime);
		fprintf(s_pAssertLog, "Closed at %s\n", szTime);

		fclose(s_pAssertLog);
		s_pAssertLog = NULL;
	}

	return true;
}

//reads the product name, version and copyright out of the version resource of the executable
static void GetVersionInfo(std::string& sProductName, std::string& sFileVersion, std::string& sCopyright)
{
	char szModuleName[512];
	GetModuleFileName(GetModuleHandle(NULL), szModuleName, LTARRAYSIZE(szModuleName));

	const char* pszProductName	= "Unknown";
	const char* pszFileVersion	= "Unknown";
	const char* pszCopyright	= "Unknown";

	DWORD nHandle;
	UINT nSize = GetFileVersionInfoSize(szModuleName, &nHandle);
	if(nSize)
	{
		uint8* pVersionInfo = new uint8[nSize];
		if(pVersionInfo && GetFileVersionInfo(szModuleName, nHandle, nSize, pVersionInfo))
		{
			if(!VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904b0\\ProductName", (void**)&pszProductName, &nSize))
				VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904e4\\ProductName", (void**)&pszProductName, &nSize);
			if(!VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904b0\\FileVersion", (void**)&pszFileVersion, &nSize))
				VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904e4\\FileVersion", (void**)&pszFileVersion, &nSize);
			if(!VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904b0\\LegalCopyright", (void**)&pszCopyright, &nSize))
				VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904e4\\LegalCopyright", (void**)&pszCopyright, &nSize);
		}
	}

	sProductName	= pszProductName;
	sFileVersion	= pszFileVersion;
	sCopyright		= pszCopyright;
}

//fills in the buffer with the text centered within the specified number of columns
void CenterText(char* pszBuffer, const char* pszText, uint32 nBufferLen, uint32 nNumColumns)
{
	memset(pszBuffer, 0, nBufferLen);

	int32 nIndent = LTMAX(0, ((int32)nNumColumns - (int32)LTStrLen(pszText)) / 2);

	int32 nRemaining = (int32)nBufferLen - nIndent;
	if(nRemaining < 0)
		return;

	memset(pszBuffer, ' ', nIndent);
	pszBuffer[nIndent] = '\0';
	LTStrCpy(pszBuffer + nIndent, pszText, nRemaining);
}

//writes out the header of a new assert log
static void WriteAssertLogHeader()
{
	std::string sProductName;
	std::string sFileVersion;
	std::string sCopyright;
	GetVersionInfo(sProductName, sFileVersion, sCopyright);

	char szLine[96];

	fprintf(s_pAssertLog, "\n  ----------------------------------------------------------------------\n");
	CenterText(szLine, "Assert Log File", LTARRAYSIZE(szLine), 75);
	fprintf(s_pAssertLog, szLine);
	fprintf(s_pAssertLog, "\n");
	CenterText(szLine, sProductName.c_str(), LTARRAYSIZE(szLine), 75);
	fprintf(s_pAssertLog, szLine);
	fprintf(s_pAssertLog, "\n");
	CenterText(szLine, sFileVersion.c_str(), LTARRAYSIZE(szLine), 75);
	fprintf(s_pAssertLog, szLine);
	fprintf(s_pAssertLog, "\n");
	fprintf(s_pAssertLog, "  ----------------------------------------------------------------------\n\n");
	CenterText(szLine, sCopyright.c_str(), LTARRAYSIZE(szLine), 75);
	fprintf(s_pAssertLog, szLine);
	fprintf(s_pAssertLog, "\n\n\n");
	fprintf(s_pAssertLog, "This file contains a log of asserts that were fired during the execution of\nthe above application.\n\n");

	char szDate[9];
	char szTime[9];
	_strdate(szDate);
	_strtime(szTime);
	fprintf(s_pAssertLog, "Created at %s on %s \n\n---\n\n", szTime, szDate);
}

//returns the assert log, creating it if this is the first time it is needed
static FILE* GetAssertLog()
{
	static bool s_bTriedToOpen = false;

	if(!s_pAssertLog && !s_bTriedToOpen)
	{
		s_bTriedToOpen = true;

		//the log goes next to the executable and is named after it
		char szFilename[512];
		GetModuleFileName(GetModuleHandle(NULL), szFilename, LTARRAYSIZE(szFilename));

		std::string sBaseName(szFilename);
		int32 nExtension = CResExtUtil::GetExtensionIndex(sBaseName.c_str());
		if(nExtension >= 0)
			sBaseName.erase(nExtension - 1, std::string::npos);

		//find a log file that isn't read only
		uint32 nLogIndex = 0;
		DWORD nAttributes;
		do
		{
			LTSNPrintF(szFilename, LTARRAYSIZE(szFilename), "%s_Assert%.2d", sBaseName.c_str(), nLogIndex++);
			CResExtUtil::SetFileExtension(szFilename, LTARRAYSIZE(szFilename), "log");
			nAttributes = GetFileAttributes(szFilename);
		}
		while((nAttributes != INVALID_FILE_ATTRIBUTES) && (nAttributes & FILE_ATTRIBUTE_READONLY));

		s_pAssertLog = fopen(szFilename, "wt");
		if(!s_pAssertLog)
			return NULL;

		//don't buffer so that the log is complete even if the application crashes
		setvbuf(s_pAssertLog, NULL, _IONBF, 0);

		WriteAssertLogHeader();
	}

	return s_pAssertLog;
}

//called by the assert manager whenever an assert fires
static void AssertLogCallback(const char* sAssert, const char* sFilename, int nLine, const char* sFunction,
							  const char* sAssertText, const char* sStackDump, int iResult, void* pUserData)
{
	FILE* pLog = GetAssertLog();
	if(!pLog)
		return;

	//the text for each of the assert results, indexed by the result - LT_ASSERT_RESULT_DEBUG
	static const char* s_pszAssertResults[] = { "Debug", "Abort", "Ignore", "Continue" };

	char szTime[9];
	_strtime(szTime);

	fprintf(pLog, "Assertion Failure: %s\n\n", sAssert);
	fprintf(pLog, "%s\n\n", sAssertText);
	fprintf(pLog, "Time:\t\t%s\n", szTime);
	fprintf(pLog, "File:\t\t%s\n", sFilename);
	fprintf(pLog, "Line:\t\t%d\n", nLine);
	fprintf(pLog, "Function:\t%s\n", sFunction);
	fprintf(pLog, "Result:\t\t%s\n\n", s_pszAssertResults[iResult - LT_ASSERT_RESULT_DEBUG]);
	fprintf(pLog, sStackDump);
	fprintf(pLog, "\n---\n\n");
}

//registers the assert log with the assert manager
bool InitAssertLog()
{
	LTAssert::RegisterCallback(AssertLogCallback, NULL);
	return true;
}

//sets up the assert log when the application starts and closes it when it exits
class CAssertLogAutoInit
{
public:
	CAssertLogAutoInit();
	~CAssertLogAutoInit();
};

CAssertLogAutoInit::CAssertLogAutoInit()
{
	InitAssertLog();
}

CAssertLogAutoInit::~CAssertLogAutoInit()
{
	TermAssertLog();
}

static CAssertLogAutoInit s_AssertLogAutoInit;
