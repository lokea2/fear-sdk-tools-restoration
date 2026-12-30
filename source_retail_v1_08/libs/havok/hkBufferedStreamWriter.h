#ifndef HKBUFFEREDSTREAMWRITER_H
#define HKBUFFEREDSTREAMWRITER_H
#include "hkbasedefs.h"
#include "hkReferencedObject.h"
#include "hkStreamWriter.h"
void __cdecl hkReleaseStreamBlock(void *block);

class hkBufferedStreamWriter : public hkStreamWriter
{
public:
	HK_DECLARE_CLASS_ALLOCATOR_WITH_RELEASE(0x15, void, hkReleaseStreamBlock)
	hkStreamWriter *m_stream;
	char *m_buf;
	int m_bufSize;
	int m_bufCapacity;
	hkBool m_ownBuffer;
	hkBufferedStreamWriter(hkStreamWriter *stream_, long capacity_);
	// over a caller's memory block, kept zero-terminated when it is a string
	hkBufferedStreamWriter(void *mem, int memSize, bool memoryIsString);
	virtual ~hkBufferedStreamWriter();
	virtual hkBool isOk() const;
	virtual int write(const void *data, int count);
	virtual void flush();
	int flushBuffer();
};
#endif
