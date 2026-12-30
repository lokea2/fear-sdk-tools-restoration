// @flags /O2 /Ob1 /GL-
// A binary file stream: writing, closing on failure, flushing and seeking.
#include "hkStdioStreamWriter.h"
// @retail 0x2d7aa0
hkStdioStreamWriter::hkStdioStreamWriter(const char *name)
	: m_owns(true)
{
	m_handle = fopen(name, "wb");
}
// @retail 0x2d7ad0
int hkStdioStreamWriter::write(const void *data, int count)
{
	if (m_handle)
	{
		int written = (int)fwrite(data, 1, count, m_handle);
		if (written <= 0)
		{
			close();
		}
		return written;
	}
	return 0;
}
// @retail 0x2d7b10
void hkStdioStreamWriter::close()
{
	if (m_handle > 0 && m_owns)
	{
		fclose(m_handle);
	}
	m_handle = 0;
}
// @retail 0x2d7b40
void hkStdioStreamWriter::flush()
{
	if (m_handle)
	{
		fflush(m_handle);
	}
}
// @retail 0x2d7b50
hkBool hkStdioStreamWriter::isOk() const
{
	return m_handle != 0;
}
// @retail 0x2d7b70
int hkStdioStreamWriter::seek(int offset, SeekWhence whence)
{
	return fseek(m_handle, offset, whence) != 0;
}
// @retail 0x2d7b90
int hkStdioStreamWriter::tell() const
{
	return ftell(m_handle);
}
// @retail 0x2d7bd0
// @retail 0x2d7ba0 deleting hkStdioStreamWriter
