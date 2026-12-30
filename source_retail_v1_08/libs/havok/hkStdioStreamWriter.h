#ifndef HKSTDIOSTREAMWRITER_H
#define HKSTDIOSTREAMWRITER_H
#include <stdio.h>
#include "hkBufferedStreamWriter.h"
// Seven slots in retail table 0x411d88, in order.
class hkStdioStreamWriter : public hkStreamWriter
{
public:
	HK_DECLARE_CLASS_ALLOCATOR_WITH_RELEASE(0x15, void, hkReleaseStreamBlock)
	FILE *m_handle;
	hkBool m_owns;
	hkStdioStreamWriter(const char *name);
	void close();
	virtual ~hkStdioStreamWriter() { close(); }
	virtual hkBool isOk() const;
	virtual int write(const void *data, int count);
	virtual void flush();
	virtual hkBool seekTellSupported() const { return true; }
	virtual int seek(int offset, SeekWhence whence);
	virtual int tell() const;
};
#include "hkStreambufFactory.h"
#endif
