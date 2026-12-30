#include "bdefs.h"
#include "genltstreams.h"
#include "streamsim_fear.h"
#include <stdio.h>

class SSInFile : public CGenLTInStream
{
public:
	SSInFile(FILE* pFile) : m_bError(false) { m_pFile = pFile; }
	~SSInFile()
	{
		if (m_pFile)
			fclose(m_pFile);
	}

	void Release()
	{
		delete this;
	}

	LTRESULT Read(void* pData, uint32 size)
	{
		if (!m_pFile)
			return LT_ERROR;
		if (size == 0)
			return LT_OK;
		if (fread(pData, 1, size, m_pFile) == size)
			return LT_OK;

		memset(pData, 0, size);
		m_bError = true;
		return LT_ERROR;
	}

	bool HasErrorOccurred() { return m_bError; }
	bool CanSeek() { return true; }

	LTRESULT SeekTo(uint64 offset)
	{
		if (!m_pFile)
			return LT_ERROR;
		return (fseek(m_pFile, (long)offset, SEEK_SET) != 0) ? LT_ERROR : LT_OK;
	}

	uint64 GetPos()
	{
		if (!m_pFile)
			return 0;
		return ftell(m_pFile);
	}

	uint64 GetLen()
	{
		if (!m_pFile)
			return 0;

		const long nPos = ftell(m_pFile);
		fseek(m_pFile, 0, SEEK_END);
		const uint32 nLen = (uint32)ftell(m_pFile);
		fseek(m_pFile, nPos, SEEK_SET);
		return nLen;
	}

private:
	FILE* m_pFile;
	bool m_bError;
};

class SSInMemStream : public CGenLTInStream
{
public:
	SSInMemStream(const uint8* pData, uint32 nSize) : m_pData(pData), m_nSize(nSize)
	{
		m_nPos = 0;
		m_bError = false;
	}

	void Release()
	{
		delete this;
	}

	LTRESULT Read(void* pData, uint32 size)
	{
		if (size == 0)
			return LT_OK;

		if (m_nPos + size > m_nSize)
		{
			m_nPos = m_nSize;
			m_bError = true;
			memset(pData, 0, size);
			return LT_ERROR;
		}

		memcpy(pData, m_pData + m_nPos, size);
		m_nPos += size;
		return LT_OK;
	}

	bool HasErrorOccurred() { return m_bError; }
	bool CanSeek() { return true; }

	LTRESULT SeekTo(uint64 offset)
	{
		if (offset > m_nSize)
			return LT_ERROR;

		m_nPos = offset;
		return LT_OK;
	}

	uint64 GetPos() { return m_nPos; }
	uint64 GetLen() { return m_nSize; }

private:
	const uint8* m_pData;
	uint64 m_nPos;
	uint64 m_nSize;
	bool m_bError;
};

class SSOutFile : public CGenLTOutStream
{
public:
	SSOutFile(FILE* pFile) : m_bError(false) { m_pFile = pFile; }
	~SSOutFile()
	{
		if (m_pFile)
			fclose(m_pFile);
	}

	void Release()
	{
		delete this;
	}

	LTRESULT Write(const void* pData, uint32 size)
	{
		if (!m_pFile)
			return LT_ERROR;
		if (size == 0)
			return LT_OK;
		else if (fwrite(pData, 1, size, m_pFile) == size)
			return LT_OK;
		else
		{
			m_bError = true;
			return LT_ERROR;
		}
	}

	bool HasErrorOccurred() { return m_bError; }
	bool CanSeek() { return true; }

	LTRESULT SeekTo(uint64 offset)
	{
		if (!m_pFile)
			return LT_ERROR;
		return (fseek(m_pFile, (long)offset, SEEK_SET) != 0) ? LT_ERROR : LT_OK;
	}

	uint64 GetPos()
	{
		if (!m_pFile)
			return 0;
		return ftell(m_pFile);
	}

private:
	FILE* m_pFile;
	bool m_bError;
};

class SSOutMemStream : public CGenLTOutStream
{
public:
	SSOutMemStream(std::vector<uint8>& Buffer) : m_nPos(Buffer.size()), m_pBuffer(&Buffer) {}

	void Release()
	{
		delete this;
	}

	LTRESULT Write(const void* pData, uint32 size)
	{
		const uint8* pBytes = static_cast<const uint8*>(pData);
		m_pBuffer->insert(m_pBuffer->begin() + m_nPos, pBytes, pBytes + size);
		m_nPos += size;
		return LT_OK;
	}

	bool HasErrorOccurred() { return false; }
	bool CanSeek() { return true; }

	LTRESULT SeekTo(uint64 offset)
	{
		m_nPos = (uint32)offset;
		return LT_OK;
	}

	uint64 GetPos() { return m_nPos; }

private:
	uint32 m_nPos;
	std::vector<uint8>* m_pBuffer;
};

ILTInStream* OpenInFile(const char* pszFilename)
{
	FILE* pFile = fopen(pszFilename, "rb");
	if (!pFile)
		return NULL;

	SSInFile* pStream = new SSInFile(pFile);
	if (!pStream)
		fclose(pFile);
	return pStream;
}

ILTInStream* OpenInMemoryStream(const uint8* pData, uint32 nSize)
{
	return new SSInMemStream(pData, nSize);
}

ILTOutStream* OpenOutMemoryStream(std::vector<uint8>& Buffer)
{
	return new SSOutMemStream(Buffer);
}

ILTOutStream* OpenOutFile(const char* pszFilename)
{
	FILE* pFile = fopen(pszFilename, "wb");
	if (!pFile)
		return NULL;

	SSOutFile* pStream = new SSOutFile(pFile);
	if (!pStream)
		fclose(pFile);
	return pStream;
}
