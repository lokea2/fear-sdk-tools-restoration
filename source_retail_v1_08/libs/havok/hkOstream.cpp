// @flags /O2 /GL-
// Havok (third-party physics library): hkOstream, a text stream over a
// stream writer it holds a reference to: characters, strings, numbers and
// formatted text (numbers and formats through a buffer on the stack),
// flushing, and its constructors over a writer or over a caller's memory.
#include "hkOstream.h"
#include "hkString.h"

// @retail 0x10073670
hkOstream &hkOstream::operator<<(char c)
{
	m_writer->write(&c, 1);
	return *this;
}

// @retail 0x10073690
hkOstream &hkOstream::operator<<(char const *text)
{
	hkStreamWriter *writer = m_writer;
	if (text)
	{
		writer->write(text, hkString::strLen(text));
	}
	else
	{
		writer->write("(null)", 6);
	}
	return *this;
}

// @retail 0x100736e0
hkOstream &hkOstream::operator<<(int value)
{
	char buffer[0x400];
	hkString::snprintf(buffer, sizeof(buffer), "%i", value);
	hkStreamWriter *writer = m_writer;
	writer->write(buffer, hkString::strLen(buffer));
	return *this;
}

// @retail 0x2d8fb0
hkOstream &hkOstream::operator<<(unsigned int value)
{
	char buffer[0x400];
	hkString::snprintf(buffer, sizeof(buffer), "%u", value);
	hkStreamWriter *writer = m_writer;
	writer->write(buffer, hkString::strLen(buffer));
	return *this;
}

// @retail 0x10073730
void hkOstream::printf(char const *format, ...)
{
	char buffer[0x400];
	va_list arguments;
	va_start(arguments, format);
	hkString::vsnprintf(buffer, sizeof(buffer), format, arguments);
	hkStreamWriter *writer = m_writer;
	writer->write(buffer, hkString::strLen(buffer));
}

// @retail 0x10073790
void hkOstream::flush()
{
	m_writer->flush();
}

// @retail 0x100737a0
hkOstream &__cdecl hkOstreamManip::flush(hkOstream &stream)
{
	stream.m_writer->flush();
	return stream;
}

// @retail 0x100737c0
hkOstream::hkOstream(hkStreamWriter *writer)
	: hkReferencedObject(COUNT_UNTOUCHED)
{
	m_writer = writer;
	writer->m_referenceCount++;
}

// @retail 0x100737e0
hkOstream::hkOstream(char *buffer, long size, hkReportFlag isString)
	: hkReferencedObject(COUNT_UNTOUCHED)
{
	m_writer = new hkBufferedStreamWriter(buffer, size, isString.value);
}

// @retail 0x10073820
hkOstream::~hkOstream()
{
	hkStreamWriter *object = m_writer;
	if (object)
	{
		object->m_referenceCount--;
		if (object->m_referenceCount == 0)
		{
			delete object;
		}
	}
}

// @retail 0x10073850 deleting hkOstream
