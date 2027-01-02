#include <afxwin.h>
#include "ltbasedefs.h"
#include "ltassert.h"
#include "UnicodeFileParse.h"

CUnicodeFileIO_UTF16LE::CUnicodeFileIO_UTF16LE(bool bRead, HANDLE hFile, HANDLE hFileMap) :
	m_pBuffer(NULL),
	m_pCurr(NULL),
	m_pEnd(NULL)
{
	if(bRead)
		open_read(hFile, hFileMap);
	else
		open_write(hFile);
}

bool CUnicodeFileIO_UTF16LE::open_read(HANDLE hFile, HANDLE hFileMap)
{
#line 67
	LTASSERT(hFile, "CUnicodeFileIO_UTF16LE::open_read");
	LTASSERT(hFileMap, "CUnicodeFileIO_UTF16LE::open_read");

	m_hFile = hFile;
	m_hMapping = hFileMap;
	DWORD nSize = GetFileSize(hFile, NULL);
	if(nSize <= sizeof(wchar_t))
		return false;

	m_pCurr = m_pBuffer = (wchar_t*)MapViewOfFile(m_hMapping, FILE_MAP_READ, 0, 0, nSize);
	if(!m_pBuffer)
		return false;

	m_pEnd = m_pBuffer + nSize / sizeof(wchar_t);
	++m_pCurr;
	return true;
}

bool CUnicodeFileIO_UTF16LE::open_write(HANDLE hFile)
{
#line 92
	LTASSERT(hFile, "CUnicodeFileIO_UTF16LE::open_write");

	m_hFile = hFile;
	m_pBuffer = NULL;
	wchar_t nBOM = 0xFEFF;
	DWORD nWritten;
	return WriteFile(hFile, &nBOM, sizeof(nBOM), &nWritten, NULL) ? true : false;
}

CUnicodeFileIO_UTF16BE::CUnicodeFileIO_UTF16BE(bool bRead, HANDLE hFile, HANDLE hFileMap) :
	m_pBuffer(NULL),
	m_pCurr(NULL),
	m_pEnd(NULL)
{
	if(bRead)
		open_read(hFile, hFileMap);
	else
		open_write(hFile);
}

bool CUnicodeFileIO_UTF16BE::open_read(HANDLE hFile, HANDLE hFileMap)
{
#line 152
	LTASSERT(hFile, "CUnicodeFileIO_UTF16BE::open_read");
	LTASSERT(hFileMap, "CUnicodeFileIO_UTF16BE::open_read");

	m_hFile = hFile;
	m_hMapping = hFileMap;
	DWORD nSize = GetFileSize(hFile, NULL);
	if(nSize <= sizeof(wchar_t))
		return false;

	m_pCurr = m_pBuffer = (wchar_t*)MapViewOfFile(m_hMapping, FILE_MAP_READ, 0, 0, nSize);
	if(!m_pBuffer)
		return false;

	m_pEnd = m_pBuffer + nSize / sizeof(wchar_t);
	++m_pCurr;
	return true;
}

bool CUnicodeFileIO_UTF16BE::open_write(HANDLE hFile)
{
#line 177
	LTASSERT(hFile, "CUnicodeFileIO_UTF16BE::open_write");

	m_hFile = hFile;
	m_pBuffer = NULL;
	wchar_t nBOM = 0xFFFE;
	DWORD nWritten;
	return WriteFile(hFile, &nBOM, sizeof(nBOM), &nWritten, NULL) ? true : false;
}

CUnicodeFileIO_UTF16BE::~CUnicodeFileIO_UTF16BE()
{
	if(m_pBuffer)
	{
		UnmapViewOfFile(m_pBuffer);
		m_pCurr = NULL;
		m_pBuffer = NULL;
	}
}
