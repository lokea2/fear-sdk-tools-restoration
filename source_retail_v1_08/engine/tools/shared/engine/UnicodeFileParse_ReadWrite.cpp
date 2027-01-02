#include <afxwin.h>
#include "ltbasedefs.h"
#include "ltassert.h"
#include "UnicodeFileParse.h"
#include "sys/win/mpstrconv.h"

CUnicodeFileParse_ReadWrite::SKey::SKey(const wchar_t* wszName, const wchar_t* wszValue)
{
	if(wszName)
		m_sName = wszName;
	if(wszValue)
		m_sValue = wszValue;
}

bool IUnicodeFileParse::CreateDirectoryTree(const wchar_t* szPath)
{
#line 93
	LTASSERT(szPath, "IUnicodeFileParse::CreateDirectoryTree");
	if(!szPath || !*szPath)
		return false;

	wchar_t szDrive[_MAX_DRIVE], szDir[_MAX_DIR], szDirectory[_MAX_PATH];
	_wsplitpath(szPath, szDrive, szDir, NULL, NULL);
	_wmakepath(szDirectory, szDrive, szDir, NULL, NULL);
	if(szDirectory[wcslen(szDirectory) - 1] == L'\\' ||
		szDirectory[wcslen(szDirectory) - 1] == L'/')
		szDirectory[wcslen(szDirectory) - 1] = 0;

	DWORD nAttributes = GetFileAttributesW(szDirectory);
	if(nAttributes != INVALID_FILE_ATTRIBUTES && (nAttributes & FILE_ATTRIBUTE_DIRECTORY))
		return true;
	if(!CreateDirectoryTree(szDirectory))
		return false;
	return CreateDirectoryW(szDirectory, NULL) == TRUE;
}

bool CUnicodeFileParse_ReadWrite::Import(const wchar_t* wszFileName, uint32 nFlags)
{
	HANDLE hFile = CreateFileW(wszFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return false;

	HANDLE hFileMap = CreateFileMappingW(hFile, NULL, PAGE_READONLY, 0, 0, NULL);
	if(hFileMap == INVALID_HANDLE_VALUE)
	{
		CloseHandle(hFile);
		return false;
	}

	const wchar_t* pBOM = (const wchar_t*)MapViewOfFile(hFileMap, FILE_MAP_READ, 0, 0, sizeof(wchar_t));
	if(!pBOM)
	{
		CloseHandle(hFileMap);
		CloseHandle(hFile);
		return false;
	}

	bool bResult;
	switch(*pBOM)
	{
	case 0xFEFF:
		{
			CUnicodeFileIO_UTF16LE Stream(true, hFile, hFileMap);
			bResult = Parse(Stream);
		}
		break;
	case 0xFFFE:
		{
			CUnicodeFileIO_UTF16BE Stream(true, hFile, hFileMap);
			bResult = Parse(Stream);
		}
		break;
	default:
		SetLastError(ERROR_INVALID_DATA);
		bResult = false;
		break;
	}
	UnmapViewOfFile(pBOM);
	CloseHandle(hFileMap);
	CloseHandle(hFile);
	return bResult;
}

bool CUnicodeFileParse_ReadWrite::Export(const wchar_t* wszFileName, uint32 nFlags)
{
	if(!IUnicodeFileParse::CreateDirectoryTree(wszFileName))
		return false;

	HANDLE hFile = CreateFileW(wszFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return false;

	// The original ignores the return value from Write.
	switch(nFlags & 3)
	{
	case IUnicodeFileParse::UTF16LE:
		{
			CUnicodeFileIO_UTF16LE Stream(false, hFile, NULL);
			Write(Stream);
		}
		break;
	case IUnicodeFileParse::UTF16BE:
		{
			CUnicodeFileIO_UTF16BE Stream(false, hFile, NULL);
			Write(Stream);
		}
		break;
	default:
		CloseHandle(hFile);
		return false;
	}
	CloseHandle(hFile);
	return true;
}

bool CUnicodeFileParse_ReadWrite::IsKey(const char* szSection, const char* szName)
{
	return IsKey(MPA2W(szSection), MPA2W(szName));
}

bool CUnicodeFileParse_ReadWrite::SSection::ReadString(const wchar_t* wszName, std::wstring& sValue) const
{
	TKeyList::const_iterator itKey = std::find(m_Keys.begin(), m_Keys.end(), wszName);
	if(itKey == m_Keys.end())
		return false;
	sValue = itKey->m_sValue.c_str();
	return true;
}

void CUnicodeFileParse_ReadWrite::SSection::WriteString(const wchar_t* wszName, const wchar_t* wszValue)
{
	TKeyList::iterator itKey = std::find(m_Keys.begin(), m_Keys.end(), wszName);
	if(itKey != m_Keys.end())
		*itKey = SKey(wszName, wszValue);
	else
		m_Keys.push_back(SKey(wszName, wszValue));
}

bool CUnicodeFileParse_ReadWrite::SSection::DeleteKey(const wchar_t* wszName)
{
	TKeyList::iterator itKey = std::find(m_Keys.begin(), m_Keys.end(), wszName);
	if(itKey == m_Keys.end())
		return false;
	m_Keys.erase(itKey);
	return true;
}

bool CUnicodeFileParse_ReadWrite::WriteString(const wchar_t* wszSection, const wchar_t* wszName, const wchar_t* wszValue)
{
#line 445
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::WriteString");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::WriteString");
	LTASSERT(wszValue, "CUnicodeFileParse_ReadWrite::WriteString");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), wszSection);
	if(itSection == m_Sections.end())
		itSection = m_Sections.insert(m_Sections.end(), SSection(wszSection));
	itSection->WriteString(wszName, wszValue);
	return true;
}

bool CUnicodeFileParse_ReadWrite::WriteString(const char* szSection, const char* szName, const char* szValue)
{
#line 464
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::WriteString");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::WriteString");
	LTASSERT(szValue, "CUnicodeFileParse_ReadWrite::WriteString");

	MPA2W wszSection(szSection);
	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), (const wchar_t*)wszSection);
	if(itSection == m_Sections.end())
		itSection = m_Sections.insert(m_Sections.end(), SSection(wszSection));
	itSection->WriteString(MPA2W(szName), MPA2W(szValue));
	return true;
}

bool CUnicodeFileParse_ReadWrite::DeleteKey(const char* szSection, const char* szName)
{
#line 663
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::DeleteKey");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::DeleteKey");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), (const wchar_t*)MPA2W(szSection));
	if(itSection == m_Sections.end())
		return false;
	return itSection->DeleteKey(MPA2W(szName));
}

bool CUnicodeFileParse_ReadWrite::DeleteKey(const wchar_t* wszSection, const wchar_t* wszName)
{
#line 676
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::DeleteKey");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::DeleteKey");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), wszSection);
	if(itSection == m_Sections.end())
		return false;
	return itSection->DeleteKey(wszName);
}

bool CUnicodeFileParse_ReadWrite::DeleteSection(const char* szSection)
{
#line 689
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::DeleteSection");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), (const wchar_t*)MPA2W(szSection));
	if(itSection == m_Sections.end())
		return false;
	m_Sections.erase(itSection);
	return true;
}

bool CUnicodeFileParse_ReadWrite::DeleteSection(const wchar_t* wszSection)
{
#line 703
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::DeleteSection");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), wszSection);
	if(itSection == m_Sections.end())
		return false;
	m_Sections.erase(itSection);
	return true;
}

bool CUnicodeFileParse_ReadWrite::operator==(const CUnicodeFileParse_ReadWrite& Other) const
{
	if(m_Sections.size() != Other.m_Sections.size())
		return false;
	for(uint32 nSection = 0; nSection < m_Sections.size(); nSection++)
	{
		TSectionList::const_iterator itSection = std::find(Other.m_Sections.begin(), Other.m_Sections.end(),
			m_Sections[nSection].m_sName.c_str());
		if(itSection == Other.m_Sections.end())
			return false;
		if(m_Sections[nSection].m_Keys.size() != itSection->m_Keys.size())
			return false;
		for(uint32 nKey = 0; nKey < m_Sections[nSection].m_Keys.size(); nKey++)
		{
			TKeyList::const_iterator itKey;
			itKey = std::find(itSection->m_Keys.begin(), itSection->m_Keys.end(),
				m_Sections[nSection].m_Keys[nKey].m_sName.c_str());
			if(itKey == itSection->m_Keys.end())
				return false;
			if(!LTStrIEquals(m_Sections[nSection].m_Keys[nKey].m_sValue.c_str(), itKey->m_sValue.c_str()))
				return false;
		}
	}
	return true;
}

bool CUnicodeFileParse_ReadWrite::Write(CUnicodeFileIO_UTF16LE Stream)
{
	for(uint32 nSection = 0; nSection < m_Sections.size(); nSection++)
	{
		if(!Stream.WriteChar(L'['))
			return false;
		if(!Stream.WriteString(m_Sections[nSection].m_sName.c_str()))
			return false;
		if(!Stream.WriteString(L"]\r\n"))
			return false;

		const TKeyList& Keys = m_Sections[nSection].m_Keys;
		for(uint32 nKey = 0; nKey < Keys.size(); nKey++)
		{
			if(!Stream.WriteString(Keys[nKey].m_sName.c_str()))
				return false;
			if(!Stream.WriteChar(L'='))
				return false;
			if(!Stream.WriteString(Keys[nKey].m_sValue.c_str()))
				return false;
			if(!Stream.WriteString(L"\r\n"))
				return false;
		}
		if(!Stream.WriteString(L"\r\n"))
			return false;
	}
	return true;
}

bool CUnicodeFileParse_ReadWrite::Parse(CUnicodeFileIO_UTF16LE Stream)
{
	std::wstring sSection, sLine, sName, sValue;
	while(Stream.ReadLine(sLine))
	{
		std::wstring::size_type nOpen = sLine.find_first_of(L'[');
		std::wstring::size_type nClose = sLine.find_first_of(L']');
		std::wstring::size_type nEquals = sLine.find_first_of(L'=');

		if(*sLine.c_str() == 0 || *sLine.c_str() == L';')
			continue;

		if(*sLine.c_str() == L'[' && nClose != std::wstring::npos && nClose > nOpen)
		{
			sSection.assign(sLine.begin() + nOpen + 1, sLine.begin() + nClose);
			m_Sections.push_back(SSection(sSection.c_str()));
		}
		else if(nEquals != std::wstring::npos && m_Sections.size())
		{
			sName.replace(sName.begin(), sName.end(), sLine.begin(), sLine.begin() + nEquals);
			sValue.replace(sValue.begin(), sValue.end(), sLine.begin() + nEquals + 1, sLine.end());
			m_Sections[m_Sections.size() - 1].m_Keys.push_back(SKey(sName.c_str(), sValue.c_str()));
		}
	}
	return true;
}

bool CUnicodeFileParse_ReadWrite::Write(CUnicodeFileIO_UTF16BE Stream)
{
	for(uint32 nSection = 0; nSection < m_Sections.size(); nSection++)
	{
		if(!Stream.WriteChar(L'['))
			return false;
		if(!Stream.WriteString(m_Sections[nSection].m_sName.c_str()))
			return false;
		if(!Stream.WriteString(L"]\r\n"))
			return false;

		const TKeyList& Keys = m_Sections[nSection].m_Keys;
		for(uint32 nKey = 0; nKey < Keys.size(); nKey++)
		{
			if(!Stream.WriteString(Keys[nKey].m_sName.c_str()))
				return false;
			if(!Stream.WriteChar(L'='))
				return false;
			if(!Stream.WriteString(Keys[nKey].m_sValue.c_str()))
				return false;
			if(!Stream.WriteString(L"\r\n"))
				return false;
		}
		if(!Stream.WriteString(L"\r\n"))
			return false;
	}
	return true;
}

bool CUnicodeFileParse_ReadWrite::Parse(CUnicodeFileIO_UTF16BE Stream)
{
	std::wstring sSection, sLine, sName, sValue;
	while(Stream.ReadLine(sLine))
	{
		std::wstring::size_type nOpen = sLine.find_first_of(L'[');
		std::wstring::size_type nClose = sLine.find_first_of(L']');
		std::wstring::size_type nEquals = sLine.find_first_of(L'=');

		if(*sLine.c_str() == 0 || *sLine.c_str() == L';')
			continue;

		if(*sLine.c_str() == L'[' && nClose != std::wstring::npos && nClose > nOpen)
		{
			sSection.assign(sLine.begin() + nOpen + 1, sLine.begin() + nClose);
			m_Sections.push_back(SSection(sSection.c_str()));
		}
		else if(nEquals != std::wstring::npos && m_Sections.size())
		{
			sName.replace(sName.begin(), sName.end(), sLine.begin(), sLine.begin() + nEquals);
			sValue.replace(sValue.begin(), sValue.end(), sLine.begin() + nEquals + 1, sLine.end());
			m_Sections[m_Sections.size() - 1].m_Keys.push_back(SKey(sName.c_str(), sValue.c_str()));
		}
	}
	return true;
}

#line 379
bool CUnicodeFileParse_ReadWrite::ReadString(const wchar_t* wszSection, const wchar_t* wszName, std::wstring& sValue)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::ReadString");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::ReadString");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), wszSection);
	if(itSection == m_Sections.end())
		return false;
	return itSection->ReadString(wszName, sValue);
}

#line 392
bool CUnicodeFileParse_ReadWrite::ReadString(const char* szSection, const char* szName, std::string& sValue)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::ReadString");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::ReadString");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), (const wchar_t*)MPA2W(szSection));
	if(itSection == m_Sections.end())
		return false;

	std::wstring sWideValue;
	bool bFailed = itSection->ReadString(MPA2W(szName), sWideValue) == false;
	if(bFailed)
		return false;
	sValue = (const char*)MPW2A(sWideValue.c_str());
	return true;
}

#line 411
bool CUnicodeFileParse_ReadWrite::ReadString(const wchar_t* wszSection, const wchar_t* wszName, wchar_t* wszValue, uint32 nValueLen)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::ReadString");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::ReadString");
	LTASSERT(wszValue, "CUnicodeFileParse_ReadWrite::ReadString");

	std::wstring sValue;
	if(!ReadString(wszSection, wszName, sValue))
		return false;
	LTStrCpy(wszValue, sValue.c_str(), nValueLen);
	return true;
}

#line 427
bool CUnicodeFileParse_ReadWrite::ReadString(const char* szSection, const char* szName, char* szValue, uint32 nValueLen)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::ReadString");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::ReadString");
	LTASSERT(szValue, "CUnicodeFileParse_ReadWrite::ReadString");

	std::string sValue;
	if(!ReadString(szSection, szName, sValue))
		return false;
	LTStrCpy(szValue, sValue.c_str(), nValueLen);
	return true;
}

#line 483
int32 CUnicodeFileParse_ReadWrite::ReadInteger(const wchar_t* wszSection, const wchar_t* wszName)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::ReadInteger");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::ReadInteger");

	std::wstring sValue;
	if(!ReadString(wszSection, wszName, sValue))
		return 0;
	return _wtoi(sValue.c_str());
}

#line 496
int32 CUnicodeFileParse_ReadWrite::ReadInteger(const char* szSection, const char* szName)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::ReadInteger");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::ReadInteger");

	std::string sValue;
	if(!ReadString(szSection, szName, sValue))
		return 0;
	return atoi(sValue.c_str());
}

#line 533
float CUnicodeFileParse_ReadWrite::ReadFloat(const wchar_t* wszSection, const wchar_t* wszName)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::ReadFloat");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::ReadFloat");

	std::wstring sValue;
	if(!ReadString(wszSection, wszName, sValue))
		return 0.0f;
	return (float)_wtof(sValue.c_str());
}

#line 546
float CUnicodeFileParse_ReadWrite::ReadFloat(const char* szSection, const char* szName)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::ReadFloat");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::ReadFloat");

	std::string sValue;
	if(!ReadString(szSection, szName, sValue))
		return 0.0f;
	return (float)atof(sValue.c_str());
}

#line 583
bool CUnicodeFileParse_ReadWrite::ReadBoolean(const wchar_t* wszSection, const wchar_t* wszName)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::ReadBoolean");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::ReadBoolean");

	std::wstring sValue;
	if(!ReadString(wszSection, wszName, sValue))
		return false;
	return LTStrIEquals(sValue.c_str(), L"True");
}

#line 596
bool CUnicodeFileParse_ReadWrite::ReadBoolean(const char* szSection, const char* szName)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::ReadBoolean");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::ReadBoolean");

	std::string sValue;
	if(!ReadString(szSection, szName, sValue))
		return false;
	return LTStrIEquals(sValue.c_str(), "True");
}
bool CUnicodeFileParse_ReadWrite::IsSection(const wchar_t* wszSection, bool bPrefix)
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
			if(LTSubStrIEquals(m_Sections[nSection].m_sName.c_str(), wszSection, LTStrLen(wszSection)))
				return true;
		}
	}
	return false;
}

#line 653
bool CUnicodeFileParse_ReadWrite::IsSection(const char* szSection, bool bPrefix)
{
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::IsSection");
	return IsSection(MPA2W(szSection));
}

#line 715
bool CUnicodeFileParse_ReadWrite::IsKey(const wchar_t* wszSection, const wchar_t* wszName)
{
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::IsKey");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::IsKey");

	TSectionList::iterator itSection = std::find(m_Sections.begin(), m_Sections.end(), wszSection);
	if(itSection == m_Sections.end())
		return false;
	TKeyList::iterator itKey = std::find(itSection->m_Keys.begin(), itSection->m_Keys.end(), wszName);
	return (itKey == itSection->m_Keys.end()) ? false : true;
}

bool CUnicodeFileParse_ReadWrite::WriteInteger(const wchar_t* wszSection, const wchar_t* wszName, int32 nValue)
{
#line 511
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::WriteInteger");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::WriteInteger");

	wchar_t wszValue[20];
	_itow(nValue, wszValue, 10);
	return WriteString(wszSection, wszName, wszValue);
}

bool CUnicodeFileParse_ReadWrite::WriteInteger(const char* szSection, const char* szName, int32 nValue)
{
#line 523
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::WriteInteger");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::WriteInteger");

	char szValue[20];
	_itoa(nValue, szValue, 10);
	return WriteString(szSection, szName, szValue);
}

bool CUnicodeFileParse_ReadWrite::WriteFloat(const wchar_t* wszSection, const wchar_t* wszName, float fValue)
{
#line 561
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::WriteFloat");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::WriteFloat");

	wchar_t wszValue[20];
	LTSNPrintF(wszValue, LTARRAYSIZE(wszValue), L"%f", fValue);
	return WriteString(wszSection, wszName, wszValue);
}

bool CUnicodeFileParse_ReadWrite::WriteFloat(const char* szSection, const char* szName, float fValue)
{
#line 573
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::WriteFloat");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::WriteFloat");

	char szValue[20];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), "%f", fValue);
	return WriteString(szSection, szName, szValue);
}

bool CUnicodeFileParse_ReadWrite::WriteBoolean(const wchar_t* wszSection, const wchar_t* wszName, bool bValue)
{
#line 611
	LTASSERT(wszSection, "CUnicodeFileParse_ReadWrite::WriteBoolean");
	LTASSERT(wszName, "CUnicodeFileParse_ReadWrite::WriteBoolean");

	if(bValue)
		return WriteString(wszSection, wszName, L"True");
	return WriteString(wszSection, wszName, L"False");
}

bool CUnicodeFileParse_ReadWrite::WriteBoolean(const char* szSection, const char* szName, bool bValue)
{
#line 623
	LTASSERT(szSection, "CUnicodeFileParse_ReadWrite::WriteBoolean");
	LTASSERT(szName, "CUnicodeFileParse_ReadWrite::WriteBoolean");

	if(bValue)
		return WriteString(szSection, szName, "True");
	return WriteString(szSection, szName, "False");
}
