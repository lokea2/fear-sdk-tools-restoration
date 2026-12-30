// Base64Coder.h: base 64 encoder and decoder that came with the mail classes (PJNSMTP) of that time.
// The names of the members are ours where the DLL does not show them.
#ifndef __BASE64CODER_H__
#define __BASE64CODER_H__

class Base64Coder
{
public:
	Base64Coder();
	virtual ~Base64Coder();

	virtual void	Encode(const PBYTE pBuffer, DWORD nBufLen);
	virtual void	Encode(LPCSTR szMessage);
	virtual void	Decode(const PBYTE pBuffer, DWORD nBufLen);
	virtual void	Decode(LPCSTR szMessage);

	virtual LPCSTR	DecodedMessage() const;
	virtual LPCSTR	EncodedMessage() const;
	virtual DWORD	DecodedMessageSize() const;
	virtual DWORD	EncodedMessageSize() const;

protected:
	// Four 6-bit or three 8-bit values on their way through the coder.
	class TempBucket
	{
	public:
		void	Clear() { ::ZeroMemory(m_nData, 4); m_nSize = 0; }

		BYTE	m_nData[4];
		BYTE	m_nSize;
	};

	virtual void	AllocEncode(DWORD nSize);
	virtual void	AllocDecode(DWORD nSize);
	virtual void	SetEncodeBuffer(const PBYTE pBuffer, DWORD nBufLen);
	virtual void	SetDecodeBuffer(const PBYTE pBuffer, DWORD nBufLen);
	virtual void	_EncodeToBuffer(const TempBucket& Decode, PBYTE pBuffer);
	virtual ULONG	_DecodeToBuffer(const TempBucket& Decode, PBYTE pBuffer);
	virtual void	_EncodeRaw(TempBucket& Data, const TempBucket& Decode);
	virtual void	_DecodeRaw(TempBucket& Data, const TempBucket& Decode);
	virtual BOOL	_IsBadMimeChar(BYTE nData);

	void			_Init();

	PBYTE			m_pDBuffer;
	PBYTE			m_pEBuffer;
	DWORD			m_nDBufLen;
	DWORD			m_nEBufLen;
	DWORD			m_nDDataLen;
	DWORD			m_nEDataLen;

	static char		m_DecodeTable[256];
	static BOOL		m_Init;
};

#endif // __BASE64CODER_H__
