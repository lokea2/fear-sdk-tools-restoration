// Locates the project file (.proj00 / .projNN) above a world file, reads the project
// directories from it and converts paths and extensions for the packed output.
// (FEAR-only file; name inferred from the class and from link order after PackerPropList.cpp.
// Retail built it without the precompiled header: bdefs.h is not the first include.)

#include <tchar.h>
#include <io.h>
#include <direct.h>
#include <stdlib.h>
#include "ltstrutils.h"
#include "bdefs.h"
#include <shlwapi.h>
#include <string>
#include "resourceextensions.h"
#include "sys/win/mpstrconv.h"
#include "projectdirinfo.h"


static bool IsSlash(TCHAR c)
{
	return (c == _T('\\')) || (c == _T('/'));
}

static void StripFileTitle(TCHAR* pszPath)
{
	uint32 nLastSlash = 0;
	for (uint32 nCurr = 0; pszPath[nCurr]; nCurr++)
	{
		if (IsSlash(pszPath[nCurr]))
			nLastSlash = nCurr;
	}
	pszPath[nLastSlash] = _T('\0');
}

static bool FindProjectFile00(const TCHAR* pszDir, TCHAR* pszProjectFile, uint32 nBufferLen)
{
	TCHAR pszSearch[MAX_PATH];
	LTStrCpy(pszSearch, pszDir, LTARRAYSIZE(pszSearch));
	LTStrCat(pszSearch, _T("\\*.proj00"), LTARRAYSIZE(pszSearch));

	_tfinddata_t FileInfo;
	if (_tfindfirst(pszSearch, &FileInfo) == -1)
		return false;

	LTStrCpy(pszProjectFile, pszDir, nBufferLen);
	LTStrCat(pszProjectFile, _T("\\"), nBufferLen);
	LTStrCat(pszProjectFile, FileInfo.name, nBufferLen);
	return true;
}

static bool IsAbsolutePath(const TCHAR* pszPath)
{
	if (IsSlash(pszPath[0]))
		return true;

	for (const TCHAR* pszCurr = pszPath; *pszCurr; pszCurr++)
	{
		if (IsSlash(*pszCurr))
			break;
		if (*pszCurr == _T(':'))
			return true;
	}
	return false;
}

static void AddTrailingSlash(std::basic_string<TCHAR>& sPath)
{
	if (sPath.empty() || !IsSlash(sPath[sPath.length() - 1]))
		sPath += _T('\\');
}

CProjectDirInfo::CProjectDirInfo()
{
}

CProjectDirInfo::~CProjectDirInfo()
{
}

// Builds the full path of a file in the PC output directory
void CProjectDirInfo::GetPCPath(const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const
{
	LTStrCpy(pszDest, m_sPCDir.c_str(), nDestLen);
	LTStrCat(pszDest, pszPath, nDestLen);
}

// Builds the full path of a file in the Xenon output directory
void CProjectDirInfo::GetXenonPath(const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const
{
	LTStrCpy(pszDest, m_sXenonDir.c_str(), nDestLen);
	LTStrCat(pszDest, pszPath, nDestLen);
}

// Builds the full path of a source resource
void CProjectDirInfo::GetResourcePath(const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const
{
	LTStrCpy(pszDest, m_sResourceRoot.c_str(), nDestLen);
	LTStrCat(pszDest, pszPath, nDestLen);
}

// Builds the full path of a file in the tools directory
void CProjectDirInfo::GetToolsPath(const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const
{
	LTStrCpy(pszDest, m_sToolsRoot.c_str(), nDestLen);
	LTStrCat(pszDest, pszPath, nDestLen);
}

bool CProjectDirInfo::MakeRelativePath(const TCHAR* pszSrc, TCHAR* pszDest, uint32 nDestLen) const
{
	if (!IsAbsolutePath(pszSrc))
	{
		LTStrCpy(pszDest, pszSrc, nDestLen);
		return false;
	}

	if (!LTSubStrIEquals(m_sResourceRoot.c_str(), pszSrc, m_sResourceRoot.length()))
	{
		LTStrCpy(pszDest, pszSrc, nDestLen);
		return false;
	}

	LTStrCpy(pszDest, pszSrc + m_sResourceRoot.length(), nDestLen);
	return true;
}

// Builds the full path of a file in the output directory of the given platform ("PC" or "Xenon").
// Returns false if the platform is unknown.
bool CProjectDirInfo::GetPlatformPath(const TCHAR* pszPlatform, const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const
{
	if (LTStrICmp(pszPlatform, _T("PC")) == 0)
	{
		GetPCPath(pszPath, pszDest, nDestLen);
		return true;
	}
	else if (LTStrICmp(pszPlatform, _T("Xenon")) == 0)
	{
		GetXenonPath(pszPath, pszDest, nDestLen);
		return true;
	}

	return false;
}

void CProjectDirInfo::BuildProjectPath(const TCHAR* pszBaseDir, const TCHAR* pszPath, bool bDirectory, std::basic_string<TCHAR>& sResult) const
{
	if (IsAbsolutePath(pszPath))
	{
		sResult = pszPath;
	}
	else
	{
		sResult = pszBaseDir;
		AddTrailingSlash(sResult);
		sResult += pszPath;

		TCHAR pszCanonical[MAX_PATH];
		PathCanonicalize(pszCanonical, sResult.c_str());
		sResult = pszCanonical;
	}

	if (bDirectory)
		AddTrailingSlash(sResult);
}

bool CProjectDirInfo::LoadProjectFile(const TCHAR* pszProjectFile)
{
	TCHAR pszBuffer[MAX_PATH];
	LTStrCpy(pszBuffer, pszProjectFile, LTARRAYSIZE(pszBuffer));
	StripFileTitle(pszBuffer);
	m_sProjectFileDir = pszBuffer;
	AddTrailingSlash(m_sProjectFileDir);

	GetPrivateProfileString(_T("General"), _T("Game"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	m_sGame = pszBuffer;

	GetPrivateProfileString(_T("Project Directories"), _T("ResourceRoot"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, true, m_sResourceRoot);
	GetPrivateProfileString(_T("Project Directories"), _T("ToolsRoot"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, true, m_sToolsRoot);
	GetPrivateProfileString(_T("Project Directories"), _T("PC"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, true, m_sPCDir);
	GetPrivateProfileString(_T("Project Directories"), _T("Xenon"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, true, m_sXenonDir);

	GetPrivateProfileString(_T("Project Binaries"), _T("ClientFx"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sClientFx);
	GetPrivateProfileString(_T("Project Binaries"), _T("GameServer"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sGameServer);
	GetPrivateProfileString(_T("Project Binaries"), _T("GameDatabase"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sGameDatabase);

	GetPrivateProfileString(_T("Tools Launch"), _T("PCBinary"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sPCBinary);
	GetPrivateProfileString(_T("Tools Launch"), _T("PCWorking"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sPCWorking);
	GetPrivateProfileString(_T("Tools Launch"), _T("XenonBinary"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sXenonBinary);
	GetPrivateProfileString(_T("Tools Launch"), _T("XenonWorking"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sXenonWorking);

	GetPrivateProfileString(_T("Source Control"), _T("Provider"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	m_sSourceControlProvider = pszBuffer;
	GetPrivateProfileString(_T("Source Control"), _T("Database"), _T(""), pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	m_sSourceControlDatabase = pszBuffer;

	TCHAR pszProjDirToken[] = _T("%PROJDIR%");
	std::basic_string<TCHAR>::size_type nTokenPos = m_sSourceControlDatabase.find(pszProjDirToken);
	if (nTokenPos != std::basic_string<TCHAR>::npos)
		m_sSourceControlDatabase.replace(nTokenPos, LTARRAYSIZE(pszProjDirToken) - 1, m_sProjectFileDir);

	return true;
}

bool ConvertSourceToRuntimeFilename(const TCHAR* pszSrc, TCHAR* pszDst, uint32 nDstLen)
{
	LTStrCpy(pszDst, pszSrc, nDstLen);

	int32 nExtension = CResExtUtil::GetExtensionIndex(pszDst);
	if (nExtension == -1)
		return false;

	TCHAR* pszExtension = pszDst + nExtension;
	uint32 nExtensionLen = nDstLen - nExtension;

	if ((LTStrICmp(pszExtension, _T(RESEXT_WORLD_UNCOMPRESSED)) == 0) || (LTStrICmp(pszExtension, _T(RESEXT_WORLD_COMPRESSED)) == 0))
	{
		LTStrCpy(pszExtension, _T(RESEXT_WORLD_PACKED), nExtensionLen);
	}
	else if ((LTStrICmp(pszExtension, _T(RESEXT_MODEL_UNCOMPRESSED)) == 0) || (LTStrICmp(pszExtension, _T(RESEXT_MODEL_COMPRESSED)) == 0))
	{
		LTStrCpy(pszExtension, _T(RESEXT_MODEL_PACKED), nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, _T(RESEXT_EFFECT_UNCOMPRESSED)) || LTStrIEquals(pszExtension, _T(RESEXT_EFFECT_COMPRESSED)))
	{
		LTStrCpy(pszExtension, _T(RESEXT_EFFECT_PACKED), nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, _T(RESEXT_TEXTURE)))
	{
	}
	else if (LTStrIEquals(pszExtension, _T(RESEXT_TEXTUREANIM_UNCOMPRESSED)) || LTStrIEquals(pszExtension, _T(RESEXT_TEXTUREANIM_COMPRESSED)))
	{
		LTStrCpy(pszExtension, _T(RESEXT_TEXTUREANIM), nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, _T(RESEXT_TEXTURE_UNCOMPRESSED)) || LTStrIEquals(pszExtension, _T(RESEXT_TEXTURE_COMPRESSED)))
	{
		LTStrCpy(pszExtension, _T(RESEXT_TEXTURE), nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, _T(RESEXT_VIDEO_BINK)) || LTStrIEquals(pszExtension, _T(RESEXT_SHADER_SOURCE)) || LTStrIEquals(pszExtension, _T(RESEXT_MATERIAL)))
	{
	}
	else if (LTStrIEquals(pszExtension, _T(RESEXT_GAMEDATABASE_SOURCE)))
	{
		LTStrCpy(pszExtension, _T(RESEXT_GAMEDATABASE_PACKED), nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, _T(RESEXT_STRINGEDIT_SOURCE)))
	{
		LTStrCpy(pszExtension, _T(RESEXT_STRINGEDIT_PACKED), nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, _T(RESEXT_SOUND)))
	{
	}
	else
	{
		return false;
	}

	return true;
}

static bool FindProjectFile(const TCHAR* pszDir, TCHAR* pszProjectFile, uint32 nBufferLen)
{
	TCHAR pszSearch[MAX_PATH];
	LTStrCpy(pszSearch, pszDir, LTARRAYSIZE(pszSearch));
	LTStrCat(pszSearch, _T("\\*.proj"), LTARRAYSIZE(pszSearch));

	TCHAR pszNumber[MAX_PATH];
	_finddata_t FileInfo;
	std::string sSearch;
	for (uint32 nMajor = 0; nMajor < 10; nMajor++)
	{
		for (uint32 nMinor = 0; nMinor < 10; nMinor++)
		{
			sSearch = MPT2CA(pszSearch);
			sSearch += _itoa(nMajor, MPT2A(pszNumber), 10);
			sSearch += _itoa(nMinor, MPT2A(pszNumber), 10);
			sSearch.push_back('\0');

			if (_findfirst(sSearch.c_str(), &FileInfo) != -1)
			{
				LTStrCpy(pszProjectFile, pszDir, nBufferLen);
				LTStrCat(pszProjectFile, _T("\\"), nBufferLen);
				LTStrCat(pszProjectFile, MPA2CT(FileInfo.name), nBufferLen);
				return true;
			}
		}
	}
	return false;
}

bool LocateProject(const TCHAR* pszInputFile, CProjectDirInfo& ProjectDir, bool bFindProj00)
{
	TCHAR pszFullPath[MAX_PATH];
	if (IsAbsolutePath(pszInputFile))
	{
		LTStrCpy(pszFullPath, pszInputFile, LTARRAYSIZE(pszFullPath));
	}
	else
	{
		TCHAR pszWorkingDir[MAX_PATH];
		_tgetcwd(pszWorkingDir, LTARRAYSIZE(pszWorkingDir));
		LTStrCat(pszWorkingDir, _T("\\"), LTARRAYSIZE(pszWorkingDir));
		LTStrCat(pszWorkingDir, pszInputFile, LTARRAYSIZE(pszWorkingDir));
		PathCanonicalize(pszFullPath, pszWorkingDir);
	}

	TCHAR pszDir[MAX_PATH];
	LTStrCpy(pszDir, pszFullPath, LTARRAYSIZE(pszDir));
	for (;;)
	{
		StripFileTitle(pszDir);
		if (!pszDir[0])
			return false;

		TCHAR pszProjectFile[MAX_PATH];
		if (bFindProj00)
		{
			if (!FindProjectFile00(pszDir, pszProjectFile, LTARRAYSIZE(pszProjectFile)))
				continue;

			return ProjectDir.LoadProjectFile(pszProjectFile);
		}

		if (!FindProjectFile(pszDir, pszProjectFile, LTARRAYSIZE(pszProjectFile)))
			continue;

		return ProjectDir.LoadProjectFile(pszProjectFile);
	}
}
