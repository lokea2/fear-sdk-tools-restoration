//------------------------------------------------------------------
// StringEditRuntime.h
//
// Loads StringEditRuntime.dll, which gives the names and texts of the string database. (All names are ours.)
//------------------------------------------------------------------
#ifndef __STRINGEDITRUNTIME_H__
#define __STRINGEDITRUNTIME_H__

class IStringEditMgr;

// szPath: a path that ends with the folder of the library
bool LoadStringEditRuntime(const wchar_t* szPath);
IStringEditMgr* GetStringEditMgr(const wchar_t* szPath);

#endif
