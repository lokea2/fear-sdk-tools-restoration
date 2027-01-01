// The attribute data (schema side) of the value type Enum
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditTypeEnum.h"
#include "GDBEditCategory.h"
#include "UnicodeFileParse.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditMgr.h"
#include "ValidationCore.h"
#include "resourceextensions.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditSchemaAttribDataEnum::CGDBEditSchemaAttribDataEnum(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	if (CResExtUtil::IsFileOfType(Params.m_szData, L"enum") == true)
	{
		wchar_t szDrive[_MAX_DRIVE];
		wchar_t szDirectory[1024];
		_wsplitpath(Params.m_szFileName, szDrive, szDirectory, NULL, NULL);
		wchar_t szPath[1024];
		_wmakepath(szPath, szDrive, szDirectory, NULL, NULL);
		std::wstring sPath(szPath);
		sPath += Params.m_szData;
		std::wstring sFullPath;
		const wchar_t* szFile = sPath.c_str();
		theApp.m_GDBEditMgr.ResolvePath(szFile, sFullPath);

		if (GetFileAttributes(sFullPath.c_str()) == INVALID_FILE_ATTRIBUTES)
		{
			CString sError;
			if (!Params.m_pSchema)
				sError.Format(L"Cannot locate the following enum file declared as a struct attribute '%s':\n\n%s",
					Params.m_szName, sFullPath.c_str());
			else
				sError.Format(L"Cannot locate the following enum file specified in schema '%s', attribute '%s':\n\n%s",
					Params.m_pSchema->GetName(), Params.m_szName, sFullPath.c_str());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Invalid Enum Path", MB_ICONERROR);
		}
		else if (!LoadEnumFile(sFullPath.c_str()))
		{
			switch (GetLastError())
			{
			case ERROR_INVALID_DATA:
				{
					CString sError;
					sError.Format(L"The following enum file is not in Unicode format and cannot be parsed:\n\n%s", sFullPath.c_str());
					((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Invalid Enum File Format", MB_ICONERROR);
				}
				break;
			default:
				{
					CString sError;
					sError.Format(L"An unexpected error occurred when parsing the following enum file:\n\n%s", sFullPath.c_str());
					((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Unexpected Enum File Error", MB_ICONERROR);
				}
				break;
			}
		}
	}
	else
		ParseData(Params.m_szData, L';');
	s_aDefinitions.push_back(this);
}

CGDBEditSchemaAttribDataEnum::~CGDBEditSchemaAttribDataEnum()
{
	TDefinitions::iterator it = std::find(s_aDefinitions.begin(), s_aDefinitions.end(), this);
	if (it != s_aDefinitions.end())
		s_aDefinitions.erase(it);
}

// Our name: removes the spaces at the end
static wchar_t* TrimRight(wchar_t* szText)
{
	for (int i = (int)LTStrLen(szText) - 1; i >= 0 && iswspace(szText[i]); --i)
		szText[i] = 0;
	return szText;
}

void CGDBEditSchemaAttribDataEnum::ParseDataItem(const wchar_t* szItem)
{
	wchar_t szValue[1024];
	LTStrCpy(szValue, szItem, LTARRAYSIZE(szValue));
	m_aValues.push_back(TrimRight(szValue));
}

template<class FILEIO> bool CGDBEditSchemaAttribDataEnum::ParseEnumFile(FILEIO File)
{
	wchar_t szLine[1024];
	while (File.ReadLine(szLine, LTARRAYSIZE(szLine)))
	{
		m_aValues.push_back(TrimRight(szLine));
	}
	return true;
}

bool CGDBEditSchemaAttribDataEnum::LoadEnumFile(const wchar_t* szFileName)
{
	HANDLE hFile = ::CreateFile(szFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return false;
	HANDLE hFileMap = ::CreateFileMapping(hFile, NULL, PAGE_READONLY, 0, 0, NULL);
	if (hFileMap == INVALID_HANDLE_VALUE)
	{
		::CloseHandle(hFile);
		return false;
	}
	wchar_t* pFile = (wchar_t*)::MapViewOfFile(hFileMap, FILE_MAP_READ, 0, 0, sizeof(wchar_t));
	if (!pFile)
	{
		::CloseHandle(hFileMap);
		::CloseHandle(hFile);
		return false;
	}
	bool bResult;
	switch (*pFile)
	{
	case 0xFEFF:
		{
			CUnicodeFileIO_UTF16LE Stream(true, hFile, hFileMap);
			bResult = ParseEnumFile(Stream);
		}
		break;
	case 0xFFFE:
		{
			CUnicodeFileIO_UTF16BE Stream(true, hFile, hFileMap);
			bResult = ParseEnumFile(Stream);
		}
		break;
	default:
		::SetLastError(ERROR_INVALID_DATA);
		bResult = false;
		break;
	}
	::UnmapViewOfFile(pFile);
	::CloseHandle(hFileMap);
	::CloseHandle(hFile);
	return bResult;
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_ENUM, CGDBEditSchemaAttribDataEnum::Create);

// All enum definitions (our name)
CGDBEditSchemaAttribDataEnum::TDefinitions CGDBEditSchemaAttribDataEnum::s_aDefinitions;

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataEnum::Clone() const
{
	CGDBEditSchemaAttribDataEnum* pData = new CGDBEditSchemaAttribDataEnum;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataEnum::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataEnum* pData = new CGDBEditSchemaAttribDataEnum(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
