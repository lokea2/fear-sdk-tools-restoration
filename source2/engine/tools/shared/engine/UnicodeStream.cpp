// (File name reconstructed.)
#include "stdafx.h"
#include "UnicodeFileParse.h"

CUnicodeStream::CUnicodeStream(wchar_t* pBuffer, uint32 nSize) :
	m_hFile(NULL),
	m_hMapping(NULL),
	m_pBuffer(pBuffer)
{
	m_pEnd = pBuffer + nSize / sizeof(wchar_t);
	m_pCurr = pBuffer + 1;
}

CUnicodeStream::~CUnicodeStream()
{
	if(m_pBuffer && m_hMapping)
	{
		UnmapViewOfFile(m_pBuffer);
		m_pCurr = NULL;
		m_pBuffer = NULL;
	}
}
