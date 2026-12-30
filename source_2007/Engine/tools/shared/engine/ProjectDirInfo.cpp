// Locates the project file (.proj00 / .projNN) above a world file, reads the project
// directories from it and converts paths and extensions for the packed output.
// (FEAR-only file; name inferred from the class and from link order after PackerPropList.cpp.
// Retail built it without the precompiled header: bdefs.h is not the first include.)

#include <io.h>
#include <direct.h>
#include <stdlib.h>
#include "bdefs.h"
#include <shlwapi.h>
#include <string>
#include "ltstrutils.h"
#include "resourceextensions.h"
#include "sys/win/mpstrconv.h"
#include "projectdirinfo.h"


static bool IsSlash(char c)
{
	return (c == '\\') || (c == '/');
}

static void StripFileTitle(char* pszPath)
{
	uint32 nLastSlash = 0;
	for (uint32 nCurr = 0; pszPath[nCurr]; nCurr++)
	{
		if (IsSlash(pszPath[nCurr]))
			nLastSlash = nCurr;
	}
	pszPath[nLastSlash] = '\0';
}

static bool FindProjectFile(const char* pszDir, char* pszProjectFile, uint32 nBufferLen)
{
	char pszSearch[MAX_PATH];
	LTStrCpy(pszSearch, pszDir, LTARRAYSIZE(pszSearch));
	LTStrCat(pszSearch, "\\*.proj00", LTARRAYSIZE(pszSearch));

	_finddata_t FileInfo;
	if (_findfirst(pszSearch, &FileInfo) == -1)
		return false;

	LTStrCpy(pszProjectFile, pszDir, nBufferLen);
	LTStrCat(pszProjectFile, "\\", nBufferLen);
	LTStrCat(pszProjectFile, FileInfo.name, nBufferLen);
	return true;
}

//looks for a project of any version, .proj00 to .proj99 (the name is ours). The buffer for
//the number is converted before anything is written to it, as the authors have it
static bool FindNumberedProjectFile(const char* pszDir, char* pszProjectFile, uint32 nBufferLen)
{
	char pszSearch[MAX_PATH];
	LTStrCpy(pszSearch, pszDir, LTARRAYSIZE(pszSearch));
	LTStrCat(pszSearch, "\\*.proj", LTARRAYSIZE(pszSearch));

	std::string sSearch;
	for (uint32 nMajor = 0; nMajor < 10; nMajor++)
	{
		for (uint32 nMinor = 0; nMinor < 10; nMinor++)
		{
			char pszNumber[MAX_PATH];

			sSearch = pszSearch;
			sSearch += itoa(nMajor, MPT2A(pszNumber), 10);
			sSearch += itoa(nMinor, MPT2A(pszNumber), 10);
			sSearch.push_back('\0');

			_finddata_t FileInfo;
			if (_findfirst(sSearch.c_str(), &FileInfo) != -1)
			{
				LTStrCpy(pszProjectFile, pszDir, nBufferLen);
				LTStrCat(pszProjectFile, "\\", nBufferLen);
				LTStrCat(pszProjectFile, FileInfo.name, nBufferLen);
				return true;
			}
		}
	}
	return false;
}

static bool IsAbsolutePath(const char* pszPath)
{
	if (IsSlash(pszPath[0]))
		return true;

	for (const char* pszCurr = pszPath; *pszCurr; pszCurr++)
	{
		if (IsSlash(*pszCurr))
			break;
		if (*pszCurr == ':')
			return true;
	}
	return false;
}

static void AddTrailingSlash(std::string& sPath)
{
	if (sPath.empty() || !IsSlash(sPath[sPath.length() - 1]))
		sPath += '\\';
}

CProjectDirInfo::CProjectDirInfo()
{
}

CProjectDirInfo::~CProjectDirInfo()
{
}

// Builds the full path of a file in the PC output directory
void CProjectDirInfo::GetPCPath(const char* pszPath, char* pszDest, uint32 nDestLen) const
{
	LTStrCpy(pszDest, m_sPCDir.c_str(), nDestLen);
	LTStrCat(pszDest, pszPath, nDestLen);
}

// Builds the full path of a file in the Xenon output directory
void CProjectDirInfo::GetXenonPath(const char* pszPath, char* pszDest, uint32 nDestLen) const
{
	LTStrCpy(pszDest, m_sXenonDir.c_str(), nDestLen);
	LTStrCat(pszDest, pszPath, nDestLen);
}

// Builds the full path of a source resource
void CProjectDirInfo::GetResourcePath(const char* pszPath, char* pszDest, uint32 nDestLen) const
{
	LTStrCpy(pszDest, m_sResourceRoot.c_str(), nDestLen);
	LTStrCat(pszDest, pszPath, nDestLen);
}

// Builds the full path of a file in the tools directory
void CProjectDirInfo::GetToolsPath(const char* pszPath, char* pszDest, uint32 nDestLen) const
{
	LTStrCpy(pszDest, m_sToolsRoot.c_str(), nDestLen);
	LTStrCat(pszDest, pszPath, nDestLen);
}

bool CProjectDirInfo::MakeRelativePath(const char* pszSrc, char* pszDest, uint32 nDestLen) const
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
bool CProjectDirInfo::GetPlatformPath(const char* pszPlatform, const char* pszPath, char* pszDest, uint32 nDestLen) const
{
	if (LTStrICmp(pszPlatform, "PC") == 0)
	{
		GetPCPath(pszPath, pszDest, nDestLen);
		return true;
	}
	else if (LTStrICmp(pszPlatform, "Xenon") == 0)
	{
		GetXenonPath(pszPath, pszDest, nDestLen);
		return true;
	}

	return false;
}

void CProjectDirInfo::BuildProjectPath(const char* pszBaseDir, const char* pszPath, bool bDirectory, std::string& sResult) const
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

		char pszCanonical[MAX_PATH];
		PathCanonicalize(pszCanonical, sResult.c_str());
		sResult = pszCanonical;
	}

	if (bDirectory)
		AddTrailingSlash(sResult);
}

bool CProjectDirInfo::LoadProjectFile(const char* pszProjectFile)
{
	char pszBuffer[MAX_PATH];
	LTStrCpy(pszBuffer, pszProjectFile, LTARRAYSIZE(pszBuffer));
	StripFileTitle(pszBuffer);
	m_sProjectFileDir = pszBuffer;
	AddTrailingSlash(m_sProjectFileDir);

	GetPrivateProfileString("General", "Game", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	m_sGame = pszBuffer;

	GetPrivateProfileString("Project Directories", "ResourceRoot", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, true, m_sResourceRoot);
	GetPrivateProfileString("Project Directories", "ToolsRoot", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, true, m_sToolsRoot);
	GetPrivateProfileString("Project Directories", "PC", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, true, m_sPCDir);
	GetPrivateProfileString("Project Directories", "Xenon", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, true, m_sXenonDir);

	GetPrivateProfileString("Project Binaries", "ClientFx", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sClientFx);
	GetPrivateProfileString("Project Binaries", "GameServer", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sGameServer);
	GetPrivateProfileString("Project Binaries", "GameDatabase", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sGameDatabase);

	GetPrivateProfileString("Tools Launch", "PCBinary", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sPCBinary);
	GetPrivateProfileString("Tools Launch", "PCWorking", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sPCWorking);
	GetPrivateProfileString("Tools Launch", "XenonBinary", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sXenonBinary);
	GetPrivateProfileString("Tools Launch", "XenonWorking", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	BuildProjectPath(m_sProjectFileDir.c_str(), pszBuffer, false, m_sXenonWorking);

	GetPrivateProfileString("Source Control", "Provider", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	m_sSourceControlProvider = pszBuffer;
	GetPrivateProfileString("Source Control", "Database", "", pszBuffer, LTARRAYSIZE(pszBuffer), pszProjectFile);
	m_sSourceControlDatabase = pszBuffer;

	char pszProjDirToken[] = "%PROJDIR%";
	std::string::size_type nTokenPos = m_sSourceControlDatabase.find(pszProjDirToken);
	if (nTokenPos != std::string::npos)
		m_sSourceControlDatabase.replace(nTokenPos, LTARRAYSIZE(pszProjDirToken) - 1, m_sProjectFileDir);

	return true;
}

bool ConvertSourceToRuntimeFilename(const char* pszSrc, char* pszDst, uint32 nDstLen)
{
	LTStrCpy(pszDst, pszSrc, nDstLen);

	int32 nExtension = CResExtUtil::GetExtensionIndex(pszDst);
	if (nExtension == -1)
		return false;

	char* pszExtension = pszDst + nExtension;
	uint32 nExtensionLen = nDstLen - nExtension;

	if ((LTStrICmp(pszExtension, RESEXT_WORLD_UNCOMPRESSED) == 0) || (LTStrICmp(pszExtension, RESEXT_WORLD_COMPRESSED) == 0))
	{
		LTStrCpy(pszExtension, RESEXT_WORLD_PACKED, nExtensionLen);
	}
	else if ((LTStrICmp(pszExtension, RESEXT_MODEL_UNCOMPRESSED) == 0) || (LTStrICmp(pszExtension, RESEXT_MODEL_COMPRESSED) == 0))
	{
		LTStrCpy(pszExtension, RESEXT_MODEL_PACKED, nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, RESEXT_EFFECT_UNCOMPRESSED) || LTStrIEquals(pszExtension, RESEXT_EFFECT_COMPRESSED))
	{
		LTStrCpy(pszExtension, RESEXT_EFFECT_PACKED, nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, RESEXT_TEXTURE))
	{
	}
	else if (LTStrIEquals(pszExtension, RESEXT_TEXTUREANIM_UNCOMPRESSED) || LTStrIEquals(pszExtension, RESEXT_TEXTUREANIM_COMPRESSED))
	{
		LTStrCpy(pszExtension, RESEXT_TEXTUREANIM, nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, RESEXT_TEXTURE_UNCOMPRESSED) || LTStrIEquals(pszExtension, RESEXT_TEXTURE_COMPRESSED))
	{
		LTStrCpy(pszExtension, RESEXT_TEXTURE, nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, RESEXT_VIDEO_BINK) || LTStrIEquals(pszExtension, RESEXT_SHADER_SOURCE) || LTStrIEquals(pszExtension, RESEXT_MATERIAL))
	{
	}
	else if (LTStrIEquals(pszExtension, RESEXT_GAMEDATABASE_SOURCE))
	{
		LTStrCpy(pszExtension, RESEXT_GAMEDATABASE_PACKED, nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, RESEXT_STRINGEDIT_SOURCE))
	{
		LTStrCpy(pszExtension, RESEXT_STRINGEDIT_PACKED, nExtensionLen);
	}
	else if (LTStrIEquals(pszExtension, RESEXT_SOUND))
	{
	}
	else
	{
		return false;
	}

	return true;
}

bool LocateProject(const char* pszInputFile, CProjectDirInfo& ProjectDir, bool bOnlyFirst)
{
	char pszFullPath[MAX_PATH];
	if (IsAbsolutePath(pszInputFile))
	{
		LTStrCpy(pszFullPath, pszInputFile, LTARRAYSIZE(pszFullPath));
	}
	else
	{
		char pszWorkingDir[MAX_PATH];
		_getcwd(pszWorkingDir, LTARRAYSIZE(pszWorkingDir));
		LTStrCat(pszWorkingDir, "\\", LTARRAYSIZE(pszWorkingDir));
		LTStrCat(pszWorkingDir, pszInputFile, LTARRAYSIZE(pszWorkingDir));
		PathCanonicalize(pszFullPath, pszWorkingDir);
	}

	char pszDir[MAX_PATH];
	LTStrCpy(pszDir, pszFullPath, LTARRAYSIZE(pszDir));
	for (;;)
	{
		StripFileTitle(pszDir);
		if (!pszDir[0])
			return false;

		char pszProjectFile[MAX_PATH];
		if (bOnlyFirst)
		{
			if (FindProjectFile(pszDir, pszProjectFile, LTARRAYSIZE(pszProjectFile)))
				return ProjectDir.LoadProjectFile(pszProjectFile);
		}
		else
		{
			if (FindNumberedProjectFile(pszDir, pszProjectFile, LTARRAYSIZE(pszProjectFile)))
				return ProjectDir.LoadProjectFile(pszProjectFile);
		}
	}
}
