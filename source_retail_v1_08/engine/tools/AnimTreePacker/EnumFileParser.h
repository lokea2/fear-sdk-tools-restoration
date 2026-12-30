// Reads a text file of the database editor line by line. (Names reconstructed.)
#ifndef __ENUMFILEPARSER_H__
#define __ENUMFILEPARSER_H__

#include "GDBEditFileParseIO.h"

class CEnumFileParser
{
public:
	CEnumFileParser();
	~CEnumFileParser();

	bool Open(const char* pszFilename);
	void Close();
	bool ReadLine(char* pszLine, uint32 nMaxChars);

private:
	void TrimRight(char* pszLine);

	HANDLE m_hFile;
	HANDLE m_hFileMap;
	void* m_pView;
	wchar_t m_cMark;
	CGDBEditFileIO_UTF16LE* m_pLE;
	CGDBEditFileIO_UTF16BE* m_pBE;
};

#endif
