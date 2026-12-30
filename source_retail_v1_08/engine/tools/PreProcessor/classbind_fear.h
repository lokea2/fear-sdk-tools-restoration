#ifndef __FEAR_CLASSBIND_H__
#define __FEAR_CLASSBIND_H__

#include "classbind.h"

int cb_LoadModule(const char* pszModule, HCLASSMODULE* phModule, int* pVersion,
                  const char* pszSetup, const char* pszProjectDir);
void* cb_GetFunctionPointer(HCLASSMODULE hModule, const char* pszName);
void cb_UnloadModule(HCLASSMODULE hModule, const char* pszTeardown);

#endif
