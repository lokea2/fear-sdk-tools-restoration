//------------------------------------------------------------------------------
// FileStream.cpp
//
// (File and names reconstructed. The class is a variant of SSFile of streamsim.cpp.)
//------------------------------------------------------------------------------
#include "ltbasedefs.h"
#include "genltstream.h"
#include "FileStream.h"
#include <stdio.h>
#include <string.h>

class CFileStream : public CGenLTStream
{
public:

	CFileStream(FILE* pFile);
	~CFileStream();
	void Release();
	LTRESULT Read(void* pData, uint32 nSize);
	LTRESULT Write(const void* pData, uint32 nSize);
	LTRESULT ErrorStatus();
	LTRESULT SeekTo(uint32 nOffset);
	LTRESULT GetPos(uint32* pOffset);
	LTRESULT GetLen(uint32* pLen);

	FILE*	m_pFile;
	bool	m_bError;
};

CFileStream::CFileStream(FILE* pFile) :
	m_pFile(pFile),
	m_bError(false)
{
}

CFileStream::~CFileStream()
{
	if(m_pFile)
		fclose(m_pFile);
}

void CFileStream::Release()
{
	delete this;
}

LTRESULT CFileStream::Read(void* pData, uint32 nSize)
{
	if(!m_pFile)
		return LT_ERROR;

	if(nSize == 0)
		return LT_OK;

	if(fread(pData, 1, nSize, m_pFile) == nSize)
		return LT_OK;

	memset(pData, 0, nSize);
	m_bError = true;
	return LT_ERROR;
}

LTRESULT CFileStream::Write(const void* pData, uint32 nSize)
{
	if(!m_pFile)
		return LT_ERROR;

	if(nSize == 0)
		return LT_OK;

	if(fwrite(pData, 1, nSize, m_pFile) == nSize)
		return LT_OK;

	m_bError = true;
	return LT_ERROR;
}

LTRESULT CFileStream::ErrorStatus()
{
	return m_bError ? LT_ERROR : LT_OK;
}

LTRESULT CFileStream::SeekTo(uint32 nOffset)
{
	if(!m_pFile)
		return LT_ERROR;

	return (fseek(m_pFile, nOffset, SEEK_SET) == 0) ? LT_OK : LT_ERROR;
}

LTRESULT CFileStream::GetPos(uint32* pOffset)
{
	if(!m_pFile)
	{
		*pOffset = 0;
		return LT_ERROR;
	}

	long nPos = ftell(m_pFile);
	*pOffset = (uint32)nPos;
	return (nPos == -1) ? LT_ERROR : LT_OK;
}

LTRESULT CFileStream::GetLen(uint32* pLen)
{
	if(!m_pFile)
	{
		*pLen = 0;
		return LT_ERROR;
	}

	long nPos = ftell(m_pFile);
	fseek(m_pFile, 0, SEEK_END);
	*pLen = (uint32)ftell(m_pFile);
	fseek(m_pFile, nPos, SEEK_SET);
	return LT_OK;
}

ILTStream* OpenFileStream(const char* pszFile, const char* pszMode)
{
	FILE* pFile = fopen(pszFile, pszMode);
	if(!pFile)
		return NULL;

	return new CFileStream(pFile);
}
