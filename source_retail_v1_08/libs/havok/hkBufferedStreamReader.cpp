// @flags /O2 /GL-
// Havok (third-party physics library): hkBufferedStreamReader, a reader over
// another reader through an aligned buffer, which keeps the bytes after a
// mark; and hkStreamReader's skip, which reads into a 512-byte scratch array
// until the count is used up or a read returns nothing.
#include "hkBufferedStreamReader.h"
#include "hkString.h"

// the bytes after the mark are moved to the start of the block they lie in,
// so that they end on a block boundary; the space that is left is then read
// from the stream
// @retail 0x10073fe0
int hkBufferedStreamReader::refillBuffer()
{
	if (!m_stream->isOk())
	{
		return 1;
	}
	if (m_markPos < 0)
	{
		m_current = 0;
		m_size = 0;
	}
	else if (m_current - m_markPos > m_markLimit)
	{
		m_current = 0;
		m_size = 0;
		m_markPos = -1;
		m_markLimit = -1;
	}
	else if (m_markPos > 0)
	{
		int kept = m_current - m_markPos;
		int partial = kept % 512;
		int start = partial ? 512 - partial : 0;
		hkString::memMove(m_buf + start, m_buf + m_markPos, kept);
		m_markPos = start;
		int blocks = kept / 512 + (partial != 0);
		m_current = blocks * 512;
		m_size = m_current;
	}
	int wanted = m_capacity - m_size;
	int total = 0;
	while (total < wanted)
	{
		int count = m_stream->read(m_buf + m_current, wanted);
		total += count;
		m_size += count;
		if (count != wanted)
		{
			return total == 0;
		}
	}
	return 0;
}

// copies `count` bytes out; returns how many were copied, fewer when the
// stream ran out
// @retail 0x100740d0
int hkBufferedStreamReader::read(void *destination, int count)
{
	char *out = (char *)destination;
	int left = count;
	int available = m_size - m_current;
	while (left > available)
	{
		hkString::memCpy(out, m_buf + m_current, available);
		out += available;
		left -= available;
		m_current += available;
		if (refillBuffer())
		{
			return count - left;
		}
		available = m_size - m_current;
	}
	hkString::memCpy(out, m_buf + m_current, left);
	m_current += left;
	return count;
}

// skips `count` bytes; returns how many were skipped, fewer when the stream
// ran out
// @retail 0x10074160
long hkBufferedStreamReader::skip(long count)
{
	int left = count;
	int available = m_size - m_current;
	while (left > available)
	{
		left -= available;
		if (refillBuffer())
		{
			return count - left;
		}
		available = m_size - m_current;
	}
	m_current += left;
	return count;
}

// @retail 0x100741b0
hkBool hkBufferedStreamReader::isOk()
{
	return hkBool(m_current != m_size || m_stream->isOk());
}
// @retail 0x100741f0
hkBool hkBufferedStreamReader::markSupported()
{
	return hkBool(m_capacity != 0);
}
// @retail 0x10074210
long hkBufferedStreamReader::setMark(long value)
{
	m_markPos = m_current;
	m_markLimit = value;
	return value > m_capacity;
}
// @retail 0x10074230
long hkBufferedStreamReader::rewindToMark()
{
	if (m_markPos >= 0) { m_current = m_markPos; return 0; }
	return 1;
}
// @retail 0x10074250
hkBool hkBufferedStreamReader::seekTellSupported()
{
	return hkBool(m_stream && m_stream->seekTellSupported());
}
// @retail 0x10074290
long hkBufferedStreamReader::seek(long offset, long origin)
{
	m_markPos = -1;
	m_markLimit = -1;
	m_current = 0;
	m_size = 0;
	return m_stream->seek(offset, origin);
}
// @retail 0x100742b0
long hkBufferedStreamReader::tell()
{
	int buffered = m_size - m_current;
	int offset = m_stream->tell();
	if (offset >= 0) return offset - buffered;
	return -1;
}

// @retail 0x2d9b40
hkBufferedStreamReader::~hkBufferedStreamReader()
{
	if (m_stream)
	{
		m_stream->removeReference();
	}
	hkMemoryInstance->alignedDeallocate(m_buf);
}

// @retail 0x100742d0 deleting hkBufferedStreamReader

// @retail 0x10074330
hkBufferedStreamReader::hkBufferedStreamReader(hkStreamReader *source_, long size_)
	: m_stream(source_), m_current(0), m_size(0), m_capacity(size_), m_markPos(-1), m_markLimit(-1)
{
	source_->m_referenceCount++;
	m_buf = (char *)hkMemoryInstance->alignedAllocate(0x40, size_, 0x15);
}

// @retail 0x10074380
long hkStreamReader::skip(long count)
{
	char scratch[0x200];
	long left = count;
	while (left != 0)
	{
		long chunk = left > 0x200 ? 0x200 : left;
		long done = read(scratch, chunk);
		if (done == 0)
		{
			break;
		}
		left -= done;
	}
	return count - left;
}
