#include <afxwin.h>
#include "ltbasedefs.h"
#include "ltassert.h"
#include "UnicodeFileParse.h"
#include "sys/win/mpstrconv.h"

CUnicodeFileParse_ReadOnly::~CUnicodeFileParse_ReadOnly()
{
	if(m_pBuffer)
	{
		delete [] m_pBuffer;
		m_pBuffer = NULL;
	}
}


#line 75
bool CUnicodeFileParse_ReadOnly::Import(const wchar_t* wszFileName, uint32 nFlags)
{
	HANDLE hFile = CreateFileW(wszFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return false;

	DWORD nSize = GetFileSize(hFile, NULL);
	m_pBuffer = (wchar_t*)new uint8[nSize + sizeof(wchar_t)];
	if(!m_pBuffer)
	{
		CloseHandle(hFile);
		return false;
	}

	DWORD nRead;
	ReadFile(hFile, m_pBuffer, nSize, &nRead, NULL);

	bool bResult = false;
	switch(*m_pBuffer)
	{
	case 0xFEFF:
		{
			CUnicodeFileIO_UTF16LE Stream(m_pBuffer, nRead);
			bResult = Parse(Stream);
		}
		break;

	case 0xFFFE:
#line 105
		LTERROR("Big Endian files cannot be read by the ReadOnly parser.");
	default:
		SetLastError(ERROR_INVALID_DATA);
		delete [] m_pBuffer;
		m_pBuffer = NULL;
		break;
	}

	CloseHandle(hFile);
	return bResult;
}

bool CUnicodeFileParse_ReadOnly::Parse(CUnicodeFileIO_UTF16LE Stream)
{
	while(true)
	{
		// find the end of the line
		wchar_t* pLine = Stream.GetPosition();
		uint32 nLen = 0;
		bool bEnd = false;
		while(!bEnd)
		{
			wint_t nChar = Stream.GetChar();
			switch(nChar)
			{
			case '\r':
				if(Stream.GetChar() != '\n')
					Stream.UngetChar();
				bEnd = true;
				break;
			case '\n':
				bEnd = true;
				break;
			case WEOF:
				if(!nLen)
					return true;
				bEnd = true;
				break;
			default:
				nLen++;
				break;
			}
		}
		pLine[nLen] = 0;

		switch(*pLine)
		{
		case 0:
		case ';':
			break;

		case '[':
			{
				pLine[nLen - 1] = 0;

				m_Sections.push_back(SSection(pLine + 1));
			}
			break;

		default:
			{
				wchar_t* pValue = wcschr(pLine, '=');
				if(pValue)
				{
					*pValue = 0;

					SKey Key;
					Key.m_wszName = pLine;
					Key.m_wszValue = pValue + 1;
					m_Sections[m_Sections.size() - 1].m_Keys.push_back(Key);
				}
			}
			break;
		}
	}
}

#line 165
bool CUnicodeFileParse_ReadOnly::ReadString(const wchar_t* wszSection, const wchar_t* wszName, std::wstring& sValue)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadOnly::ReadString");
	LTASSERT(wszName, "CUnicodeFileParse_ReadOnly::ReadString");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), wszSection);
	if(itSection == m_Sections.end())
		return false;
	return itSection->ReadString(wszName, sValue);
}

#line 178
bool CUnicodeFileParse_ReadOnly::ReadString(const char* szSection, const char* szName, std::string& sValue)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadOnly::ReadString");
	LTASSERT(szName, "CUnicodeFileParse_ReadOnly::ReadString");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), (const wchar_t*)MPA2W(szSection));
	if(itSection == m_Sections.end())
		return false;

	std::wstring sWideValue;
	if(!itSection->ReadString(MPA2W(szName), sWideValue))
		return false;
	const wchar_t* wszValue = sWideValue.c_str();
	sValue = MPW2A(wszValue);
	return true;
}

#line 197
bool CUnicodeFileParse_ReadOnly::ReadString(const wchar_t* wszSection, const wchar_t* wszName, wchar_t* wszValue, uint32 nValueLen)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadOnly::ReadString");
	LTASSERT(wszName, "CUnicodeFileParse_ReadOnly::ReadString");
	LTASSERT(wszValue, "CUnicodeFileParse_ReadOnly::ReadString");

	std::wstring sValue;
	if(!ReadString(wszSection, wszName, sValue))
		return false;
	LTStrCpy(wszValue, sValue.c_str(), nValueLen);
	return true;
}

#line 213
bool CUnicodeFileParse_ReadOnly::ReadString(const char* szSection, const char* szName, char* szValue, uint32 nValueLen)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadOnly::ReadString");
	LTASSERT(szName, "CUnicodeFileParse_ReadOnly::ReadString");
	LTASSERT(szValue, "CUnicodeFileParse_ReadOnly::ReadString");

	std::string sValue;
	if(!ReadString(szSection, szName, sValue))
		return false;
	LTStrCpy(szValue, sValue.c_str(), nValueLen);
	return true;
}

#line 229
int32 CUnicodeFileParse_ReadOnly::ReadInteger(const wchar_t* wszSection, const wchar_t* wszName)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadOnly::ReadInteger");
	LTASSERT(wszName, "CUnicodeFileParse_ReadOnly::ReadInteger");

	std::wstring sValue;
	if(!ReadString(wszSection, wszName, sValue))
		return 0;
	return _wtoi(sValue.c_str());
}

#line 242
int32 CUnicodeFileParse_ReadOnly::ReadInteger(const char* szSection, const char* szName)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadOnly::ReadInteger");
	LTASSERT(szName, "CUnicodeFileParse_ReadOnly::ReadInteger");

	std::string sValue;
	if(!ReadString(szSection, szName, sValue))
		return 0;
	return atoi(sValue.c_str());
}

#line 255
float CUnicodeFileParse_ReadOnly::ReadFloat(const wchar_t* wszSection, const wchar_t* wszName)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadOnly::ReadFloat");
	LTASSERT(wszName, "CUnicodeFileParse_ReadOnly::ReadFloat");

	std::wstring sValue;
	if(!ReadString(wszSection, wszName, sValue))
		return 0.0f;
	return (float)_wtof(sValue.c_str());
}

#line 268
float CUnicodeFileParse_ReadOnly::ReadFloat(const char* szSection, const char* szName)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadOnly::ReadFloat");
	LTASSERT(szName, "CUnicodeFileParse_ReadOnly::ReadFloat");

	std::string sValue;
	if(!ReadString(szSection, szName, sValue))
		return 0.0f;
	return (float)atof(sValue.c_str());
}

#line 281
bool CUnicodeFileParse_ReadOnly::ReadBoolean(const wchar_t* wszSection, const wchar_t* wszName)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadOnly::ReadBoolean");
	LTASSERT(wszName, "CUnicodeFileParse_ReadOnly::ReadBoolean");

	std::wstring sValue;
	if(!ReadString(wszSection, wszName, sValue))
		return false;
	return LTStrIEquals(sValue.c_str(), L"True");
}

#line 294
bool CUnicodeFileParse_ReadOnly::ReadBoolean(const char* szSection, const char* szName)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadOnly::ReadBoolean");
	LTASSERT(szName, "CUnicodeFileParse_ReadOnly::ReadBoolean");

	std::string sValue;
	if(!ReadString(szSection, szName, sValue))
		return false;
	return LTStrIEquals(sValue.c_str(), "True");
}

#line 309
bool CUnicodeFileParse_ReadOnly::IsSection(const wchar_t* wszSection, bool bPrefix)
{
	if(!bPrefix)
	{
		TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), wszSection);
		if(itSection != m_Sections.end())
			return true;
	}
	else
	{
		for(uint32 nSection = 0; nSection < m_Sections.size(); nSection++)
		{
			if(LTSubStrIEquals(m_Sections[nSection].m_wszName, wszSection, LTStrLen(wszSection)))
				return true;
		}
	}
	return false;
}

#line 327
bool CUnicodeFileParse_ReadOnly::IsSection(const char* szSection, bool bPrefix)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadOnly::IsSection");
	return IsSection(MPA2W(szSection));
}

#line 335
bool CUnicodeFileParse_ReadOnly::IsKey(const wchar_t* wszSection, const wchar_t* wszName)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadOnly::IsKey");
	LTASSERT(wszName, "CUnicodeFileParse_ReadOnly::IsKey");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), wszSection);
	if(itSection == m_Sections.end())
		return false;
	TKeyList::iterator itKey = std::find(itSection->m_Keys.begin(), itSection->m_Keys.end(), wszName);
	return (itKey == itSection->m_Keys.end()) ? false : true;
}

bool CUnicodeFileParse_ReadOnly::IsKey(const char* szSection, const char* szName)
{
	return IsKey(MPA2W(szSection), MPA2W(szName));
}
