// (All names in this file are ours.)
#ifndef __STACKTRACE_H__
#define __STACKTRACE_H__

#include <windows.h>

// writes the call stack as text; pContext: of a crash, or NULL for the present one
void GetStackTrace(char* pszBuffer, unsigned int nBufferSize, unsigned int nSkip, unsigned int nMaxFrames, CONTEXT* pContext);

#endif
