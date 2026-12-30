//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// ResourceMgr.cpp: implementation of the CResourceMgr class.
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "dedit.h"
#include "resourcemgr.h"
#include "editprojectmgr.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CResourceMgr::CResourceMgr()
{

}

CResourceMgr::~CResourceMgr()
{

}


//------------------------------------------------------------------------------------------
//
//  CResourceMgr::CreateDir
//
//  Purpose:	Creates a directory
//
//------------------------------------------------------------------------------------------
BOOL CResourceMgr::CreateDir( CString path, resource_type resType )
{
	CString fullPath, fullDirPath, fullName;	
	FILE *fp;

	CStringArray fileNameArray;

	switch( resType )
	{
		case RESTYPE_MODEL:
			fileNameArray.Add("DirTypeModels");
			break;

		case RESTYPE_SOUND:
			fileNameArray.Add("DirTypeSounds");
			break;

		case RESTYPE_TEXANIM:
			fileNameArray.Add("DirTypeTexAnim");
			break;

		case RESTYPE_TEXTURE:
			fileNameArray.Add("DirTypeTextures");
			break;

		case RESTYPE_WORLD:
			fileNameArray.Add("DirTypeWorlds");
			break;

		case RESTYPE_PROJECT:
			fileNameArray.Add("DirTypeProject");
			break;

		case RESTYPE_PREFAB:
			fileNameArray.Add("DirTypeWorlds");
			fileNameArray.Add("DirTypePrefabs");
			break;

		case RESTYPE_MATERIAL:
			fileNameArray.Add("DirTypeMaterials");
			break;

		case RESTYPE_SPECIALEFFECT:
			fileNameArray.Add("DirTypeSpecialEffects");
			break;

		default:			
			break;
	}

	fullDirPath = dfm_GetFullFilename(GetFileMgr(), path);
	if( !CreateDirectory(fullDirPath, NULL) )
	{
		if (GetLastError() != ERROR_ALREADY_EXISTS)
		{
			CString str;
			str.FormatMessage( IDS_UNABLETOCREATEDIR, fullDirPath );
			AfxGetMainWnd()->MessageBox( str, AfxGetAppName(), MB_OK );
			return FALSE;
		}
	}

	if( fileNameArray.GetSize() > 0 )
	{
		int i;
		for (i=0; i < fileNameArray.GetSize(); i++)
		{
			fullName = dfm_BuildName( path, fileNameArray[i] );
			fullPath = dfm_GetFullFilename( GetFileMgr(), fullName );

			if( fp = fopen( (LPCTSTR)fullPath, "wb") )
				fclose(fp);
			else
				return FALSE;
		}
	}

	return TRUE;
}


BOOL DoesDirHaveFile(const CString& path, const char *pName)
{
	CString testDir = dfm_BuildName(path, pName);
	return dfm_DoesFileExist(GetFileMgr(), testDir);
}


BOOL CResourceMgr::IsDirType(CString path, resource_type resType)
{
	switch( resType )
	{
		case RESTYPE_MODEL:
			return DoesDirHaveFile(path, "DirTypeModels");

		case RESTYPE_SOUND:
			return DoesDirHaveFile(path, "DirTypeSounds");

		case RESTYPE_TEXANIM:
			return DoesDirHaveFile(path, "DirTypeTexAnim");

		case RESTYPE_TEXTURE:
			return DoesDirHaveFile(path, "DirTypeTextures");

		case RESTYPE_WORLD:
			return DoesDirHaveFile(path, "DirTypeWorlds");

		case RESTYPE_PROJECT:
			return DoesDirHaveFile(path, "DirTypeProject");

		case RESTYPE_PREFAB:
			return DoesDirHaveFile(path, "DirTypePrefabs");

		case RESTYPE_MATERIAL:
			return DoesDirHaveFile(path, "DirTypeMaterials");

		case RESTYPE_SPECIALEFFECT:
			return DoesDirHaveFile(path, "DirTypeSpecialEffects");

		case RESTYPE_IGNORE:
			return DoesDirHaveFile(path, "DirTypeIgnore");
	}

	return FALSE;
}


