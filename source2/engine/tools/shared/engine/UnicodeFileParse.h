// Files with sections and keys, like .ini files, but in Unicode. (File and class names, the names of the functions, the parameters
// in the asserts and the numbers of their lines are the authors' own. The file was longer: a parser that writes stood before this one.)
#ifndef __UNICODEFILEPARSE_H__
#define __UNICODEFILEPARSE_H__

#include <string>
#include <vector>
#include <algorithm>

// A Unicode text in the memory or in a mapped file
class CUnicodeStream
{
public:
	// The buffer starts with the byte order mark and stays with the caller
	CUnicodeStream(wchar_t* pBuffer, uint32 nSize);
	~CUnicodeStream();

	wchar_t		GetChar()			{ return (m_pCurr == m_pEnd) ? (wchar_t)WEOF : *m_pCurr++; }
	void		UngetChar()			{ m_pCurr--; }
	wchar_t*	GetPosition()		{ return m_pCurr; }

private:
	HANDLE		m_hFile;
	HANDLE		m_hMapping;
	wchar_t*	m_pBuffer;
	wchar_t*	m_pCurr;
	wchar_t*	m_pEnd;
};

// Reads a whole file at once, the strings stay in its buffer
class CUnicodeFileParse_ReadOnly
{
public:
	CUnicodeFileParse_ReadOnly() : m_pBuffer(NULL)	{}

#line 299
	virtual bool	Import(const char* szFileName, uint32 nFlags = 0);
	virtual bool	Export(const char* szFileName, uint32 nFlags = 0)	{ LTERROR("Export Not Supported by Read Only Parser"); return false; }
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

private:
	struct SKey
	{
		bool operator==(const wchar_t* wszName) const	{ return LTStrIEquals(m_wszName, wszName); }

		// Our names: getters, as in the parser of 1.08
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

		const wchar_t*	m_wszName;
		TKeyList		m_Keys;
	};
	typedef std::vector<SSection> TSectionList;

	bool	Parse(CUnicodeStream Stream);

	wchar_t*		m_pBuffer;
	TSectionList	m_Sections;
};

#endif
