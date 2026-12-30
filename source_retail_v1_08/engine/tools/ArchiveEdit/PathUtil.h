// Paths. File and function name are ours
#ifndef __PATHUTIL_H__
#define __PATHUTIL_H__

#include <string>

// takes "." and ".." out of a path
bool NormalizePath(const wchar_t* pszPath, std::wstring& sResult);

#endif
