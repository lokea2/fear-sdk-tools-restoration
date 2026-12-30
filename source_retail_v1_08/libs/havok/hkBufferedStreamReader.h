#ifndef HKBUFFEREDSTREAMREADER_H
#define HKBUFFEREDSTREAMREADER_H
#include "hkStreamReader.h"

// a reader over another reader through an aligned buffer (36 bytes)
class hkBufferedStreamReader : public hkStreamReader
{
public:
	HK_DECLARE_CLASS_ALLOCATOR_WITH_RELEASE(0x15, void, hkReleaseStreamBlock)
	hkStreamReader *m_stream;
	char *m_buf;
	int m_current;
	int m_size;
	int m_capacity;
	int m_markPos;
	int m_markLimit;
	hkBufferedStreamReader(hkStreamReader *source_, long size_);
	virtual ~hkBufferedStreamReader();
	virtual hkBool isOk();
	virtual int read(void *destination, int count);
	virtual long skip(long count);
	virtual hkBool markSupported();
	virtual long setMark(long limit);
	virtual long rewindToMark();
	virtual hkBool seekTellSupported();
	virtual long seek(long offset, long origin);
	virtual long tell();
	int refillBuffer();
};

#include "hkStreambufFactory.h"
#endif
