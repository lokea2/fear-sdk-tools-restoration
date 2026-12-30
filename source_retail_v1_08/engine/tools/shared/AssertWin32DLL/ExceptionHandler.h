// Log, dump and e-mail after a crash. (All names in this file are ours.)
#ifndef __EXCEPTIONHANDLER_H__
#define __EXCEPTIONHANDLER_H__

#include <windows.h>

extern HWND			g_hMainWnd;
extern int			g_nDumpFlags;			// MINIDUMP_TYPE
extern char			g_szEmail[64];
extern char			g_szComment[512];

LONG WINAPI TopLevelExceptionFilter(EXCEPTION_POINTERS* pException);

#endif
