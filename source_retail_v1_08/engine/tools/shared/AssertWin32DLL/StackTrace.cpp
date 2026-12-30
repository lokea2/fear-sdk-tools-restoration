// The call stack as text, in the way of MFC's own AfxDumpStack. (All names in this file are ours.)
#include "stdafx.h"
#include <imagehlp.h>
#include <tchar.h>
#include "StackTrace.h"

#define MAX_DISPLACEMENT	100		// bytes to go back for a line

class CSymbolEngine
{
public:
	virtual ~CSymbolEngine() {}

	BOOL	Init(HANDLE hProcess, const char* pszSearchPath, BOOL bInvadeProcess);
	BOOL	GetLineFromAddr(DWORD dwAddress, DWORD* pdwDisplacement, IMAGEHLP_LINE* pLine);

	HANDLE	m_hProcess;
};

static CSymbolEngine s_Symbols;
static BOOL s_bInitialized;

BOOL CSymbolEngine::Init(HANDLE hProcess, const char* pszSearchPath, BOOL bInvadeProcess)
{
	m_hProcess = hProcess;
	return SymInitialize(hProcess, (char*)pszSearchPath, bInvadeProcess);
}

BOOL CSymbolEngine::GetLineFromAddr(DWORD dwAddress, DWORD* pdwDisplacement, IMAGEHLP_LINE* pLine)
{
	DWORD dwBack = 0;
	while (!SymGetLineFromAddr(m_hProcess, dwAddress - dwBack, pdwDisplacement, pLine))
	{
		if (++dwBack == MAX_DISPLACEMENT)
			return FALSE;
	}
	if (dwBack)
		*pdwDisplacement = dwBack;
	return TRUE;
}

static DWORD CALLBACK GetModuleBase(HANDLE hProcess, DWORD dwAddress)
{
	IMAGEHLP_MODULE Module;
	Module.SizeOfStruct = sizeof(Module);
	if (SymGetModuleInfo(s_Symbols.m_hProcess, dwAddress, &Module))
		return Module.BaseOfImage;

	MEMORY_BASIC_INFORMATION Info;
	if (VirtualQueryEx(hProcess, (void*)dwAddress, &Info, sizeof(Info)))
	{
		char szFile[MAX_PATH];
		DWORD dwLength = GetModuleFileName((HINSTANCE)Info.AllocationBase, szFile, MAX_PATH);
		HANDLE hFile = NULL;
		if (dwLength)
			hFile = CreateFile(szFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
		SymLoadModule(s_Symbols.m_hProcess, hFile, dwLength ? szFile : NULL, NULL, (DWORD)Info.AllocationBase, 0);
		return (DWORD)Info.AllocationBase;
	}
	return 0;
}

// writes one line about an address, returns its length
static int FormatAddress(char* pszText, DWORD dwAddress)
{
	struct
	{
		IMAGEHLP_SYMBOL	Symbol;
		char			szName[MAX_PATH];
	} Info;
	IMAGEHLP_MODULE Module;
	memset(&Info, 0, sizeof(Info));
	memset(&Module, 0, sizeof(Module));
	Info.Symbol.SizeOfStruct = sizeof(Info.Symbol);
	Info.Symbol.Address = dwAddress;
	Info.Symbol.MaxNameLength = sizeof(Info.szName);
	Module.SizeOfStruct = sizeof(Module);

	char* pszEnd = pszText;
	if (SymGetModuleInfo(s_Symbols.m_hProcess, dwAddress, &Module))
	{
		char* pszFile = _tcsrchr(Module.ImageName, '\\');
		if (pszFile)
			pszFile++;
		else
			pszFile = Module.ImageName;
		pszEnd += wsprintf(pszEnd, "%s: ", pszFile);
	}
	else
		pszEnd += wsprintf(pszEnd, "<unknown module>: ");

	DWORD dwDisplacement;
	if (SymGetSymFromAddr(s_Symbols.m_hProcess, dwAddress, &dwDisplacement, &Info.Symbol))
	{
		pszEnd += wsprintf(pszEnd, "%s( ) ", Info.Symbol.Name);

		IMAGEHLP_LINE Line;
		memset(&Line, 0, sizeof(Line));
		Line.SizeOfStruct = sizeof(Line);
		if (s_Symbols.GetLineFromAddr(dwAddress, &dwDisplacement, &Line))
			pszEnd += wsprintf(pszEnd, "%s, Line %d", Line.FileName, Line.LineNumber);
	}
	else
		pszEnd += wsprintf(pszEnd, "<unknown symbol>");
	pszEnd += wsprintf(pszEnd, "\r\n");
	return pszEnd - pszText;
}

// the registers of the caller; the DLL itself shows this inline assembly (call, pop eax)
#define GET_CURRENT_CONTEXT(c) \
	do \
	{ \
		memset(&c, 0, sizeof(c)); \
		c.ContextFlags = CONTEXT_FULL; \
		__asm call x \
		__asm x: pop eax \
		__asm mov c.Eip, eax \
		__asm mov c.Ebp, ebp \
		__asm mov c.Esp, esp \
	} while (0)

// The DLL shows that this function, and only this one of the file, was compiled without optimisation.
#pragma optimize("", off)
void GetStackTrace(char* pszBuffer, unsigned int nBufferSize, unsigned int nSkip, unsigned int nMaxFrames, CONTEXT* pContext)
{
	// (the order of the variables on the stack, which here follows from their names, is that of the DLL)
	char szSymbol[520];
	unsigned int nSize;
	HANDLE hProcess = GetCurrentProcess();
	if (!s_bInitialized)
	{
		DWORD dwOptions = SymGetOptions();
		SymSetOptions(dwOptions | SYMOPT_LOAD_LINES);
		if (s_Symbols.Init(hProcess, NULL, FALSE))
			s_bInitialized = TRUE;
	}

	CONTEXT Context;
	if (!pContext)
	{
		GET_CURRENT_CONTEXT(Context);
		pContext = &Context;
	}

	int nMachine = IMAGE_FILE_MACHINE_I386;
	STACKFRAME sf = { 0 };
	sf.AddrPC.Offset = pContext->Eip;
	sf.AddrPC.Mode = AddrModeFlat;
	sf.AddrStack.Offset = pContext->Esp;
	sf.AddrStack.Mode = AddrModeFlat;
	sf.AddrFrame.Offset = pContext->Ebp;
	sf.AddrFrame.Mode = AddrModeFlat;

	DWORD dwLeft = nBufferSize;
	char* pszEnd = pszBuffer;
	for (unsigned int nFrame = 0; nFrame < nMaxFrames + nSkip; nFrame++)
	{
		if (!StackWalk(nMachine, hProcess, GetCurrentThread(), &sf, pContext, NULL, SymFunctionTableAccess, GetModuleBase, NULL))
			break;
		if (nFrame >= nSkip && sf.AddrPC.Offset != 0)
		{
			nSize = FormatAddress(szSymbol, sf.AddrPC.Offset);
			if (dwLeft >= nSize)
			{
				strcpy(pszEnd, szSymbol);
				pszEnd += nSize;
				dwLeft -= nSize;
			}
		}
	}
}
#pragma optimize("", on)
