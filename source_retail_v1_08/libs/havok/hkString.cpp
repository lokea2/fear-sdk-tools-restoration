// @flags /O2 /GL-
// Havok (third-party physics library): hkString: formatting, comparing
// without regard to letter case, copying and filling through the C library,
// and string copies in the Havok allocator's blocks.
#include <stdio.h>
#include <string.h>
#include "hkString.h"
#include "globals.h"

// @retail 0x2d8c90
int __cdecl hkString::vsnprintf(char *buffer, unsigned int count, char const *format, va_list arguments)
{
	return _vsnprintf(buffer, count, format, arguments);
}

// @retail 0x100738b0
int __cdecl hkString::snprintf(char *buffer, unsigned int count, char const *format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	return _vsnprintf(buffer, count, format, arguments);
}

// @retail 0x100738d0
int __cdecl hkString::sprintf(char *buffer, char const *format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	return vsprintf(buffer, format, arguments);
}

// @retail 0x100738f0
int __cdecl hkString::strCasecmp(char const *a, char const *b)
{
	for (int i = 0; a[i] != 0 || b[i] != 0; i++)
	{
		if (toLower(a[i]) < toLower(b[i]))
		{
			return -1;
		}
		if (toLower(a[i]) > toLower(b[i]))
		{
			return 1;
		}
	}
	return 0;
}

// @retail 0x10073970
void __cdecl hkString::strNcpy(char *destination, char const *source, unsigned int count)
{
	if (count)
	{
		strncpy(destination, source, count);
	}
}

// @retail 0x10073990
unsigned int __cdecl hkString::strLen(char const *string)
{
	return strlen(string);
}

// @retail 0x100739b0
char *__cdecl hkString::strRchr(char const *string, int character)
{
	return const_cast<char *>(strrchr(string, character));
}

// @retail 0x100739c0
void __cdecl hkString::memCpy(void *destination, void const *source, long count)
{
	memcpy(destination, source, count);
}

// @retail 0x100739e0
void __cdecl hkString::memMove(void *destination, void const *source, unsigned int count)
{
	memmove(destination, source, count);
}

// @retail 0x100739f0
void __cdecl hkString::memSet(void *buffer, int value, unsigned long size)
{
	memset(buffer, value, size);
}

// @retail 0x10073a20
char *__cdecl hkString::strDup(const char *string)
{
	char *copy = (char *)hkMemory::getInstance()->allocate(strlen(string) + 1, 0x11);
	strcpy(copy, string);
	return copy;
}

// @retail 0x2d8e50
void hkStringData::release()
{
	hkMemory::getInstance()->deallocateChunk(this, m_length + 0xd, 0x11);
}
