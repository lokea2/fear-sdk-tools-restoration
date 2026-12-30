// @flags /O2 /GL-
// Havok (third-party physics library): hkDefaultStreambufFactory: console
// writers (the debugger's output and stdout), file readers (buffered when the
// file cannot mark) and buffered file writers.
#include <windows.h>
#include <stdio.h>
#include "hkReferencedObject.h"
#include "hkBufferedStreamWriter.h"
#include "hkStdioStreamReader.h"
#include "hkStdioStreamWriter.h"
#include "hkBufferedStreamReader.h"


// @retail 0x2d7860
void __cdecl hkReleaseStreamBlock(void *object)
{
	hkMemoryInstance->deallocateChunk(object,
		((hkReferencedObject *)object)->m_memSizeAndFlags, 0x15);
}

// Seven slots observed in the debug stream's retail table at 0x411d3c.
class hkConsoleStreamWriter : public hkReferencedObject
{
public:
	static void *operator new(unsigned int size)
	{
		hkConsoleStreamWriter *object = (hkConsoleStreamWriter *)hkMemoryInstance->allocateChunk(size, 0x15);
		object->m_memSizeAndFlags = (unsigned short)size;
		return object;
	}
	static void operator delete(void *object)
	{
		hkMemoryInstance->deallocateChunk(object,
			((hkConsoleStreamWriter *)object)->m_memSizeAndFlags, 0x15);
	}
	virtual hkBool isOk() const { return true; }
	virtual int write(void const *data, int count);
};

// @retail 0x2d7720 deleting hkConsoleStreamWriter

#include "hkStreambufFactory.h"

// @retail 0x2d76f0
hkConsoleStreamWriter *hkDefaultStreambufFactory::openConsole(long stream_id)
{
	return new hkConsoleStreamWriter;
}

// @retail 0x10072420
hkStreamReader *hkDefaultStreambufFactory::openReader(const char *name)
{
	hkStdioStreamReader *file_stream = new hkStdioStreamReader(name);
	if (!file_stream->markSupported())
	{
		hkStreamReader *reader = new hkBufferedStreamReader(file_stream, 0x1000);
		// FEAR: no release callback, the last reference deletes
		file_stream->m_referenceCount--;
		if (file_stream->m_referenceCount == 0)
			delete file_stream;
		return reader;
	}
	return file_stream;
}

// opens a file writer, then wraps it in a 4 KB buffered writer
// @retail 0x100725c0
hkStreamWriter *hkDefaultStreambufFactory::openWriter(const char *name)
{
	hkStdioStreamWriter *file_stream = new hkStdioStreamWriter(name);
	hkStreamWriter *writer = new hkBufferedStreamWriter(file_stream, 0x1000);
	// FEAR: no release callback, the last reference deletes
	file_stream->m_referenceCount--;
	if (file_stream->m_referenceCount == 0)
		delete file_stream;
	return writer;
}

struct hkConsoleText
{
	char *data;
	long capacity_and_flags;
	hkConsoleText(long size) : capacity_and_flags(size)
	{
		data = (char *)hkMemoryInstance->allocateChunk(size, 0x12);
	}
	~hkConsoleText()
	{
		if ((capacity_and_flags & 0x80000000) == 0)
			hkMemoryInstance->deallocateChunk(data, capacity_and_flags & 0x7fffffff, 0x12);
	}
};

// @retail 0x2d7c00
int hkConsoleStreamWriter::write(void const *data, int count)
{
	if (count)
	{
		char const *text = (char const *)data;
		if (text[count - 1] == 0)
		{
			OutputDebugStringA(text);
			printf("%s", text);
		}
		else
		{
			hkConsoleText buffer(count + 1);
			for (int i = 0; i < count; ++i)
				buffer.data[i] = text[i];
			buffer.data[count] = 0;
			OutputDebugStringA(buffer.data);
			printf("%s", buffer.data);
		}
	}
	return count;
}
