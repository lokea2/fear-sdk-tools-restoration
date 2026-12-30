// @flags /O2 /GL-
// Havok (third-party physics library): the Win32 stack tracer. It loads
// imagehlp.dll on first use (shared by every tracer alive), walks the
// current thread's stack and prints each frame's file, line and symbol.
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include "hkDefaultError.h"

// imagehlp.h's types (the header is not in this build's SDK)
struct IMAGEHLP_SYMBOL
{
	DWORD SizeOfStruct;
	DWORD Address;
	DWORD Size;
	DWORD Flags;
	DWORD MaxNameLength;
	CHAR Name[1];
};

struct IMAGEHLP_LINE
{
	DWORD SizeOfStruct;
	PVOID Key;
	DWORD LineNumber;
	PCHAR FileName;
	DWORD Address;
};

enum ADDRESS_MODE { AddrMode1616, AddrMode1632, AddrModeReal, AddrModeFlat };

struct ADDRESS
{
	DWORD Offset;
	WORD Segment;
	ADDRESS_MODE Mode;
};

struct STACKFRAME
{
	ADDRESS AddrPC;
	ADDRESS AddrReturn;
	ADDRESS AddrFrame;
	ADDRESS AddrStack;
	PVOID FuncTableEntry;
	DWORD Params[4];
	BOOL Far;
	BOOL Virtual;
	DWORD Reserved[3];
	DWORD KdHelp[19];
};

#define SYMOPT_LOAD_LINES 0x10

typedef BOOL (__stdcall *SymInitializeFunc)(HANDLE process, PSTR searchPath, BOOL invadeProcess);
typedef DWORD (__stdcall *SymGetOptionsFunc)(void);
typedef DWORD (__stdcall *SymSetOptionsFunc)(DWORD options);
typedef BOOL (__stdcall *SymGetSymFromAddrFunc)(HANDLE process, DWORD address, PDWORD displacement, IMAGEHLP_SYMBOL *symbol);
typedef BOOL (__stdcall *StackWalkFunc)(DWORD machine, HANDLE process, HANDLE thread, STACKFRAME *frame, PVOID context,
	PVOID readMemory, PVOID functionTableAccess, PVOID getModuleBase, PVOID translateAddress);
typedef PVOID (__stdcall *SymFunctionTableAccessFunc)(HANDLE process, DWORD addressBase);
typedef DWORD (__stdcall *SymGetModuleBaseFunc)(HANDLE process, DWORD address);
typedef BOOL (__stdcall *SymGetLineFromAddrFunc)(HANDLE process, DWORD address, PDWORD displacement, IMAGEHLP_LINE *line);

static SymGetLineFromAddrFunc pSymGetLineFromAddr;
static SymGetModuleBaseFunc pSymGetModuleBase;
static SymFunctionTableAccessFunc pSymFunctionTableAccess;
static StackWalkFunc pStackWalk;
static SymGetSymFromAddrFunc pSymGetSymFromAddr;
static SymSetOptionsFunc pSymSetOptions;
static SymGetOptionsFunc pSymGetOptions;
static SymInitializeFunc pSymInitialize;
static int s_dllReferences;
static HINSTANCE s_dll;

// @retail 0x100743e0
hkStackTracer::~hkStackTracer()
{
	if (--s_dllReferences == 0)
	{
		pSymInitialize = 0;
		pSymGetOptions = 0;
		pSymSetOptions = 0;
		pSymGetSymFromAddr = 0;
		pStackWalk = 0;
		pSymFunctionTableAccess = 0;
		pSymGetModuleBase = 0;
		pSymGetLineFromAddr = 0;
		FreeLibrary(s_dll);
		s_dll = 0;
	}
}

// @retail 0x10074450
void hkStackTracer::dumpStackTrace(unsigned long const *trace, int numtrace, printFunc pfunc, void *context) const
{
	HANDLE process = GetCurrentProcess();
	for (int i = 0; i < numtrace; ++i)
	{
		DWORD address = trace[i];
		DWORD displacement;
		char symbolBuffer[0x800];
		IMAGEHLP_SYMBOL *symbol = (IMAGEHLP_SYMBOL *)symbolBuffer;
		memset(symbol, 0, sizeof(IMAGEHLP_SYMBOL));
		symbol->SizeOfStruct = sizeof(IMAGEHLP_SYMBOL);
		symbol->MaxNameLength = sizeof(symbolBuffer) - sizeof(IMAGEHLP_SYMBOL);
		displacement = 0;
		if (!pSymGetSymFromAddr(process, address, &displacement, symbol))
		{
			strcpy(symbol->Name, "(unknown)");
		}
		else if (strcmp(symbol->Name, "WinMain") == 0)
		{
			break;
		}
		IMAGEHLP_LINE line;
		memset(&line, 0, sizeof(line));
		line.SizeOfStruct = sizeof(line);
		pSymGetLineFromAddr(process, address, &displacement, &line);
		char text[0x800];
		_snprintf(text, sizeof(text), "%s(%i):'%s'\n", line.FileName, line.LineNumber, symbol->Name);
		pfunc(text, context);
	}
	pfunc("-------------------------------------------------------------------\n\n", context);
}

// @retail 0x100745b0
int hkStackTracer::getStackTrace(unsigned long *trace, int maxtrace)
{
	HANDLE process = GetCurrentProcess();
	HANDLE thread = GetCurrentThread();
	CONTEXT context;
	memset(&context, 0, sizeof(context));
	context.ContextFlags = CONTEXT_FULL;
	GetThreadContext(thread, &context);
	STACKFRAME frame;
	memset(&frame, 0, sizeof(frame));
	frame.AddrPC.Offset = context.Eip;
	frame.AddrPC.Mode = AddrModeFlat;
	frame.AddrFrame.Offset = context.Ebp;
	frame.AddrFrame.Mode = AddrModeFlat;
	int count = -1;
	while (count < maxtrace)
	{
		if (!pStackWalk(IMAGE_FILE_MACHINE_I386, process, thread, &frame, &context, 0,
			pSymFunctionTableAccess, pSymGetModuleBase, 0))
		{
			break;
		}
		if (count >= 0)
		{
			trace[count] = frame.AddrPC.Offset;
		}
		count++;
	}
	return count;
}

// @retail 0x100746a0
hkStackTracer::hkStackTracer()
{
	if (s_dll == 0)
	{
		s_dll = LoadLibraryA("imagehlp.dll");
		s_dllReferences = 1;
		pSymInitialize = (SymInitializeFunc)GetProcAddress(s_dll, "SymInitialize");
		pSymGetOptions = (SymGetOptionsFunc)GetProcAddress(s_dll, "SymGetOptions");
		pSymSetOptions = (SymSetOptionsFunc)GetProcAddress(s_dll, "SymSetOptions");
		pSymGetSymFromAddr = (SymGetSymFromAddrFunc)GetProcAddress(s_dll, "SymGetSymFromAddr");
		pStackWalk = (StackWalkFunc)GetProcAddress(s_dll, "StackWalk");
		pSymFunctionTableAccess = (SymFunctionTableAccessFunc)GetProcAddress(s_dll, "SymFunctionTableAccess");
		pSymGetModuleBase = (SymGetModuleBaseFunc)GetProcAddress(s_dll, "SymGetModuleBase");
		pSymGetLineFromAddr = (SymGetLineFromAddrFunc)GetProcAddress(s_dll, "SymGetLineFromAddr");
		pSymInitialize(GetCurrentProcess(), 0, TRUE);
		pSymSetOptions(pSymGetOptions() | SYMOPT_LOAD_LINES);
	}
	else
	{
		s_dllReferences++;
	}
}
