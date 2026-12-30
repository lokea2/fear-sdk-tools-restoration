// @flags /O2 /GL-
// Havok (third-party physics library): hkBufferedStreamWriter, a writer
// that collects bytes in a buffer and writes it out to the stream beneath
// it each time it fills; or, without a stream beneath, a writer into a
// caller's memory block (kept zero-terminated when it is a string).
#include "hkBufferedStreamWriter.h"
#include "hkString.h"

// @retail 0x10073d60
int hkBufferedStreamWriter::flushBuffer()
{
	if (m_stream)
	{
		int count = m_bufSize;
		int written = 0;
		while (written < count)
		{
			int result = m_stream->write(m_buf + written, count - written);
			written += result;
			if (result == 0)
			{
				return written;
			}
		}
		m_bufSize = 0;
		return written;
	}
	return 0;
}

// @retail 0x10073db0
int hkBufferedStreamWriter::write(void const *data, int count)
{
	char const *source = (char const *)data;
	int remaining = count;
	int space = m_bufCapacity - m_bufSize;
	while (remaining > space)
	{
		hkString::memCpy(m_buf + m_bufSize, source, space);
		source += space;
		m_bufSize += space;
		remaining -= space;
		int pending = m_bufSize;
		if (flushBuffer() != pending)
		{
			return count - remaining;
		}
		space = m_bufCapacity - m_bufSize;
	}
	hkString::memCpy(m_buf + m_bufSize, source, remaining);
	m_bufSize += remaining;
	return count;
}

// @retail 0x10073e80
hkBool hkBufferedStreamWriter::isOk() const
{
	return m_stream ? m_stream->isOk() : hkBool(m_bufSize != m_bufCapacity);
}

// @retail 0x10073e70
void hkBufferedStreamWriter::flush()
{
	flushBuffer();
}

// @retail 0x2d9e40
hkBufferedStreamWriter::~hkBufferedStreamWriter()
{
	flushBuffer();
	hkStreamWriter *object = m_stream;
	if (object)
	{
		object->m_referenceCount--;
		if (object->m_referenceCount == 0)
		{
			delete object;
		}
	}
	if (m_ownBuffer)
	{
		hkMemoryInstance->alignedDeallocate(m_buf);
	}
}

// @retail 0x10073ec0 deleting hkBufferedStreamWriter

// @retail 0x10073f30
hkBufferedStreamWriter::hkBufferedStreamWriter(void *mem, int memSize, bool memoryIsString)
	: m_stream(0), m_buf((char *)mem), m_bufSize(0), m_bufCapacity(memoryIsString ? memSize - 1 : memSize), m_ownBuffer(false)
{
	if (memoryIsString)
	{
		hkString::memSet(mem, 0, memSize);
	}
}

// a writer over a stream, which it holds a reference to, with a buffer of
// its own
// An inline logical-value constructor preserves the initialization boundary.
// @retail 0x10073f90
hkBufferedStreamWriter::hkBufferedStreamWriter(hkStreamWriter *stream_, long capacity_)
	: m_stream(stream_), m_ownBuffer(true)
{
	if (m_stream)
	{
		m_stream->m_referenceCount++;
	}
	m_buf = (char *)hkMemoryInstance->alignedAllocate(0x40, capacity_, 0x15);
	m_bufCapacity = capacity_;
	m_bufSize = 0;
}
