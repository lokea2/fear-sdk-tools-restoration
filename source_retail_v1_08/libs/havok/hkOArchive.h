#ifndef HKOARCHIVE_H
#define HKOARCHIVE_H
// Havok (third-party physics library): the output archive, a byte-order aware
// writer over a stream writer.
#include "hkBufferedStreamWriter.h"

class hkOArchive : public hkReferencedObject
{
public:
	HK_DECLARE_CLASS_ALLOCATOR(0x15)

	hkOArchive(hkStreamWriter *writer, hkBool byteSwap);
	virtual ~hkOArchive();

	void write32(long value);
	void writeArrayGeneric(const void *array, int elementSize, int elementCount);
	int writeRaw(const void *buffer, int size);

	hkStreamWriter *m_writer;
	hkBool m_byteSwap;
};

#endif
