// Reads and writes the text files of the database editor (UTF-16, both byte orders). (The names of the classes, of
// open_read and open_write and of the .cpp are the authors'; the rest is reconstructed.)
#ifndef __GDBEDITFILEPARSEIO_H__
#define __GDBEDITFILEPARSEIO_H__

#include <windows.h>
#include "ltbasetypes.h"

class CGDBEditFileIO_UTF16LE
{
public:
	CGDBEditFileIO_UTF16LE(bool bRead, HANDLE hFile, HANDLE hFileMap);
	~CGDBEditFileIO_UTF16LE();

	bool open_read(HANDLE hFile, HANDLE hFileMap);
	bool open_write(HANDLE hFile);
	void close();

	wchar_t get()
	{
		if (m_pCurrent == m_pEnd)
			return WEOF;
		return *m_pCurrent++;
	}
	void unget() { --m_pCurrent; }

	// __forceinline is our conclusion: the retail ReadLine has both getline inlined, and cl does not inline them by itself.
	// Reads a line without its end. false at the end of the file
	__forceinline bool getline(wchar_t* pszLine, uint32 nMaxChars)
	{
		for (uint32 nChar = 0; nChar < nMaxChars - 1; ++nChar)
		{
			wchar_t c = get();
			switch (c)
			{
			case L'\n':
				pszLine[nChar] = 0;
				return true;
			case L'\r':
				if (get() != L'\n')
					unget();
				pszLine[nChar] = 0;
				return true;
			case WEOF:
				pszLine[nChar] = 0;
				if (!nChar)
					return false;
				return true;
			}
			pszLine[nChar] = c;
		}
		pszLine[nMaxChars - 1] = 0;
		return true;
	}

private:
	HANDLE m_hFile;
	HANDLE m_hFileMap;
	const wchar_t* m_pBase;
	const wchar_t* m_pCurrent;
	const wchar_t* m_pEnd;
};

class CGDBEditFileIO_UTF16BE
{
public:
	CGDBEditFileIO_UTF16BE(bool bRead, HANDLE hFile, HANDLE hFileMap);
	~CGDBEditFileIO_UTF16BE();

	bool open_read(HANDLE hFile, HANDLE hFileMap);
	bool open_write(HANDLE hFile);
	void close();

	wchar_t get()
	{
		if (m_pCurrent == m_pEnd)
			return WEOF;
		wchar_t c = *m_pCurrent++;
		uint8* p = (uint8*)&c;
		p[0] ^= p[1];
		p[1] ^= p[0];
		p[0] ^= p[1];
		return c;
	}
	void unget() { --m_pCurrent; }

	// Reads a line without its end. false at the end of the file
	__forceinline bool getline(wchar_t* pszLine, uint32 nMaxChars)
	{
		for (uint32 nChar = 0; nChar < nMaxChars - 1; ++nChar)
		{
			wchar_t c = get();
			switch (c)
			{
			case L'\n':
				pszLine[nChar] = 0;
				return true;
			case L'\r':
				if (get() != L'\n')
					unget();
				pszLine[nChar] = 0;
				return true;
			case WEOF:
				pszLine[nChar] = 0;
				return false;
			}
			pszLine[nChar] = c;
		}
		pszLine[nMaxChars - 1] = 0;
		return true;
	}

private:
	HANDLE m_hFile;
	HANDLE m_hFileMap;
	const wchar_t* m_pBase;
	const wchar_t* m_pCurrent;
	const wchar_t* m_pEnd;
};

#endif
