// Finds the files that have to be packed. (File and function names reconstructed.)
#ifndef __GATHERASSETS_H__
#define __GATHERASSETS_H__

class CProjectDirInfo;
class CAssetFileList;

// Adds the files beneath the resource directory of the project that have one of the extensions. Files that are up to
// date are left out unless everything is rebuilt.
bool GatherAssets(const CProjectDirInfo& ProjectDir, const char* pszExtensions, const char* pszPlatforms, bool bFullRebuild, CAssetFileList& FileList);

#endif
