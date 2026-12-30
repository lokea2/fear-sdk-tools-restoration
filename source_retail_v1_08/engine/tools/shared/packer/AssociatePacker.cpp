#include "AssociatePacker.h"
#include "IPackerImpl.h"
#include "ltinteger.h"
#include <io.h>
#include <string.h>
#include <windows.h>

//function prototype to call into the DLL and see if it is the chosen one...
typedef IPackerImpl* (*AssociatePackerFN)(const char*);

static IPackerImpl* IsAssociatedPacker(const char* pszDLLName, const char* pszFilename, HMODULE& hPackerModule)
{
	//first off, load in the dll
	hPackerModule = LoadLibrary(pszDLLName);

	//make sure it worked
	if(!hPackerModule)
		return NULL;

	//load in the function
	AssociatePackerFN AssociateFn = (AssociatePackerFN)GetProcAddress(hPackerModule, "AssociatePacker");

	//see if it worked
	if(AssociateFn == NULL)
	{
		FreeLibrary(hPackerModule);
		hPackerModule = NULL;
		return NULL;
	}

	//call the function see what it returns
	IPackerImpl* pRV = AssociateFn(pszFilename);

	return pRV;
}

static IPackerImpl* AssociatePackerInDir(const char* pszFilename, const char* pszDirectory, HMODULE& hPackerModule)
{
	//build up our base directory (mainly the original directory, but ensuring a slash on
	//the end
	char pszFinalDir[MAX_PATH];
	strcpy(pszFinalDir, pszDirectory);
	uint32 nStrLen = strlen(pszFinalDir);
	if((nStrLen > 0) && (pszFinalDir[nStrLen - 1] != '\\') && (pszFinalDir[nStrLen - 1] != '/'))
	{
		strcat(pszFinalDir, "\\");
	}

	//build our extension
	char pszFilter[MAX_PATH];
	strcpy(pszFilter, pszFinalDir);
	strcat(pszFilter, "*.dll");

	//now run through the directory checking the files
	struct _finddata_t FileInfo;

	//find the first file
	long hFile = _findfirst(pszFilter, &FileInfo);

	//a buffer to build the DLL name
	char pszDLLName[MAX_PATH];

	if(hFile != -1L)
	{
		do
		{
			//build the DLL name
			strcpy(pszDLLName, pszFinalDir);
			strcat(pszDLLName, FileInfo.name);

			//see if this DLL is the packer we have been looking for
			IPackerImpl* pRV = IsAssociatedPacker(pszDLLName, pszFilename, hPackerModule);
			if(pRV)
			{
				_findclose(hFile);
				return pRV;
			}
		}
		while(_findnext( hFile, &FileInfo ) == 0);

		//close the file
		_findclose(hFile);
	}

	return NULL;
}


IPackerImpl* AssociatePacker(const char* pszFilename, const char* pszDirectory, HMODULE& hPackerModule)
{
	hPackerModule = NULL;

	if(pszDirectory)
	{
		IPackerImpl* pPacker = AssociatePackerInDir(pszFilename, pszDirectory, hPackerModule);
		if(pPacker)
			return pPacker;
	}

	return AssociatePackerInDir(pszFilename, ".\\packers", hPackerModule);
}
