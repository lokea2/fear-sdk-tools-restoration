// The attribute data (schema side) of the value type Effect
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditTypeEffect.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "ValidationCore.h"
#include "BaseFrame.h"
#include "AssetLibrarySource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

#define EFFECT_NONE	L"<none>"

CGDBEditSchemaAttribDataEffect::TEffects CGDBEditSchemaAttribDataEffect::s_aEffects;

// The start of a packed effect file (.Fx00p). (Our names; FxPacker writes it.)
struct SFxPackedHeader
{
	uint32	m_nMagic;
	uint32	m_nVersion;
	uint32	m_nUnknown8;
	uint32	m_nStringTableSize;
	uint32	m_nUnknown10;
	uint32	m_nUnknown14;
	uint32	m_nNumEffects;
	uint32	m_nUnknown1C;
	uint32	m_nStringTableOffset;
	uint32	m_nEffectNamesOffset;
};
enum { FXPACKED_MAGIC = 'XFTL', FXPACKED_VERSION = 2 };

bool CGDBEditSchemaAttribDataEffect::ReadEffectFile(CString sFileName)
{
	HANDLE hFile = ::CreateFile(sFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return false;
	DWORD nRead = 0;
	SFxPackedHeader Header;
	::ReadFile(hFile, &Header, sizeof(Header), &nRead, NULL);
	if (Header.m_nMagic != FXPACKED_MAGIC || Header.m_nVersion != FXPACKED_VERSION)
	{
		::CloseHandle(hFile);
		return false;
	}
	::SetFilePointer(hFile, Header.m_nStringTableOffset, NULL, FILE_BEGIN);
	char* pStringTable = new char[Header.m_nStringTableSize];
	if (!pStringTable)
	{
		::CloseHandle(hFile);
		return false;
	}
	::ReadFile(hFile, pStringTable, Header.m_nStringTableSize, &nRead, NULL);
	::SetFilePointer(hFile, Header.m_nEffectNamesOffset, NULL, FILE_BEGIN);
	std::wstring sUnused;	// nobody uses it (our name)
	for (uint32 i = 0; i < Header.m_nNumEffects; ++i)
	{
		uint32 nName = 0;
		::ReadFile(hFile, &nName, sizeof(nName), &nRead, NULL);
		s_aEffects.push_back(CGDBEditNoCaseString(MPA2W(pStringTable + nName)));
	}
	delete[] pStringTable;
	::CloseHandle(hFile);
	return true;
}

// All packed effect files of a directory, without its subdirectories
void CGDBEditSchemaAttribDataEffect::ReadEffectFiles(CString sDirectory)
{
	wchar_t szExtension[] = L"Fx00p";
	CString sSeparator;
	if (wcsrchr(sDirectory, L'\\'))
		sSeparator = L"\\";
	else
		sSeparator = L"/";
	CFileFind Finder;
	BOOL bFound = Finder.FindFile(sDirectory + L"*.*");
	while (bFound)
	{
		bFound = Finder.FindNextFile();
		if (Finder.IsDots())
			continue;
		CString sFileName = Finder.GetFilePath();
		if (!Finder.IsDirectory())
		{
			uint32 nLength = wcslen(sFileName);
			if (nLength > 5 && _wcsnicmp((const wchar_t*)sFileName + nLength - 5, szExtension, 5) == 0)
				ReadEffectFile(sFileName);
		}
	}
	Finder.Close();
}

void CGDBEditSchemaAttribDataEffect::LoadEffects()
{
	s_aEffects.resize(0);
	s_aEffects.push_back(CGDBEditNoCaseString(EFFECT_NONE));
	const wchar_t* szRuntimeDir = theApp.m_sRuntimeDirSlash;
	std::wstring sDirectory(szRuntimeDir);
	sDirectory += L"ClientFX\\";
	const wchar_t* szDirectory = sDirectory.c_str();
	ReadEffectFiles(szDirectory);
}

int CGDBEditSchemaAttribDataEffect::OnNotify(uint32 nMsg, void* pData, void* pUser)
{
	if (nMsg == 0)
		LoadEffects();
	return 0;
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_EFFECT, CGDBEditSchemaAttribDataEffect::Create);

CGDBEditSchemaAttribDataEffect::CGDBEditSchemaAttribDataEffect(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	theApp.AddNotify(OnNotify, this);
	if (s_aEffects.empty())
		LoadEffects();
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataEffect::Clone() const
{
	CGDBEditSchemaAttribDataEffect* pData = new CGDBEditSchemaAttribDataEffect;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataEffect::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataEffect* pData = new CGDBEditSchemaAttribDataEffect(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
