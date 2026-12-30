#ifndef HKSTREAMWRITER_H
#define HKSTREAMWRITER_H
// Havok (third-party physics library): the byte sink interface. A writer that
// cannot seek keeps the defaults: no seek/tell support, seek fails (1), tell -1.
#include "hkbasedefs.h"
#include "hkReferencedObject.h"

class hkStreamWriter : public hkReferencedObject
{
public:
	enum SeekWhence { STREAM_SET = 0, STREAM_CUR = 1, STREAM_END = 2 };

	virtual hkBool isOk() const = 0;
	virtual int write(const void *buf, int nbytes) = 0;
	virtual void flush() {}
	virtual hkBool seekTellSupported() const;
	virtual int seek(int offset, SeekWhence whence);
	virtual int tell() const { return -1; }
};

#endif
