// @flags /O2 /Ob1 /GL-
// A binary file reader with a saved seek position and one-byte status.
#include "hkStdioStreamReader.h"
// @retail 0x2d7880
hkStdioStreamReader::hkStdioStreamReader(const char *name)
	: m_isOk(true)
{
	m_handle = fopen(name, "rb");
	m_isOk = m_handle != 0;
}
// @retail 0x2d78c0
long hkStdioStreamReader::setMark(long limit)
{
	m_markPos = tell();
	return m_markPos == -1;
}
// @retail 0x2d78e0
long hkStdioStreamReader::rewindToMark()
{
	return seek(m_markPos, 0);
}
// @retail 0x2d78f0
int hkStdioStreamReader::read(void *data, int count)
{
	int done = (int)fread(data, 1, count, m_handle);
	if (done <= 0)
	{
		m_isOk = false;
	}
	return done;
}
// @retail 0x2d7920
hkBool hkStdioStreamReader::isOk()
{
	return m_isOk;
}
// @retail 0x2d7930
long hkStdioStreamReader::seek(long offset, long origin)
{
	return fseek(m_handle, offset, origin) != 0;
}
// @retail 0x2d7950
long hkStdioStreamReader::tell()
{
	return ftell(m_handle);
}
// @retail 0x2d7990
// @retail 0x2d7960 deleting hkStdioStreamReader
