#ifndef __GENLTSTREAMS_H__
#define __GENLTSTREAMS_H__

#include "iltinstream.h"
#include "iltoutstream.h"

class CGenLTInStream : public ILTInStream
{
public:
	LTRESULT ReadString(char* pStr, uint32 maxBytes);
};

class CGenLTOutStream : public ILTOutStream
{
public:
	LTRESULT WriteString(const char* pStr);
};

#endif
