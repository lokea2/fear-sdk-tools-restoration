// Files with sections and keys, like .ini files, but in Unicode.
#ifndef __UNICODEFILEPARSE_H__
#define __UNICODEFILEPARSE_H__

#include <string>
#include <vector>
#include <algorithm>

// A Unicode text in the memory or in a mapped file
class CUnicodeFileIO_UTF16LE
{
public:
	// The buffer starts with the byte order mark and stays with the caller
	CUnicodeFileIO_UTF16LE(wchar_t* pBuffer, uint32 nSize);
	CUnicodeFileIO_UTF16LE(bool bRead, HANDLE hFile, HANDLE hFileMap);
	~CUnicodeFileIO_UTF16LE();

	wchar_t		GetChar()			{ return (m_pCurr == m_pEnd) ? (wchar_t)WEOF : *m_pCurr++; }
	void		UngetChar()			{ m_pCurr--; }
	wchar_t*	GetPosition()		{ return m_pCurr; }
	// Our name: the function was inlined
	// Forced inline (inferred): StringEdit.exe has it inline everywhere, the compiler alone would call it
	FORCE_INLINE bool ReadLine(std::wstring& sLine)
	{
		const wchar_t* pLine = m_pCurr;
		uint32 nLength = 0;
		while(true)
		{
			switch(GetChar())
			{
			case L'\n':
				sLine.assign(pLine, nLength);
				return true;
			case L'\r':
				if(GetChar() != L'\n')
					UngetChar();
				sLine.assign(pLine, nLength);
				return true;
			case WEOF:
				if(!nLength)
				{
					sLine.resize(0);
					return false;
				}
				sLine.assign(pLine, nLength);
				return true;
			default:
				nLength++;
				break;
			}
		}
	}

	// Our name, too. This one is used by GDBEdit only (enum files)
	// Forced inline (inferred): GDBEdit.exe has it inline, the compiler alone would call it
	FORCE_INLINE bool ReadLine(wchar_t* szLine, uint32 nMaxLength)
	{
		uint32 nLength = 0;
		while(nLength < nMaxLength - 1)
		{
			wchar_t nChar = GetChar();
			switch(nChar)
			{
			case L'\n':
				szLine[nLength] = 0;
				return true;
			case L'\r':
				if(GetChar() != L'\n')
					UngetChar();
				szLine[nLength] = 0;
				return true;
			case WEOF:
				szLine[nLength] = 0;
				if(!nLength)
					return false;
				return true;
			default:
				szLine[nLength++] = nChar;
				break;
			}
		}
		szLine[nMaxLength - 1] = 0;
		return true;
	}

	bool WriteChar(wchar_t nChar)
	{
		DWORD nWritten;
		return WriteFile(m_hFile, &nChar, sizeof(nChar), &nWritten, NULL) != FALSE;
	}
	bool WriteString(const wchar_t* wszString)
	{
		DWORD nWritten;
		return WriteFile(m_hFile, wszString, wcslen(wszString) * sizeof(wchar_t), &nWritten, NULL) != FALSE;
	}

private:
	bool open_read(HANDLE hFile, HANDLE hFileMap);
	bool open_write(HANDLE hFile);

	HANDLE		m_hFile;
	HANDLE		m_hMapping;
	wchar_t*	m_pBuffer;
	wchar_t*	m_pCurr;
	wchar_t*	m_pEnd;
};

// A Unicode text in the memory or in a mapped file
class CUnicodeFileIO_UTF16BE
{
public:
	CUnicodeFileIO_UTF16BE(bool bRead, HANDLE hFile, HANDLE hFileMap);
	~CUnicodeFileIO_UTF16BE();

	wchar_t		GetChar()			{ return (m_pCurr == m_pEnd) ? (wchar_t)WEOF : SwapBytes(*m_pCurr++); }
	void		UngetChar()			{ m_pCurr--; }
	wchar_t*	GetPosition()		{ return m_pCurr; }
	// Our name: the function was inlined
	// Forced inline (inferred): StringEdit.exe has it inline everywhere, the compiler alone would call it
	FORCE_INLINE bool ReadLine(std::wstring& sLine)
	{
		const wchar_t* pLine = m_pCurr;
		uint32 nLength = 0;
		while(true)
		{
			switch(GetChar())
			{
			case L'\n':
				sLine.assign(pLine, nLength);
				return true;
			case L'\r':
				if(GetChar() != L'\n')
					UngetChar();
				sLine.assign(pLine, nLength);
				return true;
			case WEOF:
				if(!nLength)
					sLine.resize(0);
				else
					sLine.assign(pLine, nLength);
				return false;
			default:
				nLength++;
				break;
			}
		}
	}

	// Our name, too. This one is used by GDBEdit only (enum files)
	// Forced inline (inferred): GDBEdit.exe has it inline, the compiler alone would call it
	FORCE_INLINE bool ReadLine(wchar_t* szLine, uint32 nMaxLength)
	{
		uint32 nLength = 0;
		while(nLength < nMaxLength - 1)
		{
			wchar_t nChar = GetChar();
			switch(nChar)
			{
			case L'\n':
				szLine[nLength] = 0;
				return true;
			case L'\r':
				if(GetChar() != L'\n')
					UngetChar();
				szLine[nLength] = 0;
				return true;
			case WEOF:
				szLine[nLength] = 0;
				return false;
			default:
				szLine[nLength++] = nChar;
				break;
			}
		}
		szLine[nMaxLength - 1] = 0;
		return true;
	}

	bool WriteChar(wchar_t nChar)
	{
		nChar = SwapBytes(nChar);
		DWORD nWritten;
		return WriteFile(m_hFile, &nChar, sizeof(nChar), &nWritten, NULL) != FALSE;
	}
	// Forced inline (inferred): StringEdit.exe has it inline everywhere, the compiler alone would call it
	FORCE_INLINE bool WriteString(const wchar_t* wszString)
	{
		uint32 nLength = wcslen(wszString);
		wchar_t* pBuffer = new wchar_t[nLength + 1];
		if(!pBuffer)
			return false;
		for(uint32 nChar = 0; nChar < nLength; nChar++)
			pBuffer[nChar] = SwapBytes(wszString[nChar]);
		DWORD nWritten;
		bool bResult = WriteFile(m_hFile, wszString, nLength * sizeof(wchar_t), &nWritten, NULL) != FALSE;
		delete [] pBuffer;
		return bResult;
	}

private:
	static wchar_t SwapBytes(wchar_t nChar)
	{
		uint8* pBytes = (uint8*)&nChar;
		pBytes[0] ^= pBytes[1];
		pBytes[1] ^= pBytes[0];
		pBytes[0] ^= pBytes[1];
		return nChar;
	}

	bool open_read(HANDLE hFile, HANDLE hFileMap);
	bool open_write(HANDLE hFile);

	HANDLE		m_hFile;
	HANDLE		m_hMapping;
	wchar_t*	m_pBuffer;
	wchar_t*	m_pCurr;
	wchar_t*	m_pEnd;
};

class IUnicodeFileParse
{
public:
	enum { UTF16LE = 1, UTF16BE = 2 }; // Encoding flag names reconstructed.

	virtual bool	Import(const wchar_t* wszFileName, uint32 nFlags = 0) = 0;
	virtual bool	Export(const wchar_t* wszFileName, uint32 nFlags = 0) = 0;
	virtual void	Clear() = 0;
	virtual bool	IsEmpty() = 0;
	virtual bool	ReadString(const wchar_t* wszSection, const wchar_t* wszName, std::wstring& sValue) = 0;
	virtual bool	ReadString(const char* szSection, const char* szName, std::string& sValue) = 0;
	virtual bool	ReadString(const wchar_t* wszSection, const wchar_t* wszName, wchar_t* wszValue, uint32 nValueLen) = 0;
	virtual bool	ReadString(const char* szSection, const char* szName, char* szValue, uint32 nValueLen) = 0;
	virtual bool	WriteString(const wchar_t* wszSection, const wchar_t* wszName, const wchar_t* wszValue) = 0;
	virtual bool	WriteString(const char* szSection, const char* szName, const char* szValue) = 0;
	virtual int32	ReadInteger(const wchar_t* wszSection, const wchar_t* wszName) = 0;
	virtual int32	ReadInteger(const char* szSection, const char* szName) = 0;
	virtual bool	WriteInteger(const wchar_t* wszSection, const wchar_t* wszName, int32 nValue) = 0;
	virtual bool	WriteInteger(const char* szSection, const char* szName, int32 nValue) = 0;
	virtual float	ReadFloat(const wchar_t* wszSection, const wchar_t* wszName) = 0;
	virtual float	ReadFloat(const char* szSection, const char* szName) = 0;
	virtual bool	WriteFloat(const wchar_t* wszSection, const wchar_t* wszName, float fValue) = 0;
	virtual bool	WriteFloat(const char* szSection, const char* szName, float fValue) = 0;
	virtual bool	ReadBoolean(const wchar_t* wszSection, const wchar_t* wszName) = 0;
	virtual bool	ReadBoolean(const char* szSection, const char* szName) = 0;
	virtual bool	WriteBoolean(const wchar_t* wszSection, const wchar_t* wszName, bool bValue) = 0;
	virtual bool	WriteBoolean(const char* szSection, const char* szName, bool bValue) = 0;
	virtual bool	IsSection(const wchar_t* wszSection, bool bPrefix = false) = 0;
	virtual bool	IsSection(const char* szSection, bool bPrefix = false) = 0;
	virtual bool	IsKey(const wchar_t* wszSection, const wchar_t* wszName) = 0;
	virtual bool	IsKey(const char* szSection, const char* szName) = 0;
	virtual bool	DeleteKey(const char* szSection, const char* szName) = 0;
	virtual bool	DeleteKey(const wchar_t* wszSection, const wchar_t* wszName) = 0;
	virtual bool	DeleteSection(const char* szSection) = 0;
	virtual bool	DeleteSection(const wchar_t* wszSection) = 0;

	bool CreateDirectoryTree(const wchar_t* szPath);
};

// Internal type and member names in this class are reconstructed.
class CUnicodeFileParse_ReadWrite : public IUnicodeFileParse
{
public:
	virtual bool	Import(const wchar_t* wszFileName, uint32 nFlags = 0);
	virtual bool	Export(const wchar_t* wszFileName, uint32 nFlags = 0);
	virtual void	Clear() { m_Sections.resize(0); }
	virtual bool	IsEmpty() { return m_Sections.empty(); }
	virtual bool	ReadString(const wchar_t* wszSection, const wchar_t* wszName, std::wstring& sValue);
	virtual bool	ReadString(const char* szSection, const char* szName, std::string& sValue);
	virtual bool	ReadString(const wchar_t* wszSection, const wchar_t* wszName, wchar_t* wszValue, uint32 nValueLen);
	virtual bool	ReadString(const char* szSection, const char* szName, char* szValue, uint32 nValueLen);
	virtual bool	WriteString(const wchar_t* wszSection, const wchar_t* wszName, const wchar_t* wszValue);
	virtual bool	WriteString(const char* szSection, const char* szName, const char* szValue);
	virtual int32	ReadInteger(const wchar_t* wszSection, const wchar_t* wszName);
	virtual int32	ReadInteger(const char* szSection, const char* szName);
	virtual bool	WriteInteger(const wchar_t* wszSection, const wchar_t* wszName, int32 nValue);
	virtual bool	WriteInteger(const char* szSection, const char* szName, int32 nValue);
	virtual float	ReadFloat(const wchar_t* wszSection, const wchar_t* wszName);
	virtual float	ReadFloat(const char* szSection, const char* szName);
	virtual bool	WriteFloat(const wchar_t* wszSection, const wchar_t* wszName, float fValue);
	virtual bool	WriteFloat(const char* szSection, const char* szName, float fValue);
	virtual bool	ReadBoolean(const wchar_t* wszSection, const wchar_t* wszName);
	virtual bool	ReadBoolean(const char* szSection, const char* szName);
	virtual bool	WriteBoolean(const wchar_t* wszSection, const wchar_t* wszName, bool bValue);
	virtual bool	WriteBoolean(const char* szSection, const char* szName, bool bValue);
	virtual bool	IsSection(const wchar_t* wszSection, bool bPrefix = false);
	virtual bool	IsSection(const char* szSection, bool bPrefix = false);
	virtual bool	IsKey(const wchar_t* wszSection, const wchar_t* wszName);
	virtual bool	IsKey(const char* szSection, const char* szName);
	virtual bool	DeleteKey(const char* szSection, const char* szName);
	virtual bool	DeleteKey(const wchar_t* wszSection, const wchar_t* wszName);
	virtual bool	DeleteSection(const char* szSection);
	virtual bool	DeleteSection(const wchar_t* wszSection);

	bool operator==(const CUnicodeFileParse_ReadWrite& Other) const;

public:
	struct SKey
	{
		SKey(const wchar_t* wszName, const wchar_t* wszValue);
		bool operator==(const wchar_t* wszName) const { return LTStrIEquals(m_sName.c_str(), wszName); }

		std::wstring m_sName;
		std::wstring m_sValue;
	};
	typedef std::vector<SKey> TKeyList;

	struct SSection
	{
		SSection() {}
		SSection(const wchar_t* wszName) : m_sName(wszName) {}
		bool operator==(const wchar_t* wszName) const { return LTStrIEquals(m_sName.c_str(), wszName); }

		bool ReadString(const wchar_t* wszName, std::wstring& sValue) const;
		void WriteString(const wchar_t* wszName, const wchar_t* wszValue);
		bool DeleteKey(const wchar_t* wszName);

		std::wstring m_sName;
		TKeyList m_Keys;
	};
	typedef std::vector<SSection> TSectionList;

	bool Parse(CUnicodeFileIO_UTF16LE Stream);
	bool Parse(CUnicodeFileIO_UTF16BE Stream);
	bool Write(CUnicodeFileIO_UTF16LE Stream);
	bool Write(CUnicodeFileIO_UTF16BE Stream);

	TSectionList m_Sections;
};

// Reads a whole file at once, the strings stay in its buffer
class CUnicodeFileParse_ReadOnly
{
public:
	CUnicodeFileParse_ReadOnly() : m_pBuffer(NULL)	{}

#line 299
	virtual bool	Import(const wchar_t* wszFileName, uint32 nFlags = 0);
	virtual bool	Export(const wchar_t* wszFileName, uint32 nFlags = 0)	{ LTERROR("Export Not Supported by Read Only Parser"); return false; }
	virtual void	Clear()		{ m_Sections.resize(0); }
	virtual bool	IsEmpty()	{ return m_Sections.empty(); }



	virtual bool	ReadString(const wchar_t* wszSection, const wchar_t* wszName, std::wstring& sValue);
	virtual bool	ReadString(const char* szSection, const char* szName, std::string& sValue);
	virtual bool	ReadString(const wchar_t* wszSection, const wchar_t* wszName, wchar_t* wszValue, uint32 nValueLen);
	virtual bool	ReadString(const char* szSection, const char* szName, char* szValue, uint32 nValueLen);

	virtual bool	WriteString(const wchar_t* wszSection, const wchar_t* wszName, const wchar_t* wszValue)	{ LTERROR("WriteString Not Supported by Read Only Parser"); return false; }
	virtual bool	WriteString(const char* szSection, const char* szName, const char* szValue)	{ LTERROR("WriteString Not Supported by Read Only Parser"); return false; }

	virtual int32	ReadInteger(const wchar_t* wszSection, const wchar_t* wszName);
	virtual int32	ReadInteger(const char* szSection, const char* szName);
	virtual bool	WriteInteger(const wchar_t* wszSection, const wchar_t* wszName, int32 nValue)	{ LTERROR("WriteInteger Not Supported by Read Only Parser"); return false; }
	virtual bool	WriteInteger(const char* szSection, const char* szName, int32 nValue)	{ LTERROR("WriteInteger Not Supported by Read Only Parser"); return false; }

	virtual float	ReadFloat(const wchar_t* wszSection, const wchar_t* wszName);
	virtual float	ReadFloat(const char* szSection, const char* szName);
	virtual bool	WriteFloat(const wchar_t* wszSection, const wchar_t* wszName, float fValue)	{ LTERROR("WriteFloat Not Supported by Read Only Parser"); return false; }
	virtual bool	WriteFloat(const char* szSection, const char* szName, float fValue)	{ LTERROR("WriteFloat Not Supported by Read Only Parser"); return false; }

	virtual bool	ReadBoolean(const wchar_t* wszSection, const wchar_t* wszName);
	virtual bool	ReadBoolean(const char* szSection, const char* szName);
	virtual bool	WriteBoolean(const wchar_t* wszSection, const wchar_t* wszName, bool bValue)	{ LTERROR("WriteBoolean Not Supported by Read Only Parser"); return false; }
	virtual bool	WriteBoolean(const char* szSection, const char* szName, bool bValue)	{ LTERROR("WriteBoolean Not Supported by Read Only Parser"); return false; }

	virtual bool	IsSection(const wchar_t* wszSection, bool bPrefix = false);
	virtual bool	IsSection(const char* szSection, bool bPrefix = false);

	virtual bool	IsKey(const wchar_t* wszSection, const wchar_t* wszName);
	virtual bool	IsKey(const char* szSection, const char* szName);

	virtual bool	DeleteKey(const wchar_t* wszSection, const wchar_t* wszName)	{ LTERROR("DeleteKey Not Supported by Read Only Parser"); return false; }
	virtual bool	DeleteKey(const char* szSection, const char* szName)	{ LTERROR("DeleteKey Not Supported by Read Only Parser"); return false; }

	virtual bool	DeleteSection(const wchar_t* wszSection)	{ LTERROR("DeleteSection Not Supported by Read Only Parser"); return false; }
	virtual bool	DeleteSection(const char* szSection)	{ LTERROR("DeleteSection Not Supported by Read Only Parser"); return false; }

	virtual ~CUnicodeFileParse_ReadOnly();

public:
	struct SKey
	{
		bool operator==(const wchar_t* wszName) const	{ return LTStrIEquals(m_wszName, wszName); }

		//(the names of the getters are ours; the code of CAssetSourceConfig::Load in the AssetView.exe of 2007 shows that there were some)
		const wchar_t*	GetName() const		{ return m_wszName; }
		const wchar_t*	GetValue() const	{ return m_wszValue; }

		const wchar_t*	m_wszName;
		const wchar_t*	m_wszValue;
	};
	typedef std::vector<SKey> TKeyList;

	struct SSection
	{
		SSection()	{}
		SSection(const wchar_t* wszName) : m_wszName(wszName)	{}

		bool operator==(const wchar_t* wszName) const	{ return LTStrIEquals(m_wszName, wszName); }

		bool ReadString(const wchar_t* wszName, std::wstring& sValue) const
		{
			TKeyList::const_iterator itKey = std::find(m_Keys.begin(), m_Keys.end(), wszName);
			if(itKey == m_Keys.end())
				return false;
			sValue = itKey->GetValue();
			return true;
		}

		const wchar_t*	GetName() const		{ return m_wszName; }

		const wchar_t*	m_wszName;
		TKeyList		m_Keys;
	};
	typedef std::vector<SSection> TSectionList;

	const TSectionList& GetSections() const	{ return m_Sections; }
	TSectionList& GetSections()	{ return m_Sections; }

private:
	bool	Parse(CUnicodeFileIO_UTF16LE Stream);

	wchar_t*		m_pBuffer;
	TSectionList	m_Sections;
};

#endif
