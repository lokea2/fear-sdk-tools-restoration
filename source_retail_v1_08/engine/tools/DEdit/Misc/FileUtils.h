#ifndef __FILEUTILS_H__
#define __FILEUTILS_H__

class CFileUtils
{
public:

	//determines if the specified file exists, returns true if it does
	static bool			DoesFileExist(const char* pszFile);

	//gets the extension of a file
	static CString		GetExtension(const char* pszFile);

	//ensures that the filename is valid (handles slash conversion, etc)
	static void			EnsureValidFileName(CString& sFile);

	//gets the path of a file in the project relative to its resource directory, or the other way around
	static CString		GetRelativePath(const char* pszFile);
	static CString		GetFullPath(const char* pszFile);

	//determines if the specified file is in the resource directory of the project
	static bool			IsInResourceDir(const char* pszFile);

	//This function will recurse through all subdirectories of the specified directory
	//and build a list of all files that have one of the extensions
	static void			GetAllFiles(const char* pszStartDir, CMoArray<CString>& FileList, const char** ppszExtensions, uint32 nNumExtensions);

	//This function will recurse through all subdirectories of the specified directory
	//and build a list of all level files
	static void			GetAllWorldFiles(const char* pszStartDir, CMoArray<CString>& LevelList);

private:

	CFileUtils()		{}
};


#endif
