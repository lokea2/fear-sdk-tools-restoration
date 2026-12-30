#include "stdafx.h"
#include "GDBEditFileParseIO.h"
#include "ltassert.h"

CGDBEditFileIO_UTF16LE::CGDBEditFileIO_UTF16LE(bool bRead, HANDLE hFile, HANDLE hFileMap)
	: m_pBase(NULL), m_pCurrent(NULL), m_pEnd(NULL)
{
	if (bRead)
		open_read(hFile, hFileMap);
	else
		open_write(hFile);
}

CGDBEditFileIO_UTF16LE::~CGDBEditFileIO_UTF16LE()
{
	close();
}

bool CGDBEditFileIO_UTF16LE::open_read(HANDLE hFile, HANDLE hFileMap)
{
#line 56
	LTASSERT(hFile, "CGDBEditFileIO_UTF16LE::open_read");
	LTASSERT(hFileMap, "CGDBEditFileIO_UTF16LE::open_read");

	m_hFile = hFile;
	m_hFileMap = hFileMap;

	DWORD dwSize = ::GetFileSize(hFile, NULL);
	if (dwSize <= sizeof(wchar_t))
		return false;

	m_pBase = (const wchar_t*)::MapViewOfFile(m_hFileMap, FILE_MAP_READ, 0, 0, dwSize);
	m_pCurrent = m_pBase;
	if (!m_pCurrent)
		return false;

	m_pEnd = m_pBase + dwSize / sizeof(wchar_t);

	// skip the byte order mark
	m_pCurrent++;
	return true;
}

bool CGDBEditFileIO_UTF16LE::open_write(HANDLE hFile)
{
#line 81
	LTASSERT(hFile, "CGDBEditFileIO_UTF16LE::open_write");

	m_hFile = hFile;
	m_pBase = NULL;

	DWORD dwWritten;
	wchar_t cMark = 0xFEFF;
	return ::WriteFile(m_hFile, &cMark, sizeof(cMark), &dwWritten, NULL) ? true : false;
}

void CGDBEditFileIO_UTF16LE::close()
{
	if (m_pBase)
	{
		::UnmapViewOfFile(m_pBase);
		m_pCurrent = NULL;
		m_pBase = NULL;
	}
}

CGDBEditFileIO_UTF16BE::CGDBEditFileIO_UTF16BE(bool bRead, HANDLE hFile, HANDLE hFileMap)
	: m_pBase(NULL), m_pCurrent(NULL), m_pEnd(NULL)
{
	if (bRead)
		open_read(hFile, hFileMap);
	else
		open_write(hFile);
}

CGDBEditFileIO_UTF16BE::~CGDBEditFileIO_UTF16BE()
{
	close();
}

bool CGDBEditFileIO_UTF16BE::open_read(HANDLE hFile, HANDLE hFileMap)
{
#line 141
	LTASSERT(hFile, "CGDBEditFileIO_UTF16BE::open_read");
	LTASSERT(hFileMap, "CGDBEditFileIO_UTF16BE::open_read");

	m_hFile = hFile;
	m_hFileMap = hFileMap;

	DWORD dwSize = ::GetFileSize(hFile, NULL);
	if (dwSize <= sizeof(wchar_t))
		return false;

	m_pBase = (const wchar_t*)::MapViewOfFile(m_hFileMap, FILE_MAP_READ, 0, 0, dwSize);
	m_pCurrent = m_pBase;
	if (!m_pCurrent)
		return false;

	m_pEnd = m_pBase + dwSize / sizeof(wchar_t);

	// skip the byte order mark
	m_pCurrent++;
	return true;
}

bool CGDBEditFileIO_UTF16BE::open_write(HANDLE hFile)
{
#line 166
	LTASSERT(hFile, "CGDBEditFileIO_UTF16BE::open_write");

	m_hFile = hFile;
	m_pBase = NULL;

	DWORD dwWritten;
	wchar_t cMark = 0xFFFE;
	return ::WriteFile(m_hFile, &cMark, sizeof(cMark), &dwWritten, NULL) ? true : false;
}

void CGDBEditFileIO_UTF16BE::close()
{
	if (m_pBase)
	{
		::UnmapViewOfFile(m_pBase);
		m_pCurrent = NULL;
		m_pBase = NULL;
	}
}
