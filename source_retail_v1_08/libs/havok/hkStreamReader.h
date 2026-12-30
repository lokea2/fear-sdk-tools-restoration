#ifndef HKSTREAMREADER_H
#define HKSTREAMREADER_H
#include "hkbasedefs.h"
#include "hkBufferedStreamWriter.h"
// The ten-slot reader interface, including the existing default skip method.
class hkStreamReader : public hkReferencedObject
{
public:
	virtual hkBool isOk() = 0;
	virtual int read(void *data, int count) = 0;
	virtual long skip(long count);
	virtual hkBool markSupported() = 0;
	virtual long setMark(long limit) = 0;
	virtual long rewindToMark() = 0;
	virtual hkBool seekTellSupported() = 0;
	virtual long seek(long offset, long origin) = 0;
	virtual long tell() = 0;
};
#endif
