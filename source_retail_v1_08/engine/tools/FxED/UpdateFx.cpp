//------------------------------------------------------------------
//
//   MODULE  : UPDATEFX.CPP
//
//   PURPOSE : Loads and saves the effect files of a directory
//
//   The names of this file and of the function are ours.
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "SpellEd.h"
#include "UpdateFx.h"
#include "resourceextensions.h"

static bool UpdateFxFile(const char *sFilename)
{
	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
	if (!pApp)
		return false;

	if (pApp->LoadSpells(sFilename))
		pApp->OnFileSave();
	return true;
}

bool UpdateFxDirectory(const char *sDirectory)
{
	CString sDir(sDirectory);
	if (sDir.GetAt(sDir.GetLength() - 1) == '\\')
		sDir.Delete(sDir.GetLength() - 1);

	CFileFind Finder;
	BOOL bFound = Finder.FindFile(sDir + "\\*.*");
	while (bFound)
	{
		bFound = Finder.FindNextFile();
		if (Finder.IsDots())
			continue;

		if (Finder.IsDirectory())
		{
			if (!UpdateFxDirectory(Finder.GetFilePath()))
				return false;
		}
		else if (CResExtUtil::IsFileOfType((LPCTSTR)Finder.GetFilePath(), "Fx00a") ||
			CResExtUtil::IsFileOfType((LPCTSTR)Finder.GetFilePath(), "Fx00c"))
		{
			if (!UpdateFxFile(Finder.GetFilePath()))
				return false;
		}
	}

	Finder.Close();
	return true;
}
