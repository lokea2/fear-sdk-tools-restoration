#ifndef HKSTDIOSTREAMREADER_H
#define HKSTDIOSTREAMREADER_H
#include <stdio.h>
#include "hkStreamReader.h"
class hkSeekableStreamReader : public hkStreamReader
{
public:
	long m_markPos;
	hkSeekableStreamReader() : m_markPos(-1) {}
};
// Retail table 0x411d5c. The inherited skip slot uses existing retail 2d9c80.
class hkStdioStreamReader : public hkSeekableStreamReader
{
public:
	HK_DECLARE_CLASS_ALLOCATOR_WITH_RELEASE(0x15, void, hkReleaseStreamBlock)
	FILE *m_handle;
	hkBool m_isOk;
	hkStdioStreamReader(const char *name);
	virtual ~hkStdioStreamReader()
	{
		if (m_handle)
		{
			fclose(m_handle);
		}
	}
	virtual hkBool isOk();
	virtual int read(void *data, int count);
	virtual hkBool markSupported() { return true; }
	virtual long setMark(long limit);
	virtual long rewindToMark();
	virtual hkBool seekTellSupported() { return true; }
	virtual long seek(long offset, long origin);
	virtual long tell();
};
#endif
