#include "stdafx.h"
#include "EnumFileParser.h"
#include "sys\win\mpstrconv.h"
#include "ltstrutils.h"
#include <ctype.h>
#include <string>

CEnumFileParser::CEnumFileParser()
	: m_hFile(NULL), m_hFileMap(NULL), m_pView(NULL), m_cMark(0), m_pLE(NULL), m_pBE(NULL)
{
}

CEnumFileParser::~CEnumFileParser()
{
	delete m_pLE;
	delete m_pBE;
}

void CEnumFileParser::Close()
{
	if (m_pView)
	{
		::UnmapViewOfFile(m_pView);
		m_pView = NULL;
	}
	if (m_hFileMap)
	{
		::CloseHandle(m_hFileMap);
		m_hFileMap = NULL;
	}
	if (m_hFile)
	{
		::CloseHandle(m_hFile);
		m_hFile = NULL;
	}
	if (m_pLE)
	{
		delete m_pLE;
		m_pLE = NULL;
	}
	if (m_pBE)
	{
		delete m_pBE;
		m_pBE = NULL;
	}
}

bool CEnumFileParser::Open(const char* pszFilename)
{
	Close();

	m_hFile = ::CreateFile(pszFilename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (m_hFile == INVALID_HANDLE_VALUE)
	{
		Close();
		return false;
	}

	m_hFileMap = ::CreateFileMapping(m_hFile, NULL, PAGE_READONLY, 0, 0, NULL);
	if (m_hFileMap == INVALID_HANDLE_VALUE)
	{
		Close();
		return false;
	}

	// look at the byte order mark
	m_pView = ::MapViewOfFile(m_hFileMap, FILE_MAP_READ, 0, 0, sizeof(wchar_t));
	if (!m_pView)
	{
		Close();
		return false;
	}

	switch (*(wchar_t*)m_pView)
	{
	case 0xFEFF:
		m_cMark = 0xFEFF;
		m_pLE = new CGDBEditFileIO_UTF16LE(true, m_hFile, m_hFileMap);
		return true;
	case 0xFFFE:
		m_cMark = 0xFFFE;
		m_pBE = new CGDBEditFileIO_UTF16BE(true, m_hFile, m_hFileMap);
		return true;
	}

	Close();
	return false;
}

void CEnumFileParser::TrimRight(char* pszLine)
{
	for (int nChar = LTStrLen(pszLine) - 1; nChar >= 0; --nChar)
	{
		if (!isspace(pszLine[nChar]))
			break;
		pszLine[nChar] = '\0';
	}
}

bool CEnumFileParser::ReadLine(char* pszLine, uint32 nMaxChars)
{
	if (!pszLine)
		return false;

	std::string sLine;
	wchar_t szLine[1024];

	if (m_pLE && m_pLE->getline(szLine, 1024))
	{
		LTStrCpy(pszLine, MPW2A(szLine), nMaxChars);
		TrimRight(pszLine);
		return true;
	}

	if (m_pBE && m_pBE->getline(szLine, 1024))
	{
		LTStrCpy(pszLine, MPW2A(szLine), nMaxChars);
		TrimRight(pszLine);
		return true;
	}

	return false;
}
