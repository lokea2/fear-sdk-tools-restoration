// What happens after a crash: a window, a log, a dump and an e-mail. (All names in this file are ours.)
#include "stdafx.h"
#include <stdio.h>
#include <string>
#include <time.h>
#include <direct.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <imagehlp.h>
#include "ExceptionHandler.h"
#include "StackTrace.h"
#include "CrashDlg.h"
#include "ProgressDlg.h"
#include "PJNSMTP.h"
#include "resource.h"

HWND	g_hMainWnd;
int		g_nDumpFlags;
char	g_szEmail[64];
char	g_szComment[512];

static const char* GetExceptionName(DWORD dwCode)
{
	switch (dwCode)
	{
	case EXCEPTION_ACCESS_VIOLATION:			return "Access Violation";
	case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:		return "Array Bounds Exceeded";
	case EXCEPTION_BREAKPOINT:					return "Breakpoint";
	case EXCEPTION_DATATYPE_MISALIGNMENT:		return "Datatype Misalignment";
	case EXCEPTION_FLT_DENORMAL_OPERAND:		return "Float Denormal Operand";
	case EXCEPTION_FLT_DIVIDE_BY_ZERO:			return "Float Divide By Zero";
	case EXCEPTION_FLT_INEXACT_RESULT:			return "Float Inexact Result";
	case EXCEPTION_FLT_INVALID_OPERATION:		return "Float Invalid Operation";
	case EXCEPTION_FLT_OVERFLOW:				return "Float Overflow";
	case EXCEPTION_FLT_STACK_CHECK:				return "Float Stack Check";
	case EXCEPTION_FLT_UNDERFLOW:				return "Float Underflow";
	case EXCEPTION_ILLEGAL_INSTRUCTION:			return "Illegal Instruction";
	case EXCEPTION_IN_PAGE_ERROR:				return "In Page Error";
	case EXCEPTION_INT_DIVIDE_BY_ZERO:			return "Integer Divide By Zero";
	case EXCEPTION_INT_OVERFLOW:				return "Integer Overflow";
	case EXCEPTION_INVALID_DISPOSITION:			return "Invalid Disposition";
	case EXCEPTION_NONCONTINUABLE_EXCEPTION:	return "Noncontinuable Exception";
	case EXCEPTION_PRIV_INSTRUCTION:			return "Private Instruction";
	case EXCEPTION_SINGLE_STEP:					return "Single Step";
	case EXCEPTION_STACK_OVERFLOW:				return "Stack Overflow";
	}
	return "Unknown exception";
}

// (texts of the Platform SDK's documentation of EXCEPTION_RECORD)
static const char* GetExceptionDescription(DWORD dwCode)
{
	switch (dwCode)
	{
	case EXCEPTION_ACCESS_VIOLATION:
		return "The thread tried to read from or write to a virtual address for which it does not have the appropriate access.";
	case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
		return "The thread tried to access an array element that is out of bounds and the underlying hardware supports bounds checking.";
	case EXCEPTION_BREAKPOINT:
		return "A breakpoint was encountered.";
	case EXCEPTION_DATATYPE_MISALIGNMENT:
		return "The thread tried to read or write data that is misaligned on hardware that does not provide alignment. For example, 16-bit values must be aligned on 2-byte boundaries; 32-bit values on 4-byte boundaries, and so on.";
	case EXCEPTION_FLT_DENORMAL_OPERAND:
		return "One of the operands in a floating-point operation is denormal. A denormal value is one that is too small to represent as a standard floating-point value.";
	case EXCEPTION_FLT_DIVIDE_BY_ZERO:
		return "The thread tried to divide a floating-point value by a floating-point divisor of zero.";
	case EXCEPTION_FLT_INEXACT_RESULT:
		return "The result of a floating-point operation cannot be represented exactly as a decimal fraction.";
	case EXCEPTION_FLT_INVALID_OPERATION:
		return "This exception represents any floating-point exception not included in this list.";
	case EXCEPTION_FLT_OVERFLOW:
		return "The exponent of a floating-point operation is greater than the magnitude allowed by the corresponding type.";
	case EXCEPTION_FLT_STACK_CHECK:
		return "The stack overflowed or underflowed as the result of a floating-point operation.";
	case EXCEPTION_FLT_UNDERFLOW:
		return "The exponent of a floating-point operation is less than the magnitude allowed by the corresponding type.";
	case EXCEPTION_ILLEGAL_INSTRUCTION:
		return "The thread tried to execute an invalid instruction.";
	case EXCEPTION_IN_PAGE_ERROR:
		return "The thread tried to access a page that was not present, and the system was unable to load the page. For example, this exception might occur if a network connection is lost while running a program over the network.";
	case EXCEPTION_INT_DIVIDE_BY_ZERO:
		return "The thread tried to divide an integer value by an integer divisor of zero.";
	case EXCEPTION_INT_OVERFLOW:
		return "The result of an integer operation caused a carry out of the most significant bit of the result.";
	case EXCEPTION_INVALID_DISPOSITION:
		return "An exception handler returned an invalid disposition to the exception dispatcher. Programmers using a high-level language such as C should never encounter this exception.";
	case EXCEPTION_NONCONTINUABLE_EXCEPTION:
		return "The thread tried to continue execution after a noncontinuable exception occurred.";
	case EXCEPTION_PRIV_INSTRUCTION:
		return "The thread tried to execute an instruction whose operation is not allowed in the current machine mode.";
	case EXCEPTION_SINGLE_STEP:
		return "A trace trap or other single-instruction mechanism signaled that one instruction has been executed.";
	case EXCEPTION_STACK_OVERFLOW:
		return "The thread used up its stack.";
	}
	return "No description available";
}

static bool FindFileInFolder(const char* pszFolder, const char* pszFile, char* pszPath, unsigned int nSize)
{
	char szPath[MAX_PATH];
	strncpy(szPath, pszFolder, sizeof(szPath));
	strncat(szPath, "\\", sizeof(szPath));
	strncat(szPath, pszFile, sizeof(szPath));
	DWORD dwAttributes = GetFileAttributes(szPath);
	if (dwAttributes == INVALID_FILE_ATTRIBUTES || (dwAttributes & FILE_ATTRIBUTE_DIRECTORY))
		return false;

	strncpy(pszPath, pszFolder, nSize);
	strncat(pszPath, "\\", nSize);
	strncat(pszPath, pszFile, nSize);
	return true;
}

static bool IsAbsolutePath(const char* pszPath)
{
	if (*pszPath == '\\' || *pszPath == '/')
		return true;
	for (const char* p = pszPath; *p && *p != '\\' && *p != '/'; p++)
	{
		if (*p == ':')
			return true;
	}
	return false;
}

// looks for dump.cfg in the folder of the program and in those above it
static bool FindConfigFile(const char* pszAppPath, char* pszConfig, unsigned int nSize)
{
	char szAppPath[MAX_PATH];
	if (IsAbsolutePath(pszAppPath))
		strncpy(szAppPath, pszAppPath, sizeof(szAppPath));
	else
	{
		char szPath[MAX_PATH];
		_getcwd(szPath, sizeof(szPath));
		strncat(szPath, "\\", sizeof(szPath));
		strncat(szPath, pszAppPath, sizeof(szPath));
		PathCanonicalize(szAppPath, szPath);
	}

	char szFolder[MAX_PATH];
	strncpy(szFolder, szAppPath, sizeof(szFolder));
	for (;;)
	{
		int nSlash = 0;
		for (int i = 0; szFolder[i]; i++)
		{
			if (szFolder[i] == '\\' || szFolder[i] == '/')
				nSlash = i;
		}
		szFolder[nSlash] = 0;
		if (!szFolder[0])
			return false;
		if (FindFileInFolder(szFolder, "dump.cfg", pszConfig, nSize))
			return true;
	}
}

static void ProcessMessages()
{
	MSG Msg;
	while (PeekMessage(&Msg, NULL, 0, 0, PM_REMOVE))
	{
		TranslateMessage(&Msg);
		DispatchMessage(&Msg);
	}
}

static BOOL CALLBACK MiniDumpCallback(void* pParam, const PMINIDUMP_CALLBACK_INPUT pInput, PMINIDUMP_CALLBACK_OUTPUT pOutput)
{
	ProcessMessages();
	return TRUE;
}

// makes the file, with its folders, or makes it writable
static bool PrepareFile(char* pszPath)
{
	DWORD dwAttributes = GetFileAttributes(pszPath);
	if (dwAttributes != INVALID_FILE_ATTRIBUTES)
	{
		if (dwAttributes & FILE_ATTRIBUTE_READONLY)
		{
			if (!SetFileAttributes(pszPath, dwAttributes & ~FILE_ATTRIBUTE_READONLY))
				return false;
		}
		return true;
	}

	static char szTempPath[256];
	static char szTempFile[256];
	GetTempPath(sizeof(szTempPath), szTempPath);
	GetTempFileName(szTempPath, "mlp", 0, szTempFile);
	FILE* pFile = fopen(szTempFile, "w");
	if (!pFile)
		return false;
	fclose(pFile);

	SHFILEOPSTRUCT Op = { 0 };
	int nFromLength = strlen(szTempFile);
	int nToLength = strlen(pszPath);
	szTempFile[nFromLength + 1] = 0;
	pszPath[nToLength + 1] = 0;
	Op.hwnd = NULL;
	Op.wFunc = FO_MOVE;
	Op.pFrom = szTempFile;
	Op.pTo = pszPath;
	Op.fFlags = FOF_NOCONFIRMMKDIR | FOF_NOCONFIRMATION;
	return SHFileOperation(&Op) == 0;
}

static void CenterText(const char* pszText, char* pszOut, unsigned int nSize, int nWidth)
{
	memset(pszOut, 0, nSize);
	int nPad = max(0, (nWidth - (int)strlen(pszText)) / 2);
	if ((int)(nSize - nPad) >= 0)
	{
		memset(pszOut, ' ', nPad);
		pszOut[nPad] = 0;
		strncpy(pszOut + nPad, pszText, nSize - nPad);
	}
}

static void FormatFileSize(unsigned __int64 nBytes, char* pszOut, unsigned int nSize)
{
	if (nBytes >= (unsigned __int64)100 * 1024 * 1024 * 1024 * 1024)
	{
		unsigned __int64 nTB = (unsigned __int64)1024 * 1024 * 1024 * 1024;
		_snprintf(pszOut, nSize, "%.3f TB", (double)nBytes / (double)nTB);
		return;
	}
	if (nBytes >= (unsigned __int64)100 * 1024 * 1024 * 1024)
	{
		_snprintf(pszOut, nSize, "%.3f", (double)nBytes / (1024.0 * 1024.0 * 1024.0));
		char* pszPoint = strchr(pszOut, '.');
		if (pszPoint)
		{
			if (pszPoint - pszOut < 3 && strlen(pszOut) > 4)
				pszOut[4] = 0;
			else
				*pszPoint = 0;
		}
		strncat(pszOut, " GB", nSize);
	}
	else if (nBytes >= 1024 * 1024)
	{
		_snprintf(pszOut, nSize, "%.3f", (double)nBytes / (1024.0 * 1024.0));
		char* pszPoint = strchr(pszOut, '.');
		if (pszPoint)
		{
			if (pszPoint - pszOut < 3 && strlen(pszOut) > 4)
				pszOut[4] = 0;
			else
				*pszPoint = 0;
		}
		strncat(pszOut, " MB", nSize);
	}
	else if (nBytes >= 1024)
	{
		_snprintf(pszOut, nSize, "%.3f", (double)nBytes / 1024.0);
		char* pszPoint = strchr(pszOut, '.');
		if (pszPoint)
		{
			if (pszPoint - pszOut < 3 && strlen(pszOut) > 4)
				pszOut[4] = 0;
			else
				*pszPoint = 0;
		}
		strncat(pszOut, " KB", nSize);
	}
	else
		_snprintf(pszOut, nSize, "%I64d B", nBytes);
}

// 1234567 -> 1,234,567
static void InsertCommas(char* pszNumber, int nSize)
{
	int nLength = strlen(pszNumber);
	int nDigits = 0;
	for (int i = nLength - 1; i >= 0; i--)
	{
		if (isdigit(pszNumber[i]))
			nDigits++;
		if (nDigits == 4)
		{
			memmove(&pszNumber[i + 2], &pszNumber[i + 1], nLength - i - 1);
			nLength++;
			pszNumber[i + 1] = ',';
			if (nLength >= nSize)
				return;
			nDigits = 1;
		}
	}
}

static bool WriteLog(const char* pszLog, const char* pszAppPath, const void* pVersionInfo, const char* pszException,
	const char* pszStackTrace, const char* pszComment)
{
	FILE* pFile = fopen(pszLog, "wt");
	if (!pFile)
		return false;

	static char* pszProduct = NULL;
	if (pVersionInfo)
	{
		UINT nLen;
		if (!VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904b0\\ProductName", (void**)&pszProduct, &nLen))
			VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904e4\\ProductName", (void**)&pszProduct, &nLen);
	}
	if (!pszProduct)
		pszProduct = PathFindFileName(pszAppPath);
	static char* pszVersion = NULL;
	if (pVersionInfo)
	{
		UINT nLen;
		if (!VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904b0\\FileVersion", (void**)&pszVersion, &nLen))
			VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904e4\\FileVersion", (void**)&pszVersion, &nLen);
	}
	if (!pszVersion)
		pszVersion = "[Unknown Version]";
	static char* pszCopyright = NULL;
	if (pVersionInfo)
	{
		UINT nLen;
		if (!VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904b0\\LegalCopyright", (void**)&pszCopyright, &nLen))
			VerQueryValue(pVersionInfo, "\\StringFileInfo\\040904e4\\LegalCopyright", (void**)&pszCopyright, &nLen);
	}
	if (!pszCopyright)
		pszCopyright = "Copyright \xA9 2006 Monolith Productions, Inc.";

	static char szLine[96];
	fprintf(pFile, "\n  ----------------------------------------------------------------------\n");
	CenterText("Crash Log File", szLine, sizeof(szLine), 75);
	fprintf(pFile, szLine);
	fprintf(pFile, "\n");
	CenterText(pszProduct, szLine, sizeof(szLine), 75);
	fprintf(pFile, szLine);
	fprintf(pFile, "\n");
	CenterText(pszVersion, szLine, sizeof(szLine), 75);
	fprintf(pFile, szLine);
	fprintf(pFile, "\n");
	fprintf(pFile, "  ----------------------------------------------------------------------\n\n");
	CenterText(pszCopyright, szLine, sizeof(szLine), 75);
	fprintf(pFile, szLine);
	fprintf(pFile, "\n\n\n");
	fprintf(pFile, "This file contains a log of a crash that occurred during the execution of\nthe above application.\n\n");

	static char szDate[9];
	static char szTime[9];
	_strdate(szDate);
	_strtime(szTime);
	fprintf(pFile, "Occurred at %s on %s \n\n---\n\n\n", szTime, szDate);
	fprintf(pFile, "Exception\n---\n");
	fprintf(pFile, pszException);
	fprintf(pFile, "\n\n\n");

	static WIN32_FILE_ATTRIBUTE_DATA Data;
	static SYSTEMTIME TimeUTC;
	static SYSTEMTIME Time;
	static char szText[256];
	GetFileAttributesEx(pszAppPath, GetFileExInfoStandard, &Data);
	FileTimeToSystemTime(&Data.ftLastWriteTime, &TimeUTC);
	SystemTimeToTzSpecificLocalTime(NULL, &TimeUTC, &Time);
	unsigned __int64 nFileSize = ((unsigned __int64)Data.nFileSizeHigh << 32) | Data.nFileSizeLow;
	FormatFileSize(nFileSize, szText, sizeof(szText));
	fprintf(pFile, "Application\n---\n");
	fprintf(pFile, "Path:\t\t%s\n", pszAppPath);
	fprintf(pFile, "Size:\t\t%s", szText);
	memset(szText, 0, sizeof(szText));
	_snprintf(szText, sizeof(szText), "%I64d", nFileSize);
	OutputDebugString(szText);
	InsertCommas(szText, sizeof(szText));
	fprintf(pFile, " (%s bytes)\n", szText);
	fprintf(pFile, "Date:\t\t%.2d/%.2d/%.2d, %.2d:%.2d:%.2d\n", Time.wMonth, Time.wDay, Time.wYear, Time.wHour, Time.wMinute, Time.wSecond);
	fprintf(pFile, "Version:\t%s\n", pszVersion);
	fprintf(pFile, "\n\n\n");
	fprintf(pFile, "Comment\n---\n");
	fprintf(pFile, pszComment);
	fprintf(pFile, "\n\n\n");

	fprintf(pFile, "System Information\n---\n");
	DWORD dwSize = sizeof(szText);
	GetUserName(szText, &dwSize);
	fprintf(pFile, "Username:\t%s\n", szText);
	dwSize = sizeof(szText);
	GetComputerName(szText, &dwSize);
	fprintf(pFile, "Machine:\t%s", szText);
	fprintf(pFile, "\n\n\n");
	fprintf(pFile, "Stack\n---\n");
	fprintf(pFile, pszStackTrace);
	fprintf(pFile, "\n\n\n");
	fclose(pFile);
	return true;
}

// Appends pszSource to pszDest, nSize is the size of the whole buffer.
void SafeStrCat(char* pszDest, const char* pszSource, int nSize)
{
	int nLen = pszDest ? strlen(pszDest) : 0;
	int nLeft = nSize - nLen - 1;
	strncat(pszDest, pszSource, nLeft);
	pszDest[nLen + nLeft] = 0;
}

// PATH\FEAR\BUILD\APP.EXE\COMPUTER\USERnn.dmp, with the first free number
void GetDumpPath(char* pszPath, unsigned int nSize, const char* pszConfig, const char* pszAppPath, const char* pszBuild, const char* pszKey)
{
	strncpy(pszPath, "", nSize);
	if (!GetPrivateProfileString("General", pszKey, "", pszPath, nSize, pszConfig))
		return;
	if (pszPath[strlen(pszPath) - 1] != '\\')
		strncat(pszPath, "\\", nSize);
	strncat(pszPath, "FEAR", nSize);
	strncat(pszPath, "\\", nSize);
	strncat(pszPath, pszBuild, nSize);
	strncat(pszPath, "\\", nSize);
	strncat(pszPath, PathFindFileName(pszAppPath), nSize);
	strncat(pszPath, "\\", nSize);

	static char szName[128];
	DWORD dwSize = sizeof(szName);
	GetComputerName(szName, &dwSize);
	strncat(pszPath, szName, nSize);
	strncat(pszPath, "\\", nSize);
	dwSize = sizeof(szName);
	GetUserName(szName, &dwSize);
	strncat(pszPath, szName, nSize);
	for (int i = 0; pszPath[i]; i++)
	{
		if (pszPath[i] == ' ')
			pszPath[i] = '_';
	}

	static char szNumber[12];
	int nLength = strlen(pszPath);
	int nNumber = 0;
	_snprintf(szNumber, sizeof(szNumber), "%.2d.dmp", nNumber);
	strncat(pszPath, szNumber, nSize);
	while (GetFileAttributes(pszPath) != INVALID_FILE_ATTRIBUTES)
	{
		nNumber++;
		pszPath[nLength] = 0;
		_snprintf(szNumber, sizeof(szNumber), "%.2d.dmp", nNumber);
		strncat(pszPath, szNumber, nSize);
	}
}

int FindExtension(const char* pszPath)
{
	int nLength = pszPath ? strlen(pszPath) : 0;
	for (int i = nLength - 1; i >= 0; i--)
	{
		if (pszPath[i] == '.')
			return i + 1;
		if (pszPath[i] == '/' || pszPath[i] == '\\')
			break;
	}
	return -1;
}

static bool SetExtension(char* pszPath, unsigned int nSize, const char* pszExtension)
{
	if (!pszPath || !pszExtension)
		return false;
	int nExtension = FindExtension(pszPath);
	if (nExtension < 0)
	{
		char szPoint[2];
		szPoint[0] = '.';
		szPoint[1] = 0;
		strncat(pszPath, szPoint, nSize);
		strncat(pszPath, pszExtension, nSize);
	}
	else
		strncpy(pszPath + nExtension, pszExtension, nSize - nExtension);
	return true;
}

LONG WriteDump(EXCEPTION_POINTERS* pException, char* pszPath, unsigned int nSize)
{
	SetExtension(pszPath, nSize, "tmp");
	HANDLE hFile = CreateFile(pszPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return EXCEPTION_CONTINUE_SEARCH;

	MINIDUMP_EXCEPTION_INFORMATION Info;
	Info.ClientPointers = TRUE;
	Info.ExceptionPointers = pException;
	Info.ThreadId = GetCurrentThreadId();
	MINIDUMP_CALLBACK_INFORMATION Callback;
	Callback.CallbackRoutine = MiniDumpCallback;
	Callback.CallbackParam = hFile;
	MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hFile, (MINIDUMP_TYPE)g_nDumpFlags, &Info, NULL, &Callback);
	CloseHandle(hFile);

	static char szDump[256];
	strcpy(szDump, pszPath);
	SetExtension(szDump, sizeof(szDump), "dmp");
	MoveFileEx(pszPath, szDump, MOVEFILE_WRITE_THROUGH | MOVEFILE_REPLACE_EXISTING);
	return EXCEPTION_EXECUTE_HANDLER;
}

// Sends the report by mail. Server, domain and addresses are in dump.cfg; without a server nothing is sent.
static bool SendReport(const char* pszConfig, const char* pszEmail, const void* pVersionInfo, const char* pszAppPath,
	const char* pszLog, const char* pszDump)
{
	static char szServer[64];
	if (!GetPrivateProfileString("General", "SMTP", "", szServer, sizeof(szServer), pszConfig))
		return false;

	// only computers of the given domain send
	static char szDomain[64];
	static char szComputerDomain[64];
	GetPrivateProfileString("General", "Domain", "", szDomain, sizeof(szDomain), pszConfig);
	if (szDomain[0])
	{
		DWORD nSize = sizeof(szComputerDomain);
		GetComputerNameEx(ComputerNameDnsDomain, szComputerDomain, &nSize);
		if (_stricmp(szDomain, szComputerDomain) != 0)
			return false;
	}

	// a name without @ is looked up in the section [Email]
	static char szEmail[64];
	const char* pszAddress = pszEmail;
	if (!strrchr(pszEmail, '@'))
	{
		GetPrivateProfileString("Email", pszEmail, pszEmail, szEmail, sizeof(szEmail), pszConfig);
		pszAddress = szEmail;
	}

	try
	{
		CPJNSMTPConnection Connection;
		Connection.Connect(szServer);

		static UINT nLen;
		static char* pszProduct = NULL;
		if (pVersionInfo)
		{
			if (!VerQueryValue((void*)pVersionInfo, "\\StringFileInfo\\040904b0\\ProductName", (void**)&pszProduct, &nLen))
				VerQueryValue((void*)pVersionInfo, "\\StringFileInfo\\040904e4\\ProductName", (void**)&pszProduct, &nLen);
		}
		if (!pszProduct)
			pszProduct = PathFindFileName(pszAppPath);

		static char szSubject[256];
		_snprintf(szSubject, sizeof(szSubject), "FEAR Crash Report - %s", pszProduct);

		CPJNSMTPMessage Message;
		Message.AddRecipient(CPJNSMTPAddress(pszAddress));
		Message.m_sSubject = szSubject;
		Message.m_From = CPJNSMTPAddress(pszAddress);
		Message.SetMime(TRUE);

		static char szBody[0x2000];
		FILE* pFile = fopen(pszLog, "rt");
		if (pFile)
		{
			// the end mark lands one character too far (authors' mistake)
			int nRead = fread(szBody, 1, sizeof(szBody) - 1, pFile);
			szBody[nRead + 1] = 0;
			fclose(pFile);
		}
		SafeStrCat(szBody, "Files\r\n---\r\n", sizeof(szBody));
		const char* pszSlash = strrchr(pszLog, '\\');
		if (pszSlash)
		{
			strncat(szBody, pszLog, pszSlash - pszLog);
			SafeStrCat(szBody, "\r\n", sizeof(szBody));
		}
		SafeStrCat(szBody, pszLog, sizeof(szBody));
		SafeStrCat(szBody, "\r\n", sizeof(szBody));
		SafeStrCat(szBody, pszDump, sizeof(szBody));
		SafeStrCat(szBody, "\r\n", sizeof(szBody));
		Message.AddTextBody(szBody);
		Connection.SendMessage(Message);
	}
	catch (CSMTPException* pException)
	{
		// pException is not deleted (authors' mistake)
	}
	return true;
}

LONG WINAPI TopLevelExceptionFilter(EXCEPTION_POINTERS* pException)
{
	UINT nErrorMode = SetErrorMode(0);
	SetErrorMode(nErrorMode);
	bool bSilent = false;
	if (nErrorMode & SEM_NOGPFAULTERRORBOX)
		bSilent = true;

	static bool s_bInHandler = false;
	if (s_bInHandler)
		return EXCEPTION_EXECUTE_HANDLER;
	if (!pException || !pException->ExceptionRecord)
		return EXCEPTION_CONTINUE_SEARCH;
	s_bInHandler = true;

	static char szException[256];
	static char szStackTrace[4096];
	static char szAppPath[512];
	static char VersionInfo[8192];
	DWORD dwCode = pException->ExceptionRecord->ExceptionCode;
	_snprintf(szException, sizeof(szException), "%s (0x%.8X)\r\n%s", GetExceptionName(dwCode), dwCode, GetExceptionDescription(dwCode));
	GetStackTrace(szStackTrace, sizeof(szStackTrace), 0, 512, pException->ContextRecord);
	HMODULE hModule = GetModuleHandle(NULL);
	GetModuleFileName(hModule, szAppPath, sizeof(szAppPath));
	GetFileVersionInfo(szAppPath, 0, sizeof(VersionInfo), VersionInfo);

	if (g_hMainWnd && IsWindow(g_hMainWnd))
	{
		DestroyWindow(g_hMainWnd);
		g_hMainWnd = NULL;
	}
	ProcessMessages();

	static MSG Msg;
	static CCrashDlg CrashDlg(NULL);
	if (!bSilent)
	{
		CrashDlg.Create(szException, szStackTrace, szAppPath, VersionInfo, g_nDumpFlags, g_szComment, sizeof(g_szComment), SW_SHOW);
		if (CrashDlg.m_hDlg)
		{
			while (CrashDlg.m_nResult == -1 && GetMessage(&Msg, CrashDlg.m_hDlg, 0, 0))
			{
				if (!IsDialogMessage(CrashDlg.m_hDlg, &Msg))
				{
					TranslateMessage(&Msg);
					DispatchMessage(&Msg);
				}
			}
		}
		switch (CrashDlg.m_nResult)
		{
		case IDC_DEBUG_CRASH:
			return EXCEPTION_CONTINUE_SEARCH;
		case IDC_DONT_SEND:
			return EXCEPTION_EXECUTE_HANDLER;
		}
		g_nDumpFlags = CrashDlg.m_dwDumpFlags;
	}

	static char* pszBuild = NULL;
	{
		UINT nLen;
		if (!VerQueryValue(VersionInfo, "\\StringFileInfo\\040904b0\\Monolith Build String", (void**)&pszBuild, &nLen))
			VerQueryValue(VersionInfo, "\\StringFileInfo\\040904e4\\Monolith Build String", (void**)&pszBuild, &nLen);
	}
	if (!pszBuild)
		pszBuild = "Build 282";

	static char szConfig[MAX_PATH + 1];
	static char szLog[256];
	static char szDump[256];
	if (!FindConfigFile(szAppPath, szConfig, sizeof(szConfig)))
		return EXCEPTION_EXECUTE_HANDLER;
	GetDumpPath(szLog, sizeof(szLog), szConfig, szAppPath, pszBuild, "Path");
	if (!szLog[0])
		return EXCEPTION_EXECUTE_HANDLER;
	SetExtension(szLog, sizeof(szLog), "log");
	if (!PrepareFile(szLog))
	{
		szLog[0] = 0;
		GetDumpPath(szLog, sizeof(szLog), szConfig, szAppPath, pszBuild, "SecondaryPath");
		if (!szLog[0])
			return EXCEPTION_EXECUTE_HANDLER;
		SetExtension(szLog, sizeof(szLog), "log");
		if (!PrepareFile(szLog))
			return EXCEPTION_EXECUTE_HANDLER;
	}
	strcpy(szDump, szLog);
	SetExtension(szDump, sizeof(szDump), "dmp");

	SetCursor(LoadCursor(NULL, IDC_WAIT));
	static CProgressDlg ProgressDlg(NULL);
	if (!bSilent)
	{
		ProgressDlg.Create(szAppPath, szDump, VersionInfo, SW_SHOW);
		ProcessMessages();
	}

	WriteLog(szLog, szAppPath, VersionInfo, szException, szStackTrace, g_szComment);
	PrepareFile(szDump);
	LONG nResult = WriteDump(pException, szDump, sizeof(szDump));
	if (!bSilent)
	{
		SetExtension(szDump, sizeof(szDump), "dmp");
		ProgressDlg.EnableButtons(TRUE);
		if (ProgressDlg.m_hDlg)
		{
			while (ProgressDlg.m_nResult == -1 && GetMessage(&Msg, ProgressDlg.m_hDlg, 0, 0))
			{
				if (!IsDialogMessage(ProgressDlg.m_hDlg, &Msg))
				{
					TranslateMessage(&Msg);
					DispatchMessage(&Msg);
				}
			}
		}
	}
	SendReport(szConfig, g_szEmail, VersionInfo, szAppPath, szLog, szDump);
	return nResult;
}
