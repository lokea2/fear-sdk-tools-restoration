#ifndef __FEAR_STREAMSIM_H__
#define __FEAR_STREAMSIM_H__

#include "iltinstream.h"
#include "iltoutstream.h"
#include <vector>

ILTInStream* OpenInFile(const char* pszFilename);
ILTInStream* OpenInMemoryStream(const uint8* pData, uint32 nSize);
ILTOutStream* OpenOutMemoryStream(std::vector<uint8>& Buffer);
ILTOutStream* OpenOutFile(const char* pszFilename);

#endif
