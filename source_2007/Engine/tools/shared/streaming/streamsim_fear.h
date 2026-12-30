#ifndef __FEAR_STREAMSIM_H__
#define __FEAR_STREAMSIM_H__

#include "iltinstream.h"
#include "iltoutstream.h"
#include <vector>
#include "genltstreams.h"

// in the header, because WriteWave takes the data directly out of the stream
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

public:
	const uint8* m_pData;
	uint64 m_nPos;
	uint64 m_nSize;
	bool m_bError;
};

ILTInStream* OpenInFile(const char* pszFilename);
ILTInStream* OpenInMemoryStream(const uint8* pData, uint32 nSize);
ILTOutStream* OpenOutMemoryStream(std::vector<uint8>& Buffer);
ILTOutStream* OpenOutFile(const char* pszFilename);

#endif
