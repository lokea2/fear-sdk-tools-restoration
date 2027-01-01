#include "stdafx.h"
#include "GatherAssets.h"
#include "AssetFileList.h"
#include "StringListUtils.h"
#include "projectdirinfo.h"
#include "resourceextensions.h"
#include <io.h>
#include <fstream>

// A directory can hold this file. Its first line lists extensions that are not packed there and beneath.
#define FILTER_FILENAME		"AssetBuilderFilter.txt"

bool ConvertSourceToRuntimeFilename(const char* pszSource, char* pszDest, uint32 nDestLen);

static void BuildPath(const char* pszDirectory, const char* pszFilename, char* pszDest, uint32 nDestLen)
{
	LTStrCpy(pszDest, pszDirectory, nDestLen);

	uint32 nLen = LTStrLen(pszDest);
	if((nLen != 0) && (pszDest[nLen - 1] != '\\') && (pszDest[nLen - 1] != '/'))
	{
		LTStrCat(pszDest, "\\", nDestLen);
		LTStrCat(pszDest, pszFilename, nDestLen);
	}
	else
	{
		LTStrCat(pszDest, pszFilename, nDestLen);
	}
}

// Tells if the packed file is older than the source or not there
static bool IsOutOfDate(const CProjectDirInfo& ProjectDir, const char* pszFilename, time_t nTime, const char* pszPlatform)
{
	// game databases depend on other files
	if(CResExtUtil::IsFileOfType(pszFilename, RESEXT_GAMEDATABASE_SOURCE))
		return true;

	char szRelative[MAX_PATH];
	ProjectDir.MakeRelativePath(pszFilename, szRelative, sizeof(szRelative));

	char szPlatformPath[MAX_PATH];
	ProjectDir.GetPlatformPath(pszPlatform, szRelative, szPlatformPath, sizeof(szPlatformPath));

	char szRuntime[MAX_PATH];
	ConvertSourceToRuntimeFilename(szPlatformPath, szRuntime, sizeof(szRuntime));

	_finddata_t FileInfo;
	if(_findfirst(szRuntime, &FileInfo) == -1)
		return true;

	if(FileInfo.time_write < nTime)
		return true;
	return false;
}

static bool AddAsset(const CProjectDirInfo& ProjectDir, const char* pszFilename, time_t nTime, const char* pszExtensions, const char* pszPlatforms, bool bFullRebuild, CAssetFileList& FileList)
{
	int32 nExtension = CResExtUtil::GetExtensionIndex(pszFilename);
	if(nExtension < 0)
		return true;

	bool bIgnore = (IsInList(pszFilename + nExtension, pszExtensions) == false);
	char szPlatform[128];
	if(!bIgnore)
	{
		uint32 nPos = 0;
		while(GetNextListElement(pszPlatforms, nPos, szPlatform, sizeof(szPlatform)))
		{
			if(LTStrEmpty(szPlatform))
				continue;

			// Restoration note: the exe keeps a place for bIgnore, so it was tested again in the loop (the form of this test is our reading)
			if(!bIgnore && (bFullRebuild || IsOutOfDate(ProjectDir, pszFilename, nTime, szPlatform)))
			{
				if(!FileList.AddFile(pszFilename, szPlatform))
					return false;
			}
		}
	}
	return true;
}

// Takes the extensions out of the list that the filter file of the directory names
static const char* FilterExtensions(const char* pszDirectory, const char* pszExtensions, std::string& sFiltered)
{
	char szFilterFile[MAX_PATH];
	BuildPath(pszDirectory, FILTER_FILENAME, szFilterFile, sizeof(szFilterFile));

	std::ifstream File(szFilterFile);
	if(!File.is_open())
		return pszExtensions;

	std::string sFilter;
	std::getline(File, sFilter);

	sFiltered.clear();

	char szExtension[MAX_PATH];
	uint32 nPos = 0;
	while(GetNextListElement(pszExtensions, nPos, szExtension, sizeof(szExtension)))
	{
		if(!IsInList(szExtension, sFilter.c_str()))
		{
			if(!sFiltered.empty())
				sFiltered += ';';
			sFiltered += szExtension;
		}
	}
	return sFiltered.c_str();
}

static bool GatherDirectory(const CProjectDirInfo& ProjectDir, const char* pszDirectory, const char* pszExtensions, const char* pszPlatforms, bool bFullRebuild, CAssetFileList& FileList)
{
	// not on the stack, the function is recursive
	char* pszPath = new char [MAX_PATH];
	if(!pszPath)
		return false;

	BuildPath(pszDirectory, "*", pszPath, MAX_PATH);

	_finddata_t FileInfo;
	long hFind = _findfirst(pszPath, &FileInfo);
	if(hFind == -1)
	{
		delete [] pszPath;
		return false;
	}

	std::string sFiltered;
	const char* pszFilteredExtensions = FilterExtensions(pszDirectory, pszExtensions, sFiltered);

	do
	{
		BuildPath(pszDirectory, FileInfo.name, pszPath, MAX_PATH);

		if(FileInfo.attrib & _A_SUBDIR)
		{
			if(!LTStrEquals(FileInfo.name, ".") && !LTStrEquals(FileInfo.name, ".."))
			{
				if(!GatherDirectory(ProjectDir, pszPath, pszFilteredExtensions, pszPlatforms, bFullRebuild, FileList))
				{
					delete [] pszPath;
					return false;
				}
			}
		}
		else
		{
			if(!AddAsset(ProjectDir, pszPath, FileInfo.time_write, pszFilteredExtensions, pszPlatforms, bFullRebuild, FileList))
			{
				delete [] pszPath;
				return false;
			}
		}
	}
	while(_findnext(hFind, &FileInfo) != -1);

	delete [] pszPath;
	return true;
}

bool GatherAssets(const CProjectDirInfo& ProjectDir, const char* pszExtensions, const char* pszPlatforms, bool bFullRebuild, CAssetFileList& FileList)
{
	return GatherDirectory(ProjectDir, ProjectDir.GetResourceRoot(), pszExtensions, pszPlatforms, bFullRebuild, FileList);
}
