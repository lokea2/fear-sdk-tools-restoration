// UpdateModels.cpp: loads and saves all models of a directory
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "modeledit.h"
#include "modeleditdlg.h"
#include "updatemodels.h"
#include "resourceextensions.h"

static bool UpdateModel(LPCTSTR pszFileName)
{
	CModelEditDlg* pDlg = (CModelEditDlg*)AfxGetApp()->GetMainWnd();
	if(!pDlg)
		return false;

	if(pDlg->DoLoadModel(pszFileName, TRUE))
		pDlg->DoSave(pszFileName);

	return true;
}

bool UpdateModels(LPCTSTR pszDirectory)
{
	CString sDirectory(pszDirectory);

	if(sDirectory.GetAt(sDirectory.GetLength() - 1) == '\\')
		sDirectory.Delete(sDirectory.GetLength() - 1);

	CFileFind Finder;
	BOOL bFound = Finder.FindFile(sDirectory + "\\*.*");
	while(bFound)
	{
		bFound = Finder.FindNextFile();

		if(Finder.IsDots())
			continue;

		if(Finder.IsDirectory())
		{
			if(!UpdateModels(Finder.GetFilePath()))
				return false;
		}
		else if(CResExtUtil::IsFileOfType((LPCTSTR)Finder.GetFilePath(), RESEXT_MODEL_COMPRESSED) ||
				CResExtUtil::IsFileOfType((LPCTSTR)Finder.GetFilePath(), RESEXT_MODEL_UNCOMPRESSED))
		{
			if(!UpdateModel(Finder.GetFilePath()))
				return false;
		}
	}

	Finder.Close();
	return true;
}
