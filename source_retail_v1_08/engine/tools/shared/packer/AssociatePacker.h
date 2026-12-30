#ifndef __ASSOCIATEPACKER_H__
#define __ASSOCIATEPACKER_H__

#include <windows.h>

class IPackerImpl;

// Find a packer for the file, searching pszDirectory first and then .\packers.
// On success, the caller owns the module handle in hPackerModule.
IPackerImpl* AssociatePacker(const char* pszFilename, const char* pszDirectory,
                             HMODULE& hPackerModule);

#endif
