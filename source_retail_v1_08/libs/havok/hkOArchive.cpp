// @flags /O2 /GL-
// Havok (third-party physics library): hkOArchive, an endian-aware binary
// writer over a stream writer (vtable 0x10091a90). With byte swapping on,
// data goes out through a 512-byte buffer, each element's bytes reversed.
#include "hkOArchive.h"
#include "hkString.h"

template <typename T>
static inline void swap_values(T &a, T &b)
{
	T t = a;
	a = b;
	b = t;
}

// @retail 0x10071f80
hkOArchive::~hkOArchive()
{
	hkStreamWriter *writer = m_writer;
	writer->m_referenceCount--;
	if (writer->m_referenceCount == 0)
	{
		delete writer;
	}
}

// @retail 0x10071fb0
void hkOArchive::writeArrayGeneric(const void *array, int elementSize, int elementCount)
{
	if (!m_byteSwap)
	{
		m_writer->write(array, elementSize * elementCount);
		return;
	}
	const char *source = (const char *)array;
	char swapped[512];
	int chunkBytes = 512;
	int elementsPerChunk = chunkBytes / elementSize;
	int bytesLeft = elementSize * elementCount;
	int lastBytes = bytesLeft % 512;
	int lastElements = lastBytes / elementSize;
	while (bytesLeft > 0)
	{
		if (bytesLeft < 512)
		{
			elementsPerChunk = lastElements;
			chunkBytes = lastBytes;
		}
		hkString::memCpy(swapped, source, chunkBytes);
		switch (elementSize)
		{
		case 2:
		{
			char *element = swapped;
			for (int i = 0; i < elementsPerChunk; i++)
			{
				swap_values(element[0], element[1]);
				element += 2;
			}
			break;
		}
		case 4:
		{
			char *element = swapped;
			for (int i = 0; i < elementsPerChunk; i++)
			{
				swap_values(element[0], element[3]);
				swap_values(element[1], element[2]);
				element += 4;
			}
			break;
		}
		case 8:
		{
			char *element = swapped;
			for (int i = 0; i < elementsPerChunk; i++)
			{
				swap_values(element[0], element[7]);
				swap_values(element[1], element[6]);
				swap_values(element[2], element[5]);
				swap_values(element[3], element[4]);
				element += 8;
			}
			break;
		}
		}
		m_writer->write(swapped, chunkBytes);
		bytesLeft -= chunkBytes;
		source += chunkBytes;
	}
}

// @retail 0x10072150
int hkOArchive::writeRaw(const void *buffer, int size)
{
	return m_writer->write(buffer, size);
}

// @retail 0x10072160
hkOArchive::hkOArchive(hkStreamWriter *writer, hkBool byteSwap)
	: hkReferencedObject(hkReferencedObject::COUNT_UNTOUCHED), m_writer(writer), m_byteSwap(byteSwap)
{
	writer->m_referenceCount++;
}

// @retail 0x100721d0
void hkOArchive::write32(long value)
{
	writeArrayGeneric(&value, 4, 1);
}
