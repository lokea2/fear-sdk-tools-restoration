#include "bdefs.h"
#include "dedit.h"
#include "FileUtils.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "resourceextensions.h"
#include <io.h>
#include <direct.h>

//determines if the specified file exists, returns true if it does
bool CFileUtils::DoesFileExist(const char* pszFile)
{
	//see if we can open it
	CFile TestOpen;
	if(TestOpen.Open(pszFile, CFile::modeRead))
	{
		TestOpen.Close();
		return true;
	}

	return false;
}


//gets the extension of a file (without the .)
CString CFileUtils::GetExtension(const char* pszFile)
{
	CString sDir(pszFile);

	int nPos = sDir.ReverseFind('.');

	if(nPos != -1)
	{
		//found a match
		return sDir.Mid(nPos + 1);
	}

	//no match
	sDir = "";
	return sDir;
}

//ensures that the filename is valid (handles slash conversion, etc)
void CFileUtils::EnsureValidFileName(CString& sFile)
{
	sFile.Replace('/', '\\');
	sFile.TrimLeft();
	sFile.TrimRight();
}

//determines if the specified file is in the resource directory of the project
bool CFileUtils::IsInResourceDir(const char* pszFile)
{
	CString sBase = GetProject()->m_BaseProjectDir + '\\';

	CString sFile(pszFile);
	sFile.Replace('/', '\\');
	sFile.TrimLeft();
	sFile.TrimRight();

	if(sFile.GetLength() < sBase.GetLength())
		return false;

	if(sFile.Left(sBase.GetLength()).CompareNoCase(sBase) == 0)
		return true;

	return false;
}

//gets the full path of a file in the project
CString CFileUtils::GetFullPath(const char* pszFile)
{
	CString sFile(pszFile);
	EnsureValidFileName(sFile);
	sFile.TrimLeft('\\');

	return GetProject()->m_BaseProjectDir + '\\' + sFile;
}

//gets the path of a file in the project relative to its resource directory
CString CFileUtils::GetRelativePath(const char* pszFile)
{
	CString sFile(pszFile);
	EnsureValidFileName(sFile);

	if(IsInResourceDir(sFile))
	{
		CString sBase = GetProject()->m_BaseProjectDir + '\\';
		return sFile.Mid(sBase.GetLength());
	}

	return sFile;
}

//This function will recurse through all subdirectories of the specified directory
//and build a list of all files that have one of the extensions
void CFileUtils::GetAllFiles(const char* pszStartDir, CMoArray<CString>& FileList, const char** ppszExtensions, uint32 nNumExtensions)
{
	//setup the root directory string
	CString sRootDir(pszStartDir);
	EnsureValidFileName(sRootDir);
	sRootDir.TrimRight("\\");
	sRootDir += '\\';

	CString sSearch = sRootDir + "*";

	//get the file list
	_finddata_t FileData;

	long SearchHandle = _findfirst(sSearch, &FileData);

	if(SearchHandle != -1)
	{
		do
		{
			//see if this file is a directory
			if(FileData.attrib & _A_SUBDIR)
			{
				//make sure that this isn't the . or .. directories
				if(!LTStrEquals(FileData.name, ".") && !LTStrEquals(FileData.name, ".."))
				{
					//we need to recurse
					GetAllFiles(sRootDir + FileData.name, FileList, ppszExtensions, nNumExtensions);
				}
			}
			else
			{
				//see if this file has one of the extensions
				for(uint32 nCurrExt = 0; nCurrExt < nNumExtensions; nCurrExt++)
				{
					if(CResExtUtil::IsFileOfType(FileData.name, ppszExtensions[nCurrExt]))
					{
						FileList.Add(sRootDir + FileData.name);
						break;
					}
				}
			}
		}
		while(_findnext(SearchHandle, &FileData) != -1);
	}
}

//This function will recurse through all subdirectories of the specified directory
//and build a list of all level files
void CFileUtils::GetAllWorldFiles(const char* pszStartDir, CMoArray<CString>& LevelList)
{
	const char* ppszExtensions[] = { RESEXT_WORLD_COMPRESSED, RESEXT_WORLD_UNCOMPRESSED };
	GetAllFiles(pszStartDir, LevelList, ppszExtensions, LTARRAYSIZE(ppszExtensions));
}
