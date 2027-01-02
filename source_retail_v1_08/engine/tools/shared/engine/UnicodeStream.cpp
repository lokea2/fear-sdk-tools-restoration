#include <afxwin.h>
#include "ltbasedefs.h"
#include "ltassert.h"
#include "UnicodeFileParse.h"

CUnicodeFileIO_UTF16LE::CUnicodeFileIO_UTF16LE(wchar_t* pBuffer, uint32 nSize) :
	m_hFile(NULL),
	m_hMapping(NULL),
	m_pBuffer(pBuffer)
{
	m_pEnd = pBuffer + nSize / sizeof(wchar_t);
	m_pCurr = pBuffer + 1;
}

CUnicodeFileIO_UTF16LE::~CUnicodeFileIO_UTF16LE()
{
	if(m_pBuffer && m_hMapping)
	{
		UnmapViewOfFile(m_pBuffer);
		m_pCurr = NULL;
		m_pBuffer = NULL;
	}
}
