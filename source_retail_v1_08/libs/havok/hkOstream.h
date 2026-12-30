#ifndef HKOSTREAM_H
#define HKOSTREAM_H
// Havok (third-party physics library): a stream over another stream, holding
// a reference to the stream beneath it. Its constructor preserves the allocation header.
#include "hkReferencedObject.h"
#include "hkBufferedStreamWriter.h"

// a yes-or-no argument passed as an object (hkDefaultError::showMessage, hkOstream's
// memory-block constructor); unlike hkBool it has its own copy constructor, so callers
// build it straight into the argument slot as retail does
struct hkReportFlag
{
	bool value;

	hkReportFlag(bool value_)
	{
		value = value_;
	}

	hkReportFlag(hkReportFlag const &other)
	{
		value = other.value;
	}

};

class hkOstream : public hkReferencedObject
{
public:
	HK_DECLARE_CLASS_ALLOCATOR(0x15)

	hkStreamWriter *m_writer;

	hkOstream(hkStreamWriter *writer);
	// a stream over a caller's memory block (a string, kept zero-terminated,
	// when asked)
	hkOstream(char *buffer, long size, hkReportFlag isString);
	// write a character, a string or "(null)" for none, or a number
	hkOstream &operator<<(char c);
	hkOstream &operator<<(char const *text);
	hkOstream &operator<<(int value);
	hkOstream &operator<<(unsigned int value);
	// writes formatted text
	void printf(char const *format, ...);
	// flushes the writer beneath
	void flush();
	~hkOstream();
};

// flushes the stream's writer, as a stream manipulator
namespace hkOstreamManip
{
	hkOstream &__cdecl flush(hkOstream &stream);
}

#endif
