// The manager of the database: opening and closing. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditRecord.h"
#include "GDBEdit.h"
#include "MainFrm.h"
#include "RecordFrame.h"
#include "UndoMgr.h"
#include <atlbase.h>
#include "ltstrutils.h"
#include "resourceextensions.h"

void CGDBEditMgr::DeleteCategoryRecords(CGDBEditCategory* pCategory)
{
	for (int i = (int)pCategory->m_aRecords.size() - 1; i >= 0; --i)
		DeleteRecord(pCategory->m_aRecords[i], false);
	for (int i = (int)pCategory->m_aCategories.size() - 1; i >= 0; --i)
		DeleteCategoryRecords(pCategory->m_aCategories[i]);
}

bool CGDBEditMgr::Close()
{
	if (!(theApp.m_dwFlags & OPTION_QUIET_CLOSE) && (m_bModified == true || !g_UndoMgr.m_UndoList.empty()))
	{
		switch (((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Save changes to this database?", L"Save Changes", MB_YESNOCANCEL | MB_ICONQUESTION))
		{
		case IDCANCEL:
			return false;
		case IDYES:
			((CMainFrame*)AfxGetMainWnd())->OnSaveDatabase();
			break;
		}
	}
	Notify(GDBEDIT_NOTIFY_CLOSING, NULL);
	m_bModified = false;
	g_UndoMgr.Clear();
	CRecordFrame::CloseAll();
	for (int i = (int)m_aCategories.size() - 1; i >= 0; --i)
		DeleteCategoryRecords(m_aCategories[i]);
	TCategoryList::iterator itCategoryEnd = m_aCategories.end();
	for (TCategoryList::iterator it = m_aCategories.begin(); it != itCategoryEnd; ++it)
		(*it)->Release();
	m_aCategories.resize(0);
	TSchemaList::iterator itSchemaEnd = m_aSchemas.end();
	for (TSchemaList::iterator it = m_aSchemas.begin(); it != itSchemaEnd; ++it)
		(*it)->Release();
	m_aSchemas.resize(0);
	m_sName.resize(0);
	TermSpecialCategories();
	theApp.m_GDBEditMgr.GetSourceControl().CloseProvider();
	m_Settings.WriteInteger(L"Database", L"Active.Build", m_nBuild);
	SaveSettings();
	m_Settings.Clear();
	m_sDatabaseID.resize(0);
	Notify(GDBEDIT_NOTIFY_CLOSED, NULL);
	return true;
}

// A folder without the slash at its end
static std::wstring RemoveLastSlash(std::wstring sPath)
{
	if (sPath[sPath.length() - 1] == L'\\')
		sPath[sPath.length() - 1] = 0;
	else if (sPath[sPath.length() - 1] == L'/')
		sPath[sPath.length() - 1] = 0;
	return sPath;
}

bool CGDBEditMgr::ReplaceMacros()
{
	if (!m_sPostBuildStep.empty())
	{
		CString sText(m_sPostBuildStep.c_str());
		CString sDir((LPCTSTR)theApp.m_sRuntimeDir);
		sText.Replace(L"%GAMEDIR%", sDir);
		int nPos = sDir.ReverseFind(L'\\');
		if (nPos == -1)
			nPos = sDir.ReverseFind(L'/');
		if (nPos != -1)
			sDir.Delete(nPos, sDir.GetLength());
		sText.Replace(L"%RUNTIMEDIR%", sDir);
		sText.Replace(L"%TOOLSDIR%", RemoveLastSlash(m_sToolsDir).c_str());
		OLECHAR szProvider[48];
		::StringFromGUID2(GUID(theApp.m_GDBEditMgr.GetSourceControl().m_ProviderID), szProvider, 48);
		sText.Replace(L"%SOURCECONTROLPROVIDER%", szProvider);
		sText.Replace(L"%SOURCECONTROLDATABASE%", theApp.m_GDBEditMgr.GetSourceControl().m_sDatabase.c_str());
		sText.Replace(L"%SILENT%", theApp.m_bSilent ? L"1" : L"0");
		m_sPostBuildStep = sText;
	}
	return true;
}

bool CGDBEditMgr::LocateProjectDir(const wchar_t* szFileName)
{
	if (!LocateProject(szFileName, m_ProjectDirInfo, true))
		return false;
	CLSID Provider;
	::CLSIDFromString(CComBSTR(m_ProjectDirInfo.GetSourceControlProvider()), &Provider);
	m_SourceControl.m_ProviderID = Provider;
	m_SourceControl.m_sDatabase = m_ProjectDirInfo.GetSourceControlDatabase();
	theApp.SetRuntimeDir(m_ProjectDirInfo.GetResourceRoot());
	return true;
}

void CGDBEditMgr::LoadCategoryTree(CString sPath, CGDBEditCategory* pParent)
{
	bool bMissing = ::GetFileAttributes(sPath + L"gdb.category") == INVALID_FILE_ATTRIBUTES;
	if (!bMissing)
	{
		CGDBEditCategory* pCategory = LoadCategory(sPath + L"gdb.category", pParent);
		if (pCategory)
			LoadCategories(sPath, pCategory);
	}
}

void CGDBEditMgr::LoadCategories(CString sPath, CGDBEditCategory* pParent)
{
	CString sSeparator;
	if (wcsrchr(sPath, L'\\'))
		sSeparator = L"\\";
	else
		sSeparator = L"/";
	CFileFind Find;
	BOOL bFound = Find.FindFile(sPath + L"*.*");
	while (bFound)
	{
		bFound = Find.FindNextFile();
		if (!Find.IsDots())
		{
			CString sFile = Find.GetFilePath();
			if (Find.IsDirectory())
				LoadCategoryTree(sFile + sSeparator, pParent);
		}
	}
	Find.Close();
}

void CGDBEditMgr::LoadSchemas(CString sPath)
{
	wchar_t szExtension[] = L"schema";
	CString sSeparator;
	if (wcsrchr(sPath, L'\\'))
		sSeparator = L"\\";
	else
		sSeparator = L"/";
	CFileFind Find;
	BOOL bFound = Find.FindFile(sPath + L"*.*");
	while (bFound)
	{
		bFound = Find.FindNextFile();
		if (!Find.IsDots())
		{
			CString sFile = Find.GetFilePath();
			if (Find.IsDirectory())
				LoadSchemas(sFile + sSeparator);
			else if (CResExtUtil::IsFileOfType((const wchar_t*)sFile, (const wchar_t*)szExtension))
				LoadSchema(sFile);
		}
	}
	Find.Close();
}

void CGDBEditMgr::LoadRecords(CGDBEditCategory* pCategory)
{
	wchar_t szExtension[] = L"record";
	wchar_t szDir[256];
	_wsplitpath(pCategory->GetFileName(), NULL, szDir, NULL, NULL);
	CString sPath(szDir);
	CFileFind Find;
	BOOL bFound = Find.FindFile(sPath + L"*.*");
	while (bFound)
	{
		bFound = Find.FindNextFile();
		if (!Find.IsDirectory())
		{
			CString sFile = Find.GetFilePath();
			if (CResExtUtil::IsFileOfType((const wchar_t*)sFile, (const wchar_t*)szExtension))
				LoadRecord(sFile, pCategory);
		}
	}
	Find.Close();
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		LoadRecords(pCategory->m_aCategories[i]);
}

void CGDBEditMgr::ConnectHierarchalData(CGDBEditCategory* pParent)
{
#line 594
	LTASSERT(pParent, "Invalid category pointer");
	if (!pParent)
		return;
	for (uint32 i = 0; i < pParent->m_aRecords.size(); ++i)
	{
		CGDBEditRecord* pRecord = pParent->m_aRecords[i];
		if (pRecord)
			pRecord->ResolveParentRecord();
	}
	for (uint32 i = 0; i < pParent->m_aCategories.size(); ++i)
		ConnectHierarchalData(pParent->m_aCategories[i]);
}

void CGDBEditMgr::UpdateHierarchalData(CGDBEditCategory* pParent)
{
#line 615
	LTASSERT(pParent, "Invalid category pointer");
	if (!pParent)
		return;
	for (uint32 i = 0; i < pParent->m_aRecords.size(); ++i)
	{
		CGDBEditRecord* pRecord = pParent->m_aRecords[i];
		if (pRecord && !pRecord->m_pParentRecord)
			pRecord->ReloadReferences();
	}
	for (uint32 i = 0; i < pParent->m_aCategories.size(); ++i)
		UpdateHierarchalData(pParent->m_aCategories[i]);
}

void CGDBEditMgr::ResolveSchemas()
{
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (!m_aSchemas[i]->ResolveParent())
		{
			CString sText;
			sText.Format(L"Failed to find schema '%s'.  This schema is specified as the parent of schema '%s'.", m_aSchemas[i]->GetParentName(), m_aSchemas[i]->GetName());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Find Schema Failed", MB_ICONERROR);
		}
	}
}

// Removes ".." and the folder before it
static bool RemoveParentDir(std::vector<std::wstring>& aParts, int& nIndex)
{
	if (LTStrIEquals(aParts[nIndex].c_str(), L".."))
	{
		aParts.erase(aParts.begin() + nIndex--);
		if (nIndex >= 0)
		{
			RemoveParentDir(aParts, nIndex);
			if (nIndex >= 0)
			{
				aParts.erase(aParts.begin() + nIndex--);
			}
		}
		return true;
	}
	return false;
}

bool CGDBEditMgr::ResolvePath(const wchar_t* szPath, std::wstring& sResult)
{
	std::wstring sSeparator(L"/");
	if (wcschr(szPath, L'\\'))
		sSeparator = L"\\";
	wchar_t szDrive[4];
	wchar_t szDir[1024];
	wchar_t szFile[256];
	wchar_t szExt[256];
	_wsplitpath(szPath, szDrive, szDir, szFile, szExt);
	std::vector<std::wstring> aParts;
	wchar_t szDelimiters[] = L"\\/";
	wchar_t* szPart = wcstok(szDir, szDelimiters);
	while (szPart)
	{
		aParts.push_back(szPart);
		szPart = wcstok(NULL, szDelimiters);
	}
	for (int nIndex = (int)aParts.size() - 1; nIndex >= 0; )
	{
		if (LTStrIEquals(aParts[nIndex].c_str(), L"."))
		{
			aParts.erase(aParts.begin() + nIndex--);
		}
		else if (!RemoveParentDir(aParts, nIndex))
			--nIndex;
	}
	sResult = szDrive + sSeparator;
	for (uint32 i = 0; i < aParts.size(); ++i)
		sResult += aParts[i] + sSeparator;
	sResult += szFile;
	sResult += szExt;
	return true;
}

bool CGDBEditMgr::ReadDatabaseFile(const wchar_t* szFileName)
{
	CUnicodeFileParse_ReadOnly File;
	File.Import(szFileName);
	m_nVersion = File.ReadInteger(L"General", L"Version");
	if (!File.ReadString(L"General", L"Name", m_sName))
		m_sName = L"Unknown Database";
	if (!File.ReadString(L"General", L"Build", m_sPackedFile))
		m_sPackedFile = L"Database.Gamdb00p";
	if (!File.ReadString(L"Overrides", L"Database", m_sOverridesFile))
		m_sOverridesFile = L"MPCustomizations.txt";
	if (!File.ReadString(L"Overrides", L"Constraints", m_sConstraintsFile))
		m_sConstraintsFile = L"DBConstraints.dat";
	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	_wsplitpath(szFileName, szDrive, szDir, NULL, NULL);
	std::wstring sStringDatabase;
	if (File.ReadString(L"General", L"StringDatabase", sStringDatabase))
	{
		std::wstring sPath;
		sPath += szDrive;
		sPath += szDir;
		sPath += sStringDatabase.c_str();
		std::wstring sResult;
		ResolvePath(sPath.c_str(), sResult);
		m_sStringDatabase = sResult;
	}
	else
		m_sStringDatabase.resize(0);
	if (File.ReadString(L"General", L"PostBuildStep", m_sPostBuildStep))
	{
		std::wstring sPath = m_sToolsDir + m_sPostBuildStep;
		std::wstring sResult;
		ResolvePath(sPath.c_str(), sResult);
		m_sPostBuildStep = sResult;
	}
	else
		m_sPostBuildStep.resize(0);
	std::wstring sPackedFile;
	std::wstring sPackedPath(m_sDirectory);
	sPackedPath += m_sPackedFile.c_str();
	ResolvePath(sPackedPath.c_str(), sPackedFile);
	m_sPackedFile = sPackedFile.c_str();
	std::wstring sOverridesFile;
	std::wstring sOverridesPath(m_sDirectory);
	sOverridesPath += m_sOverridesFile.c_str();
	ResolvePath(sOverridesPath.c_str(), sOverridesFile);
	m_sOverridesFile = sOverridesFile.c_str();
	std::wstring sConstraintsFile;
	std::wstring sConstraintsPath(m_sDirectory);
	sConstraintsPath += m_sConstraintsFile.c_str();
	ResolvePath(sConstraintsPath.c_str(), sConstraintsFile);
	m_sConstraintsFile = sConstraintsFile.c_str();
	if (!File.ReadString(L"General", L"Database", m_sDatabaseID))
		return false;
	CLSID DatabaseID;
	if (FAILED(::CLSIDFromString(CComBSTR(m_sDatabaseID.c_str()), &DatabaseID)))
		return false;
	::CLSIDFromString(CComBSTR(m_sDatabaseID.c_str()), &m_DatabaseID);
	ReplaceMacros();
	SetBuild(GetBuildNumber(NULL));
	return true;
}

bool CGDBEditMgr::Open(const wchar_t* szFileName)
{
	if (!Close())
		return false;
	theApp.m_dwFlags |= OPTION_LOADING;
	OnOpening1();
	OnOpening2();
	m_sDirectory = szFileName;
	m_sFileName = szFileName;
	Notify(GDBEDIT_NOTIFY_OPENING, NULL);
	std::wstring::size_type nPos = m_sDirectory.find_last_of(L'\\');
	if (nPos == std::wstring::npos)
		nPos = m_sDirectory.find_last_of(L'/');
	if (nPos != std::wstring::npos)
		m_sDirectory.erase(nPos + 1);
	if (!LocateProjectDir(szFileName))
	{
		CString sText;
		sText.Format(L"Failed to locate the locator file (*.proj00) for the following project.  The project could not be loaded.\n\n%s", szFileName);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Project Error", MB_ICONERROR);
		Close();
		Notify(GDBEDIT_NOTIFY_OPENED, NULL);
		theApp.m_dwFlags &= ~OPTION_LOADING;
		return false;
	}
	if (!ReadDatabaseFile(szFileName))
	{
		CString sText;
		sText.Format(L"The following file is not a valid game database root file (*.Gamdb00s) or the file may be corrupt\n\n%s", szFileName);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Game Database Root File", MB_ICONERROR);
		Close();
		Notify(GDBEDIT_NOTIFY_OPENED, NULL);
		theApp.m_dwFlags &= ~OPTION_LOADING;
		return false;
	}
	while (!theApp.m_GDBEditMgr.GetSourceControl().Init())
	{
		bool bDone = false;
		switch (((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to initialize source control integration.", L"Source Control Integration", MB_ABORTRETRYIGNORE | MB_ICONERROR))
		{
		case IDABORT:
			Close();
			Notify(GDBEDIT_NOTIFY_OPENED, NULL);
			theApp.m_dwFlags &= ~OPTION_LOADING;
			return false;
		case IDRETRY:
			break;
		default:
			bDone = true;
			break;
		}
		if (bDone)
			break;
	}
	MSG Msg;
	while (::PeekMessage(&Msg, NULL, 0, 0, PM_REMOVE))
	{
		::TranslateMessage(&Msg);
		::DispatchMessage(&Msg);
	}
	CWaitCursor WaitCursor;
	LoadSettings();
	m_Settings.WriteString(L"General", L"Database", m_sName.c_str());
	LoadBuild();
	Notify(GDBEDIT_NOTIFY_LOADING_SCHEMAS, NULL);
	LoadSchemas(m_sDirectory.c_str());
	ResolveSchemas();
	Notify(GDBEDIT_NOTIFY_LOADED_SCHEMAS, NULL);
	Notify(GDBEDIT_NOTIFY_LOADING_CATEGORIES, NULL);
	LoadCategories(m_sDirectory.c_str(), NULL);
	Notify(GDBEDIT_NOTIFY_LOADED_CATEGORIES, NULL);
	Notify(GDBEDIT_NOTIFY_LOADING_RECORDS, NULL);
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		LoadRecords(m_aCategories[i]);
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		ConnectHierarchalData(m_aCategories[i]);
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		UpdateHierarchalData(m_aCategories[i]);
	Notify(GDBEDIT_NOTIFY_LOADED_RECORDS, NULL);
	theApp.m_GDBEditMgr.GetSourceControl().Refresh();
	Notify(GDBEDIT_NOTIFY_SOURCE_CONTROL, NULL);
	Notify(GDBEDIT_NOTIFY_OPENED, NULL);
	if (!(theApp.m_dwFlags & OPTION_ALL_BUILDS) || m_Settings.ReadBoolean(L"Database", L"Use.Game.Build"))
		SetBuild(GetBuildNumber(NULL));
	theApp.m_dwFlags &= ~OPTION_LOADING;
	return true;
}
