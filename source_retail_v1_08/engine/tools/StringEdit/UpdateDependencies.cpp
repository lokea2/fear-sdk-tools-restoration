#include "stdafx.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "UpdateDependencies.h"
#include "resourceextensions.h"

static bool UpdateDependency(const wchar_t* pszFileName)
{
	theApp.OpenDocumentFile(pszFileName);

	wchar_t szDependency[512];
	LTStrCpy(szDependency, pszFileName, 512);
	CResExtUtil::SetFileExtension(szDependency, 512, RESEXT_UNICODE(RESEXT_STRINGEDIT_DEPENDENCY_COMPRESSED));

	CFrameWnd* pFrame = (CFrameWnd*)AfxGetMainWnd();
	if(!pFrame)
		return false;

	CStringEditDoc* pDoc = (CStringEditDoc*)pFrame->GetActiveDocument();
	if(!pDoc)
		return false;

	return pDoc->SaveDependencies(szDependency);
}

bool UpdateDependencies(const wchar_t* pszDirectory)
{
	CString sDirectory(pszDirectory);

	if(sDirectory.GetAt(sDirectory.GetLength() - 1) == L'\\')
		sDirectory.Delete(sDirectory.GetLength() - 1);

	CFileFind Finder;
	BOOL bFound = Finder.FindFile(sDirectory + L"\\*.*");
	while(bFound)
	{
		bFound = Finder.FindNextFile();

		if(Finder.IsDots())
			continue;

		if(Finder.IsDirectory())
		{
			if(!UpdateDependencies(Finder.GetFilePath()))
				return false;
		}
		else if(CResExtUtil::IsFileOfType((LPCTSTR)Finder.GetFilePath(), RESEXT_UNICODE(RESEXT_STRINGEDIT_SOURCE)))
		{
			if(!UpdateDependency(Finder.GetFilePath()))
				return false;
		}
	}

	Finder.Close();
	return true;
}
