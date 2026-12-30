#ifndef HKSTRING_H
#define HKSTRING_H
// Havok (third-party physics library): hkString, its small wrappers of the C
// library's string and memory routines, and the header of a counted string's
// block.
#include <stdarg.h>

class hkString
{
public:
	// formats into a buffer of `count` bytes, from an argument list or from
	// the arguments that follow
	static int __cdecl vsnprintf(char *buffer, unsigned int count, char const *format, va_list arguments);
	static int __cdecl snprintf(char *buffer, unsigned int count, char const *format, ...);
	static int __cdecl sprintf(char *buffer, char const *format, ...);
	// compares two strings ignoring the case of ASCII letters: <0, 0 or >0
	static int __cdecl strCasecmp(char const *a, char const *b);
	// copies at most `count` characters, when there is room for any
	static void __cdecl strNcpy(char *destination, char const *source, unsigned int count);
	// the string's length (the C library's, out of line)
	static unsigned int __cdecl strLen(char const *string);
	// the last place the character appears in the string, or null
	static char *__cdecl strRchr(char const *string, int character);
	// copies `count` bytes, which may overlap the destination
	static void __cdecl memMove(void *destination, void const *source, unsigned int count);
	// copies `count` bytes
	static void __cdecl memCpy(void *destination, void const *source, long count);
	// fills `size` bytes with one byte value
	static void __cdecl memSet(void *buffer, int value, unsigned long size);
	// a copy of the string in a block from the Havok allocator
	static char *__cdecl strDup(char const *string);

	static inline char toLower(char c)
	{
		if (c >= 'A' && c <= 'Z')
		{
			return c + ('a' - 'A');
		}
		return c;
	}
};

// the header of a counted string's block (the characters follow it)
class hkStringData
{
public:
	long m_unknown0;
	long m_length;
	void release();
};

#endif
