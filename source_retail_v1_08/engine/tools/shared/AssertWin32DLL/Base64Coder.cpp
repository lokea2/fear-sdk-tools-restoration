#include "stdafx.h"
#include "Base64Coder.h"

static char Base64Digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

BOOL Base64Coder::m_Init = FALSE;
char Base64Coder::m_DecodeTable[256];

#ifndef PAGESIZE
#define PAGESIZE 4096
#endif

#ifndef ROUNDTOPAGE
#define ROUNDTOPAGE(a) ((((a) / 4096) + 1) * 4096)
#endif

Base64Coder::Base64Coder() : m_pDBuffer(NULL), m_pEBuffer(NULL), m_nDBufLen(0), m_nEBufLen(0)
{
}

Base64Coder::~Base64Coder()
{
	if (m_pDBuffer != NULL)
	{
		delete [] m_pDBuffer;
		m_pDBuffer = NULL;
	}

	if (m_pEBuffer != NULL)
	{
		delete [] m_pEBuffer;
		m_pEBuffer = NULL;
	}
}

LPCSTR Base64Coder::DecodedMessage() const
{
	return (LPCSTR)m_pDBuffer;
}

LPCSTR Base64Coder::EncodedMessage() const
{
	return (LPCSTR)m_pEBuffer;
}

DWORD Base64Coder::DecodedMessageSize() const
{
	return m_nDDataLen;
}

DWORD Base64Coder::EncodedMessageSize() const
{
	return m_nEDataLen;
}

void Base64Coder::AllocEncode(DWORD nSize)
{
	if (m_nEBufLen < nSize)
	{
		if (m_pEBuffer != NULL)
			delete [] m_pEBuffer;

		m_nEBufLen = ROUNDTOPAGE(nSize);
		m_pEBuffer = new BYTE[m_nEBufLen];
	}

	::ZeroMemory(m_pEBuffer, m_nEBufLen);
	m_nEDataLen = 0;
}

void Base64Coder::AllocDecode(DWORD nSize)
{
	if (m_nDBufLen < nSize)
	{
		if (m_pDBuffer != NULL)
			delete [] m_pDBuffer;

		m_nDBufLen = ROUNDTOPAGE(nSize);
		m_pDBuffer = new BYTE[m_nDBufLen];
	}

	::ZeroMemory(m_pDBuffer, m_nDBufLen);
	m_nDDataLen = 0;
}

void Base64Coder::SetEncodeBuffer(const PBYTE pBuffer, DWORD nBufLen)
{
	DWORD i = 0;

	AllocEncode(nBufLen);
	while (i < nBufLen)
	{
		if (!_IsBadMimeChar(pBuffer[i]))
		{
			m_pEBuffer[m_nEDataLen] = pBuffer[i];
			m_nEDataLen++;
		}

		i++;
	}
}

void Base64Coder::SetDecodeBuffer(const PBYTE pBuffer, DWORD nBufLen)
{
	AllocDecode(nBufLen);
	::CopyMemory(m_pDBuffer, pBuffer, nBufLen);
	m_nDDataLen = nBufLen;
}

void Base64Coder::Encode(const PBYTE pBuffer, DWORD nBufLen)
{
	SetDecodeBuffer(pBuffer, nBufLen);
	AllocEncode(nBufLen * 2);

	TempBucket Raw;
	DWORD nIndex = 0;

	while ((nIndex + 3) <= nBufLen)
	{
		Raw.Clear();
		::CopyMemory(&Raw, m_pDBuffer + nIndex, 3);
		Raw.m_nSize = 3;
		_EncodeToBuffer(Raw, m_pEBuffer + m_nEDataLen);
		nIndex += 3;
		m_nEDataLen += 4;
	}

	if (nBufLen > nIndex)
	{
		Raw.Clear();
		Raw.m_nSize = (BYTE)(nBufLen - nIndex);
		::CopyMemory(&Raw, m_pDBuffer + nIndex, nBufLen - nIndex);
		_EncodeToBuffer(Raw, m_pEBuffer + m_nEDataLen);
		m_nEDataLen += 4;
	}
}

void Base64Coder::Encode(LPCSTR szMessage)
{
	if (szMessage != NULL)
		Encode((const PBYTE)szMessage, (DWORD)strlen(szMessage));
}

void Base64Coder::Decode(const PBYTE pBuffer, DWORD nBufLen)
{
	if (!m_Init)
		_Init();

	SetEncodeBuffer(pBuffer, nBufLen);
	AllocDecode(nBufLen);

	TempBucket Raw;
	DWORD nIndex = 0;

	while ((nIndex + 4) <= m_nEDataLen)
	{
		Raw.Clear();
		Raw.m_nData[0] = m_DecodeTable[m_pEBuffer[nIndex]];
		Raw.m_nData[1] = m_DecodeTable[m_pEBuffer[nIndex + 1]];
		Raw.m_nData[2] = m_DecodeTable[m_pEBuffer[nIndex + 2]];
		Raw.m_nData[3] = m_DecodeTable[m_pEBuffer[nIndex + 3]];

		if (Raw.m_nData[2] == 255)
			Raw.m_nData[2] = 0;
		if (Raw.m_nData[3] == 255)
			Raw.m_nData[3] = 0;

		Raw.m_nSize = 4;
		_DecodeToBuffer(Raw, m_pDBuffer + m_nDDataLen);
		nIndex += 4;
		m_nDDataLen += 3;
	}

	// If nIndex < m_nEDataLen, then we got a decode message without padding.
	// We may want to throw some kind of warning here, but we are still required
	// to handle the decoding as if it was properly padded.
	if (nIndex < m_nEDataLen)
	{
		Raw.Clear();
		for (DWORD i = nIndex; i < m_nEDataLen; i++)
		{
			Raw.m_nData[i - nIndex] = m_DecodeTable[m_pEBuffer[i]];
			Raw.m_nSize++;
			if (Raw.m_nData[i - nIndex] == 255)
				Raw.m_nData[i - nIndex] = 0;
		}

		_DecodeToBuffer(Raw, m_pDBuffer + m_nDDataLen);
		m_nDDataLen += (m_nEDataLen - nIndex);
	}
}

void Base64Coder::Decode(LPCSTR szMessage)
{
	if (szMessage != NULL)
		Decode((const PBYTE)szMessage, (DWORD)strlen(szMessage));
}

ULONG Base64Coder::_DecodeToBuffer(const TempBucket& Decode, PBYTE pBuffer)
{
	TempBucket Data;
	ULONG nCount = 0;

	_DecodeRaw(Data, Decode);

	for (int i = 0; i < 3; i++)
	{
		pBuffer[i] = Data.m_nData[i];
		if (pBuffer[i] != 255)
			nCount++;
	}

	return nCount;
}

void Base64Coder::_EncodeToBuffer(const TempBucket& Decode, PBYTE pBuffer)
{
	TempBucket Data;

	_EncodeRaw(Data, Decode);

	for (int i = 0; i < 4; i++)
		pBuffer[i] = Base64Digits[Data.m_nData[i]];

	switch (Decode.m_nSize)
	{
	case 1:
		pBuffer[2] = '=';
	case 2:
		pBuffer[3] = '=';
	}
}

void Base64Coder::_DecodeRaw(TempBucket& Data, const TempBucket& Decode)
{
	BYTE nTemp;

	Data.m_nData[0] = Decode.m_nData[0];
	Data.m_nData[0] <<= 2;

	nTemp = Decode.m_nData[1];
	nTemp >>= 4;
	nTemp &= 0x03;
	Data.m_nData[0] |= nTemp;

	Data.m_nData[1] = Decode.m_nData[1];
	Data.m_nData[1] <<= 4;

	nTemp = Decode.m_nData[2];
	nTemp >>= 2;
	nTemp &= 0x0F;
	Data.m_nData[1] |= nTemp;

	Data.m_nData[2] = Decode.m_nData[2];
	Data.m_nData[2] <<= 6;
	nTemp = Decode.m_nData[3];
	nTemp &= 0x3F;
	Data.m_nData[2] |= nTemp;
}

void Base64Coder::_EncodeRaw(TempBucket& Data, const TempBucket& Decode)
{
	BYTE nTemp;

	Data.m_nData[0] = Decode.m_nData[0];
	Data.m_nData[0] >>= 2;

	Data.m_nData[1] = Decode.m_nData[0];
	Data.m_nData[1] <<= 4;
	nTemp = Decode.m_nData[1];
	nTemp >>= 4;
	Data.m_nData[1] |= nTemp;
	Data.m_nData[1] &= 0x3F;

	Data.m_nData[2] = Decode.m_nData[1];
	Data.m_nData[2] <<= 2;

	nTemp = Decode.m_nData[2];
	nTemp >>= 6;

	Data.m_nData[2] |= nTemp;
	Data.m_nData[2] &= 0x3F;

	Data.m_nData[3] = Decode.m_nData[2];
	Data.m_nData[3] &= 0x3F;
}

BOOL Base64Coder::_IsBadMimeChar(BYTE nData)
{
	switch (nData)
	{
	case '\r':
	case '\n':
	case '\t':
	case ' ':
	case '\b':
	case '\a':
	case '\f':
	case '\v':
		return TRUE;
	default:
		return FALSE;
	}
}

void Base64Coder::_Init()
{
	// Initialize Decoding table.
	int i;

	for (i = 0; i < 256; i++)
		m_DecodeTable[i] = -2;

	for (i = 0; i < 64; i++)
	{
		m_DecodeTable[Base64Digits[i]] = i;
		m_DecodeTable[Base64Digits[i] | 0x80] = i;
	}

	m_DecodeTable['='] = -1;
	m_DecodeTable['=' | 0x80] = -1;

	m_Init = TRUE;
}
