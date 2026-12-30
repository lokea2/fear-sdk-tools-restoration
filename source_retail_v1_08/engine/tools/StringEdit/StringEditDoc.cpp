//------------------------------------------------------------------
// StringEditDoc.cpp
//
// The document of the string editor. (Names that no assert gives are reconstructed.)
//------------------------------------------------------------------
#include "stdafx.h"
#include "bdefs.h"
#include "StringEditDoc.h"
#include "StringEditTransfer.h"
#include "StringEditCreatorMgr.h"
#include "MFCUtil.h"
#include "SharedSourceControlMgr.h"
#include "AssetLibrarySource.h"
#include "resourceextensions.h"
#include "ltamgr.h"
#include "sys/win/mpstrconv.h"
#include "streamsim_fear.h"
#include "iltoutstream.h"
#include <algorithm>
#include <shlobj.h>

#define FILTER_DIFFERENCE_ALL		L"[Difference - All]"
#define FILTER_DIFFERENCE_NEW		L"[Difference - New]"
#define FILTER_DIFFERENCE_DELETED	L"[Difference - Deleted]"
#define FILTER_DIFFERENCE_CHANGED	L"[Difference - Changed]"

IMPLEMENT_DYNCREATE(CStringEditDoc, CDocument)

BEGIN_MESSAGE_MAP(CStringEditDoc, CDocument)
END_MESSAGE_MAP()

// A command that runs after a database was compiled
struct SPostBuildStep
{
	SPostBuildStep(const wchar_t* wszCommand, const wchar_t* wszTitle, const wchar_t* wszDirectory) :
		m_sCommand(wszCommand), m_sTitle(wszTitle), m_sDirectory(wszDirectory)	{}

	std::wstring	m_sCommand;
	std::wstring	m_sTitle;
	std::wstring	m_sDirectory;
};

static UINT PostBuildThread(LPVOID pParam)
{
	SPostBuildStep* pStep = (SPostBuildStep*)pParam;

	STARTUPINFO StartupInfo = { 0 };
	StartupInfo.cb = sizeof(StartupInfo);
	StartupInfo.dwFlags = STARTF_USESHOWWINDOW;
	LPWSTR szTitle = (LPWSTR)pStep->m_sTitle.c_str();
	StartupInfo.lpTitle = szTitle;
	StartupInfo.wShowWindow = SW_SHOW;

	PROCESS_INFORMATION ProcessInfo = { 0 };

	bool bResult = (CreateProcess(NULL, (LPWSTR)pStep->m_sCommand.c_str(), NULL, NULL, FALSE, 0, NULL, pStep->m_sDirectory.c_str(), &StartupInfo, &ProcessInfo) == TRUE);
	if(!bResult)
	{
		CString sMessage;
		sMessage.Format(L"Failed to execute %s.", pStep->m_sTitle.c_str());
		AfxGetMainWnd()->MessageBox(sMessage, pStep->m_sTitle.c_str(), MB_OK | MB_ICONERROR);
		return (UINT)-1;
	}

	WaitForSingleObject(ProcessInfo.hProcess, INFINITE);

	DWORD nExitCode = 0;
	if(!GetExitCodeProcess(ProcessInfo.hProcess, &nExitCode))
	{
		CString sMessage;
		sMessage.Format(L"%s operation failed", pStep->m_sTitle.c_str());
		AfxGetMainWnd()->MessageBox(sMessage, pStep->m_sTitle.c_str(), MB_OK | MB_ICONERROR);
	}

	if(nExitCode != 0)
	{
		CString sMessage;
		sMessage.Format(L"%s operation failed with exit code: %d", pStep->m_sTitle.c_str(), nExitCode);
		AfxGetMainWnd()->MessageBox(sMessage, pStep->m_sTitle.c_str(), MB_OK | MB_ICONERROR);
	}

	CloseHandle(ProcessInfo.hThread);
	CloseHandle(ProcessInfo.hProcess);

	delete pStep;
	return 0;
}

SStringValue& SStringValue::operator=(const wchar_t* wszValue)
{
	m_sValue = wszValue;
	return *this;
}

bool SStringColumn::SetType(const wchar_t* wszType)
{
	if(LTStrIEquals(wszType, L"Text"))
		m_eType = TYPE_TEXT;
	else if(LTStrIEquals(wszType, L"Memo"))
		m_eType = TYPE_MEMO;
	else if(LTStrIEquals(wszType, L"Enum"))
		m_eType = TYPE_ENUM;
	else if(LTStrIEquals(wszType, L"File"))
		m_eType = TYPE_FILE;
	else if(LTStrIEquals(wszType, L"Sound"))
		m_eType = TYPE_SOUND;
	else
		return false;

	return true;
}

void SFilterCriteria::SetOperator(const wchar_t* wszOperator)
{
	if(LTStrIEquals(wszOperator, L"EqualTo"))
		m_eOperator = OP_EQUAL;
	else if(LTStrIEquals(wszOperator, L"NotEqualTo"))
		m_eOperator = OP_NOTEQUAL;
	else if(LTStrIEquals(wszOperator, L"LessThan"))
		m_eOperator = OP_LESS;
	else if(LTStrIEquals(wszOperator, L"LessThanAndEqualTo"))
		m_eOperator = OP_LESSEQUAL;
	else if(LTStrIEquals(wszOperator, L"GreaterThan"))
		m_eOperator = OP_GREATER;
	else if(LTStrIEquals(wszOperator, L"GreaterThanAndEqualTo"))
		m_eOperator = OP_GREATEREQUAL;
	else if(LTStrIEquals(wszOperator, L"Contains"))
		m_eOperator = OP_CONTAINS;
	else if(LTStrIEquals(wszOperator, L"StartsWith"))
		m_eOperator = OP_STARTSWITH;
	else if(LTStrIEquals(wszOperator, L"EndsWith"))
		m_eOperator = OP_ENDSWITH;
	else
		m_eOperator = OP_EQUAL;
}

static inline bool IsSlash(int nChar)
{
	return (nChar == L'/') || (nChar == L'\\');
}

// Removes the slash at the end of a path
static std::wstring StripTrailingSlash(std::wstring sPath)
{
	if(sPath[sPath.length() - 1] == L'\\')
		sPath[sPath.length() - 1] = L'\0';
	else if(sPath[sPath.length() - 1] == L'/')
		sPath[sPath.length() - 1] = L'\0';
	return sPath;
}

CStringEditDoc::CStringEditDoc() :
	m_nFilter(-1)
{
}

CStringEditDoc::~CStringEditDoc()
{
	Clear();
}

BOOL CStringEditDoc::OnNewDocument()
{
	OnReleaseDocument();

	if(!CDocument::OnNewDocument())
		return FALSE;

	Clear();

	m_sName = L"Untitled";
	m_sVoicePath = L"Voice\\";

	if(!CreateGUID())
		return FALSE;

	std::wstring sSettingsFile;
	if(!GetSettingsFile(sSettingsFile))
		return FALSE;
	m_Settings.Import(sSettingsFile.c_str());

	CString sTitle;
	sTitle.Format(L"%s - StringEdit", m_sName.c_str());
	AfxGetMainWnd()->SetWindowText(sTitle);

	CSharedSourceControlMgr::GetSingleton().Term();
	theApp.m_bReadOnly = false;
	return TRUE;
}

BOOL CStringEditDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
	if(!lpszPathName)
	{
#line 201
		LTASSERT(lpszPathName, "CStringEditDoc::OnOpenDocument");
		return FALSE;
	}

	int32 nExtension = CResExtUtil::GetExtensionIndex(lpszPathName);
	if(nExtension == -1)
		return FALSE;

	IStringEditImporter* pImporter = CStringEditImportMgr::CreateImporter(lpszPathName + nExtension);
	if(!pImporter)
		return FALSE;

	OnReleaseDocument();
	Clear();
	m_sVoicePath = L"Voice\\";

	if(!CDocument::OnOpenDocument(lpszPathName))
	{
		pImporter->Release();
		return OnNewDocument();
	}

	m_bDifference = false;

	LocateProject(lpszPathName, m_ProjectDir, true);
	CSharedSourceControlMgr::GetSingleton().SetProject(m_ProjectDir);

	if(!pImporter->ImportFile(this, lpszPathName, eTransferDefault))
	{
		Clear();
		pImporter->Release();
		return OnNewDocument();
	}

	LoadFilters();

	if(AfxGetMainWnd() && ::IsWindow(AfxGetMainWnd()->GetSafeHwnd()))
	{
		CString sTitle;
		sTitle.Format(L"%s - StringEdit", m_sName.c_str());
		if(theApp.m_bReadOnly)
			sTitle += L" (Read-Only)";
		AfxGetMainWnd()->SetWindowText(sTitle);
	}

	pImporter->Release();

	wchar_t szDrive[_MAX_DRIVE + 1];
	wchar_t szDir[1024];
	_wsplitpath(lpszPathName, szDrive, szDir, NULL, NULL);
	m_sDirectory = szDrive;
	m_sDirectory += szDir;

	ExpandPostBuildStep();
	return TRUE;
}

BOOL CStringEditDoc::OnSaveDocument(LPCTSTR lpszPathName)
{
	if(!lpszPathName)
	{
#line 271
		LTASSERT(lpszPathName, "CStringEditDoc::OnSaveDocument");
		return FALSE;
	}

	LocateProject(lpszPathName, m_ProjectDir, true);
	CSharedSourceControlMgr::GetSingleton().SetProject(m_ProjectDir);

	int32 nExtension = CResExtUtil::GetExtensionIndex(lpszPathName);
	if(nExtension == -1)
	{
		if(!theApp.m_bSilent)
			CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 181, 182, lpszPathName);
		return FALSE;
	}

	IStringEditExporter* pExporter = CStringEditExportMgr::CreateExporter(lpszPathName + nExtension);
	if(!pExporter)
	{
		if(!theApp.m_bSilent)
			CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 181, 182, lpszPathName);
		return FALSE;
	}

	m_SortedItems.clear();
	for(TStringItemMap::iterator it = m_StringItems.begin(); it != m_StringItems.end(); it++)
	{
		SStringItem* pItem = it->second;
		if(pItem)
			m_SortedItems.push_back(SSortedItem(pItem->m_nID, pItem));
	}
	std::sort(m_SortedItems.begin(), m_SortedItems.end());

	if(!pExporter->ExportFile(this, lpszPathName, eTransferDefault, m_bSaveAll))
		return FALSE;

	m_bSaveAll = false;
	SetModifiedFlag(FALSE);
	return TRUE;
}

void CStringEditDoc::OnCloseDocument()
{
	OnReleaseDocument();
	CDocument::OnCloseDocument();
}

BOOL CStringEditDoc::SaveAll()
{
	return CDocument::DoSave(m_strPathName);
}

BOOL CStringEditDoc::OnCompileDocument(LPCTSTR lpszPathName)
{
	if(!lpszPathName)
	{
#line 372
		LTASSERT(lpszPathName, "CStringEditDoc::OnCompileDocument");
		return FALSE;
	}

	CWaitCursor WaitCursor;

	if(!SaveAll())
		return FALSE;

	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	wchar_t szTitle[MAX_PATH];
	wchar_t szExtension[256];
	_wsplitpath(lpszPathName, szDrive, szDir, szTitle, szExtension);

	IStringEditCreatorMgr* pCreatorMgr = LoadStringEditCreatorMgr();
	if(!pCreatorMgr)
		return FALSE;

	int nVoiceColumn = -1;
	TStringColumnList::const_iterator itVoice = std::find(m_Columns.begin(), m_Columns.end(), L"Voice");
	if(itVoice != m_Columns.end())
		nVoiceColumn = itVoice - m_Columns.begin();

	if(nVoiceColumn == -1)
	{
		if(!theApp.m_bSilent && m_bRequireVoice)
		{
			if(CMFCUtil::MessageBox(AfxGetMainWnd(), MB_YESNO | MB_ICONWARNING, 168, 169) == IDNO)
				return FALSE;
		}
	}

	for(uint32 nColumn = 0; nColumn < m_Columns.size(); nColumn++)
	{
		if(!m_Columns[nColumn].m_bCompile)
			continue;

		TStringLanguageList::iterator itLanguage = std::find(m_Languages.begin(), m_Languages.end(), m_Columns[nColumn].m_sName.c_str());
		if(itLanguage == m_Languages.end())
			continue;

		std::wstring sLanguage = itLanguage->m_sName;

		CString sDirectory(szDrive);
		sDirectory += szDir;
		sDirectory += itLanguage->m_sName.c_str();
		CreateDirectory(sDirectory, NULL);

		CString sFile(sDirectory);
		sFile += L"\\";
		sFile += szTitle;
		sFile += szExtension;

		std::string sPackedFile = (const char*)MPW2A(sFile);
		CResExtUtil::SetFileExtension(sPackedFile, RESEXT_STRINGEDIT_PACKED);

		ILTOutStream* pStream = NULL;
		while(!pStream)
		{
			if(!theApp.m_bSilent)
				CSharedSourceControlMgr::GetSingleton().EditFile(MPA2W(sPackedFile.c_str()));

			pStream = OpenOutFile(sPackedFile.c_str());
			if(!pStream)
			{
				if(!theApp.m_bSilent)
				{
					switch(CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ABORTRETRYIGNORE | MB_ICONERROR, 150, 151, sLanguage.c_str(), (const wchar_t*)MPA2W(sPackedFile.c_str())))
					{
					case IDABORT:
						return FALSE;
					case IDRETRY:
						continue;
					}
				}
				else
				{
					theApp.m_hResult = E_FAIL;
					return FALSE;
				}
				break;
			}
		}
		if(!pStream)
			continue;

		HSTRINGEDIT hDatabase = pCreatorMgr->CreateDatabase();
		if(!hDatabase)
		{
			if(theApp.m_bSilent)
			{
				theApp.m_hResult = E_FAIL;
				return FALSE;
			}

			CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 146, 147, sLanguage.c_str());
			continue;
		}

		for(TStringItemMap::iterator it = m_StringItems.begin(); it != m_StringItems.end(); it++)
		{
			SStringItem* pItem = it->second;
			if(!pItem)
				continue;

			if(!pCreatorMgr->AddString(hDatabase, MPW2A(pItem->m_sStringID.c_str()), pItem->m_Values[nColumn].m_sValue.c_str(),
				(nVoiceColumn != -1) ? (const char*)MPW2A(pItem->m_Values[nVoiceColumn].m_sValue.c_str()) : NULL))
			{
				if(theApp.m_bSilent)
				{
					theApp.m_hResult = E_FAIL;
					return FALSE;
				}

				CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 148, 149, sLanguage.c_str(), pItem->m_sStringID.c_str());
			}
		}

		if(!pCreatorMgr->SaveDatabase(hDatabase, pStream))
		{
			if(theApp.m_bSilent)
			{
				theApp.m_hResult = E_FAIL;
				return FALSE;
			}

			CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 152, 153, sLanguage.c_str(), (const wchar_t*)MPA2W(sPackedFile.c_str()));
		}

		pStream->Release();
		pCreatorMgr->ReleaseDatabase(hDatabase);
	}

	std::string sPackedFile = (const char*)MPW2A(lpszPathName);
	CResExtUtil::SetFileExtension(sPackedFile, RESEXT_STRINGEDIT_PACKED);

	if(!theApp.m_bSilent)
		CSharedSourceControlMgr::GetSingleton().EditFile(MPA2W(sPackedFile.c_str()));

	if(!theApp.m_bSilent)
	{
		for(uint32 nFile = 0; nFile < m_PostBuildFiles.size(); nFile++)
			CSharedSourceControlMgr::GetSingleton().EditFile(m_PostBuildFiles[nFile].c_str());
	}

	if(!m_sPostBuildStep.empty())
	{
		SPostBuildStep* pStep = new SPostBuildStep(m_sPostBuildStep.c_str(), L"Post Build Step", theApp.m_sToolsDirectory.c_str());
		AfxBeginThread(PostBuildThread, pStep);
	}

	return TRUE;
}

bool CStringEditDoc::IsValidStringID(const wchar_t* wszStringID)
{
	static wchar_t s_wszValidChars[] =
	{
		L'!', L'@', L'#', L'$', L'%', L'^', L'*', L'(', L')', L'_', L'-', L'+', L'=', L'[', L']', L'{', L'}', L'<', L'>', L'.', L'?', L'|'
	};

	if(!wszStringID)
	{
#line 624
		LTASSERT(wszStringID, "CStringEditDoc::IsValidStringID");
		return false;
	}

	uint32 nLen = LTStrLen(wszStringID);
	if(!nLen)
		return false;
	if(nLen > 64)
		return false;

	for(uint32 nCurr = 0; nCurr < nLen; nCurr++)
	{
		if(!iswalnum(wszStringID[nCurr]))
		{
			uint32 nChar;
			for(nChar = 0; nChar < LTARRAYSIZE(s_wszValidChars); nChar++)
			{
				if(wszStringID[nCurr] == s_wszValidChars[nChar])
					break;
			}
			if(nChar == LTARRAYSIZE(s_wszValidChars))
				return false;
		}
	}

	return true;
}

bool CStringEditDoc::IsUniqueStringID(const wchar_t* wszStringID)
{
	if(!wszStringID)
	{
#line 661
		LTASSERT(wszStringID, "CStringEditDoc::IsUniqueStringID");
		return false;
	}

	CString sLower(wszStringID);
	sLower.MakeLower();

	TStringItemMap::iterator it = m_StringItems.find((const wchar_t*)sLower);
	if((it != m_StringItems.end()) && (LTStrEquals((const wchar_t*)sLower, it->first.c_str())))
		return false;

	return true;
}

bool CStringEditDoc::InsertStringItem(SStringItem* pItem, const wchar_t* wszStringID)
{
#line 680
	LTASSERT(pItem, "CStringEditDoc::InsertStringItem");
	LTASSERT(wszStringID, "CStringEditDoc::InsertStringItem");
	if(!pItem || !wszStringID)
		return false;

	pItem->m_sStringID = wszStringID;

	CString sLower(wszStringID);
	sLower.MakeLower();

	std::pair<TStringItemMap::iterator, bool> Result;
	Result = m_StringItems.insert(TStringItemMap::value_type((const wchar_t*)sLower, pItem));
	if(!Result.second)
		return false;

	for(uint32 nValue = 0; nValue < pItem->m_Values.size(); nValue++)
	{
		if(!pItem->m_Values[nValue].m_sValue.empty())
		{
			m_Columns[nValue].m_bModified = true;
			SetModifiedFlag();
		}
	}

	return true;
}

bool CStringEditDoc::DeleteStringItem(SStringItem* pItem)
{
	if(!pItem)
	{
#line 711
		LTASSERT(pItem, "CStringEditDoc::DeleteStringItem");
		return false;
	}

	CString sLower(pItem->m_sStringID.c_str());
	sLower.MakeLower();

	TStringItemMap::iterator it = m_StringItems.find((const wchar_t*)sLower);
	if((it == m_StringItems.end()) || (it->second != pItem))
		return false;

	m_StringItems.erase(it);

	for(uint32 nValue = 0; nValue < pItem->m_Values.size(); nValue++)
	{
		m_Columns[nValue].m_bModified = true;
		SetModifiedFlag();
	}

	delete pItem;
	return true;
}

BOOL CStringEditDoc::OnImportDocument(LPCTSTR lpszPathName)
{
	if(!lpszPathName)
	{
#line 741
		LTASSERT(lpszPathName, "CStringEditDoc::OnImportDocument");
		return FALSE;
	}

	int32 nExtension = CResExtUtil::GetExtensionIndex(lpszPathName);
	if(nExtension == -1)
		return FALSE;

	IStringEditImporter* pImporter = CStringEditImportMgr::CreateImporter(lpszPathName + nExtension);
	if(!pImporter)
		return FALSE;

	m_bDifference = false;
	if(!pImporter->ImportFile(this, lpszPathName, eTransferInteractive))
	{
		pImporter->Release();
		return FALSE;
	}

	pImporter->Release();
	UpdateAllViews(NULL, UPDATEHINT_REFILL);
	return TRUE;
}

BOOL CStringEditDoc::OnExportDocument(LPCTSTR lpszPathName)
{
	if(!lpszPathName)
	{
#line 775
		LTASSERT(lpszPathName, "CStringEditDoc::OnExportDocument");
		return FALSE;
	}

	int32 nExtension = CResExtUtil::GetExtensionIndex(lpszPathName);
	if(nExtension == -1)
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 181, 182, lpszPathName);
		return FALSE;
	}

	IStringEditExporter* pExporter = CStringEditExportMgr::CreateExporter(lpszPathName + nExtension);
	if(!pExporter)
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 181, 182, lpszPathName);
		return FALSE;
	}

	m_SortedItems.clear();
	for(TStringItemMap::iterator it = m_StringItems.begin(); it != m_StringItems.end(); it++)
	{
		SStringItem* pItem = it->second;
		if(pItem)
			m_SortedItems.push_back(SSortedItem(pItem->m_nID, pItem));
	}
	std::sort(m_SortedItems.begin(), m_SortedItems.end());

	if(!pExporter->ExportFile(this, lpszPathName, eTransferInteractive, m_bSaveAll))
		return FALSE;

	m_bSaveAll = false;
	return TRUE;
}

BOOL CStringEditDoc::OnDifferenceDocument(LPCTSTR lpszPathName)
{
	if(!lpszPathName)
	{
#line 817
		LTASSERT(lpszPathName, "CStringEditDoc::OnDifferenceDocument");
		return FALSE;
	}

	int32 nExtension = CResExtUtil::GetExtensionIndex(lpszPathName);
	if(nExtension == -1)
		return FALSE;

	IStringEditImporter* pImporter = CStringEditImportMgr::CreateImporter(lpszPathName + nExtension);
	if(!pImporter)
		return FALSE;

	UpdateAllViews(NULL, UPDATEHINT_DIFFERENCE);

	for(TStringItemMap::iterator it = m_StringItems.begin(); it != m_StringItems.end(); it++)
	{
		SStringItem* pItem = it->second;
		if(!pItem)
			continue;

		pItem->m_nState = ITEMSTATE_DELETED;
		for(uint32 nValue = 0; nValue < pItem->m_Values.size(); nValue++)
		{
			if(pItem->m_Values[nValue].m_nState != STRINGSTATE_NONE)
				pItem->m_Values[nValue].m_nState = STRINGSTATE_DELETED;
		}
	}

	m_bDifference = true;
	if(!pImporter->ImportFile(this, lpszPathName, eTransferDifference))
	{
		pImporter->Release();
		return FALSE;
	}
	m_bDifference = false;

	pImporter->Release();
	UpdateAllViews(NULL, UPDATEHINT_DIFFERENCE, (CObject*)TRUE);
	UpdateAllViews(NULL, UPDATEHINT_REFILL);
	return TRUE;
}

bool CStringEditDoc::AddStringValue(const wchar_t* wszStringID, int nColumn, const wchar_t* wszValue)
{
#line 891
	LTASSERT(wszStringID, "CStringEditDoc::AddStringValue");
	LTASSERT(wszValue, "CStringEditDoc::AddStringValue");
	if(!wszStringID || !wszValue)
		return false;

	CString sLower(wszStringID);
	sLower.MakeLower();

	SStringItem* pItem = new SStringItem(m_nNextID++, wszStringID);
	if(!pItem)
	{
#line 902
		LTERROR("Out of memory!");
		return false;
	}

	std::pair<TStringItemMap::iterator, bool> Result;
	Result = m_StringItems.insert(TStringItemMap::value_type((const wchar_t*)sLower, pItem));
	if(Result.second)
	{
		pItem->m_Values.insert(pItem->m_Values.begin(), m_Columns.size(), SStringValue());
		if(m_bDifference)
		{
			pItem->m_nState = ITEMSTATE_NEW;
			pItem->m_Values[nColumn].m_nState = STRINGSTATE_ADDED;
		}
		else
		{
			pItem->m_Values[nColumn].m_nState = STRINGSTATE_NORMAL;
		}
	}
	else
	{
		delete pItem;
		m_nNextID--;

		pItem = Result.first->second;
		if(m_bDifference)
		{
			if(pItem->m_nState == ITEMSTATE_DELETED)
				pItem->m_nState = ITEMSTATE_NORMAL;

			if(pItem->m_Values[nColumn].m_sValue.empty() && *wszValue)
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_ADDED;
			else if(!pItem->m_Values[nColumn].m_sValue.empty() && !*wszValue)
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_DELETED;
			else if(!LTStrEquals(pItem->m_Values[nColumn].m_sValue.c_str(), wszValue))
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_CHANGED;
			else if(pItem->m_Values[nColumn].m_sValue.empty() && !*wszValue)
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_NONE;
			else
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_NORMAL;
		}
		else
		{
			pItem->m_Values[nColumn].m_nState = STRINGSTATE_NORMAL;
		}
	}

	SStringItem* pResult = (*Result.first).second;
	SStringValue& Value = pResult->m_Values[nColumn];
	Value.m_sValue = wszValue;
	return true;
}

int CStringEditDoc::GetColumnIndex(const wchar_t* wszColumn, const wchar_t* wszFile, const wchar_t* wszType, const wchar_t* wszData)
{
	if(!wszColumn)
	{
#line 964
		LTASSERT(wszColumn, "CStringEditDoc::GetColumnIndex");
		return -1;
	}

	TStringColumnList::const_iterator it = std::find(m_Columns.begin(), m_Columns.end(), wszColumn);
	if(it != m_Columns.end())
		return it - m_Columns.begin();

	SStringColumn& Column = *m_Columns.insert(m_Columns.end(), SStringColumn(wszColumn, wszFile));
	if(wszType)
		Column.SetType(wszType);
	if(wszData)
		Column.m_sData = wszData;

	UpdateColumns();
	return m_Columns.size() - 1;
}

void CStringEditDoc::SetColumnCompile(int nColumn)
{
	if((nColumn >= 0) && (nColumn < (int)m_Columns.size()))
		m_Columns[nColumn].m_bCompile = true;
}

void CStringEditDoc::SetColumnModified(int nColumn)
{
	if((nColumn >= 0) && (nColumn < (int)m_Columns.size()))
	{
		m_Columns[nColumn].m_bModified = true;
		SetModifiedFlag();
	}
}

// Removes a directory together with the ".." after it
static bool RemoveParentDirectory(std::vector<std::wstring>& Directories, int& nDirectory)
{
	if(LTStrIEquals(Directories[nDirectory].c_str(), L".."))
	{
		Directories.erase(Directories.begin() + nDirectory--);
		if(nDirectory >= 0)
		{
			RemoveParentDirectory(Directories, nDirectory);
			if(nDirectory >= 0)
				Directories.erase(Directories.begin() + nDirectory--);
		}

		return true;
	}

	return false;
}

bool CStringEditDoc::ResolveDotDirectories(const wchar_t* wszPath, std::wstring& sResult)
{
	if(!wszPath)
	{
#line 1045
		LTASSERT(wszPath, "CStringEditDoc::ResolveDotDirectories");
		return false;
	}

	std::wstring sSlash = L"/";
	if(wcschr(wszPath, L'\\'))
		sSlash = L"\\";

	wchar_t szDrive[_MAX_DRIVE + 1];
	wchar_t szDir[1024];
	wchar_t szTitle[256];
	wchar_t szExtension[256];
	_wsplitpath(wszPath, szDrive, szDir, szTitle, szExtension);

	std::vector<std::wstring> Directories;
	wchar_t szDelimiters[] = L"\\/";
	wchar_t* pszToken = wcstok(szDir, szDelimiters);
	while(pszToken)
	{
		Directories.push_back(pszToken);
		pszToken = wcstok(NULL, szDelimiters);
	}

	int nDirectory = Directories.size() - 1;
	while(nDirectory >= 0)
	{
		if(LTStrIEquals(Directories[nDirectory].c_str(), L"."))
			Directories.erase(Directories.begin() + nDirectory--);
		else if(!RemoveParentDirectory(Directories, nDirectory))
			nDirectory--;
	}

	sResult = szDrive + sSlash;
	for(uint32 nCurr = 0; nCurr < Directories.size(); nCurr++)
	{
		sResult += Directories[nCurr] + sSlash;
	}
	sResult += szTitle;
	sResult += szExtension;
	return true;
}

void CStringEditDoc::SetBasePath(const wchar_t* szPath)
{
	if(!szPath)
	{
#line 1095
		LTASSERT(szPath, "CStringEditDoc::SetBasePath");
		return;
	}

	m_sBasePathWithSlash = szPath;
	int nLast = m_sBasePathWithSlash.GetAt(LTStrLen((const wchar_t*)m_sBasePathWithSlash) - 1);
	if((nLast != L'/') && (nLast != L'\\'))
		m_sBasePathWithSlash += L"\\";

	m_sBasePath = m_sBasePathWithSlash;
	m_sBasePath.Delete(LTStrLen((const wchar_t*)m_sBasePath) - 1);
}

bool CStringEditDoc::BasePathWithSlashForLanguage(const wchar_t* wszLanguage, CString& sPath)
{
	if(!wszLanguage)
	{
#line 1147
		LTASSERT(wszLanguage, "CStringEditDoc::BasePathWithSlashForLanguage");
		return false;
	}

	std::wstring sValue;
	if(!m_Settings.ReadString(L"Game Path", wszLanguage, sValue))
		return false;
	if(LTStrLen(sValue.c_str()) == 0)
		return false;

	sPath = sValue.c_str();
	int nLast = sPath.GetAt(LTStrLen((const wchar_t*)sPath) - 1);
	if((nLast != L'/') && (nLast != L'\\'))
		sPath += L"\\";

	return true;
}

bool CStringEditDoc::VoicePathFromStringID(const wchar_t* wszStringID, std::wstring& sPath)
{
	if(!wszStringID)
	{
#line 1176
		LTASSERT(wszStringID, "CStringEditDoc::VoicePathFromStringID");
		return false;
	}

	sPath = m_sVoicePath;
	if(LTStrLen(sPath.c_str()) != 0)
	{
		int nLast = sPath[LTStrLen(sPath.c_str()) - 1];
		if((nLast != L'/') && (nLast != L'\\'))
			sPath += L"\\";
	}
	else
	{
		sPath += L"\\";
	}
	sPath += wszStringID;
	sPath += L".wav";
	return true;
}

void CStringEditDoc::OnStringIDChange(SStringItem* pItem, const wchar_t* wszOldStringID, const wchar_t* wszNewStringID)
{
#line 1209
	LTASSERT(pItem, "CStringEditDoc::OnStringIDChange");
	LTASSERT(wszOldStringID, "CStringEditDoc::OnStringIDChange");
	LTASSERT(wszNewStringID, "CStringEditDoc::OnStringIDChange");
	if(!pItem || !wszOldStringID || !wszNewStringID)
		return;

	TStringColumnList::const_iterator itVoice = std::find(m_Columns.begin(), m_Columns.end(), L"Voice");
	if(itVoice != m_Columns.end())
	{
		int nVoiceColumn = itVoice - m_Columns.begin();
		if((nVoiceColumn >= 0) && (nVoiceColumn < (int)pItem->m_Values.size()))
		{
			std::wstring sVoicePath;
			VoicePathFromStringID(wszOldStringID, sVoicePath);
			if((LTStrLen(pItem->m_Values[nVoiceColumn].m_sValue.c_str()) == 0) ||
				LTStrIEquals(pItem->m_Values[nVoiceColumn].m_sValue.c_str(), sVoicePath.c_str()))
			{
				VoicePathFromStringID(wszNewStringID, sVoicePath);
				pItem->m_Values[nVoiceColumn].m_sValue = sVoicePath;
			}
		}
	}

	CString sLower(wszOldStringID);
	sLower.MakeLower();
	TStringItemMap::iterator it = m_StringItems.find((const wchar_t*)sLower);
	if((it != m_StringItems.end()) && (LTStrEquals((const wchar_t*)sLower, it->first.c_str())))
		m_StringItems.erase(it);

	sLower = wszNewStringID;
	sLower.MakeLower();
	m_StringItems.insert(TStringItemMap::value_type((const wchar_t*)sLower, pItem));
}

void CStringEditDoc::SetFilter(const wchar_t* wszName)
{
	TStringFilterList::const_iterator it = std::find(m_Filters.begin(), m_Filters.end(), wszName);
	if(it != m_Filters.end())
		m_nFilter = it - m_Filters.begin();
	else
		m_nFilter = -1;

	UpdateAllViews(NULL, UPDATEHINT_REFILL);
}

bool CStringEditDoc::CompareValue(const wchar_t* wszValue, const SFilterCriteria& Criteria)
{
	switch(Criteria.m_eOperator)
	{
	case SFilterCriteria::OP_EQUAL:
		return LTStrICmp(wszValue, Criteria.m_sValue.c_str()) == 0;
	case SFilterCriteria::OP_NOTEQUAL:
		return LTStrICmp(wszValue, Criteria.m_sValue.c_str()) != 0;
	case SFilterCriteria::OP_GREATER:
		return LTStrICmp(wszValue, Criteria.m_sValue.c_str()) > 0;
	case SFilterCriteria::OP_GREATEREQUAL:
		return LTStrICmp(wszValue, Criteria.m_sValue.c_str()) >= 0;
	case SFilterCriteria::OP_LESS:
		return LTStrICmp(wszValue, Criteria.m_sValue.c_str()) < 0;
	case SFilterCriteria::OP_LESSEQUAL:
		return LTStrICmp(wszValue, Criteria.m_sValue.c_str()) <= 0;
	case SFilterCriteria::OP_STARTSWITH:
		{
			uint32 nLen = LTStrLen(Criteria.m_sValue.c_str());
			if(nLen > LTStrLen(wszValue))
				return false;
			return LTSubStrIEquals(wszValue, Criteria.m_sValue.c_str(), nLen);
		}
	case SFilterCriteria::OP_ENDSWITH:
		{
			uint32 nLen = LTStrLen(Criteria.m_sValue.c_str());
			uint32 nValueLen = LTStrLen(wszValue);
			if(nLen > nValueLen)
				return false;
			return LTSubStrIEquals(&wszValue[nValueLen - nLen], Criteria.m_sValue.c_str(), nLen);
		}
	case SFilterCriteria::OP_CONTAINS:
		{
			CString sValue(wszValue);
			sValue.MakeLower();
			CString sFind(Criteria.m_sValue.c_str());
			sFind.MakeLower();
			return sValue.Find(sFind) != -1;
		}
	}

	return true;
}

bool CStringEditDoc::MatchFilterCriteria(const SStringItem* pItem)
{
	if(m_nFilter < 0)
		return true;

	if(!pItem)
	{
#line 1327
		LTASSERT(pItem, "CStringEditDoc::MatchFilterCriteria");
		return false;
	}

	bool bMatch;
	if(MatchFilterCriteriaDifference(pItem, bMatch))
		return bMatch;

	for(uint32 nCriteria = 0; nCriteria < m_Filters[m_nFilter].m_Criteria.size(); nCriteria++)
	{
		if(LTStrICmp(m_Filters[m_nFilter].m_Criteria[nCriteria].m_sColumn.c_str(), L"String ID") == 0)
		{
			if(!CompareValue(pItem->m_sStringID.c_str(), m_Filters[m_nFilter].m_Criteria[nCriteria]))
				return false;
		}
		else
		{
			TStringColumnList::const_iterator it = std::find(m_Columns.begin(), m_Columns.end(), m_Filters[m_nFilter].m_Criteria[nCriteria].m_sColumn.c_str());
			if(it != m_Columns.end())
			{
				if(!CompareValue(pItem->m_Values[it - m_Columns.begin()].m_sValue.c_str(), m_Filters[m_nFilter].m_Criteria[nCriteria]))
					return false;
			}
		}
	}

	return true;
}

bool CStringEditDoc::ResetDifference()
{
	for(TStringItemMap::iterator it = m_StringItems.begin(); it != m_StringItems.end(); ++it)
	{
		SStringItem* pItem = it->second;
		if(pItem)
		{
			pItem->m_nState = ITEMSTATE_NORMAL;
			for(uint32 nColumn = 0; nColumn < pItem->m_Values.size(); ++nColumn)
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_NORMAL;
		}
	}

	UpdateAllViews(NULL, UPDATEHINT_DIFFERENCE);
	UpdateAllViews(NULL, UPDATEHINT_REFILL);
	return true;
}

bool CStringEditDoc::MatchFilterCriteriaDifference(const SStringItem* pItem, bool& bMatch)
{
	if(m_nFilter < 0)
		return false;

	if(!pItem)
	{
#line 1417
		LTASSERT(pItem, "CStringEditDoc::MatchFilterCriteriaDifference");
		return false;
	}

	if(LTStrIEquals((const wchar_t*)m_Filters[m_nFilter].m_sName, FILTER_DIFFERENCE_ALL))
	{
		if(pItem->m_nState != ITEMSTATE_NORMAL)
		{
			bMatch = true;
			return true;
		}

		for(uint32 nValue = 0; nValue < pItem->m_Values.size(); nValue++)
		{
			switch(pItem->m_Values[nValue].m_nState)
			{
			case STRINGSTATE_NONE:
			case STRINGSTATE_NORMAL:
				break;
			default:
				bMatch = true;
				return true;
			}
		}

		bMatch = false;
		return true;
	}
	else if(LTStrIEquals((const wchar_t*)m_Filters[m_nFilter].m_sName, FILTER_DIFFERENCE_NEW))
	{
		if(pItem->m_nState == ITEMSTATE_NEW)
		{
			bMatch = true;
			return true;
		}

		for(uint32 nValue = 0; nValue < pItem->m_Values.size(); nValue++)
		{
			if(pItem->m_Values[nValue].m_nState == STRINGSTATE_ADDED)
			{
				bMatch = true;
				return true;
			}
		}

		bMatch = false;
		return true;
	}
	else if(LTStrIEquals((const wchar_t*)m_Filters[m_nFilter].m_sName, FILTER_DIFFERENCE_DELETED))
	{
		if(pItem->m_nState == ITEMSTATE_DELETED)
		{
			bMatch = true;
			return true;
		}

		for(uint32 nValue = 0; nValue < pItem->m_Values.size(); nValue++)
		{
			if(pItem->m_Values[nValue].m_nState == STRINGSTATE_DELETED)
			{
				bMatch = true;
				return true;
			}
		}

		bMatch = false;
		return true;
	}
	else if(LTStrIEquals((const wchar_t*)m_Filters[m_nFilter].m_sName, FILTER_DIFFERENCE_CHANGED))
	{
		for(uint32 nValue = 0; nValue < pItem->m_Values.size(); nValue++)
		{
			if(pItem->m_Values[nValue].m_nState == STRINGSTATE_CHANGED)
			{
				bMatch = true;
				return true;
			}
		}

		bMatch = false;
		return true;
	}

	return false;
}

bool CStringEditDoc::SaveDependencies(const wchar_t* wszFile)
{
	CWaitCursor WaitCursor;

	CAssetLibrarySource Library;
	for(TStringItemMap::iterator it = m_StringItems.begin(); it != m_StringItems.end(); it++)
	{
		SStringItem* pItem = it->second;
		if(!pItem)
		{
#line 1597
			LTERROR("NULL string item in list");
			continue;
		}

		MPW2A sStringID(pItem->m_sStringID.c_str());
		Library.AddResource(sStringID, "StringID");

		uint32 nNumColumns = m_Columns.size();
		for(uint32 nColumn = 0; nColumn < nNumColumns; nColumn++)
		{
			if((m_Columns[nColumn].m_eType != SStringColumn::TYPE_FILE) && (m_Columns[nColumn].m_eType != SStringColumn::TYPE_SOUND))
				continue;

			MPW2A sFile(pItem->m_Values[nColumn].m_sValue.c_str());
			if(!LTStrEmpty((const char*)sFile))
				Library.AddDependency(sStringID, sFile, NULL, "StringID", NULL, true);
		}
	}

	CLTADefaultAlloc Allocator;
	CLTANodeBuilder Builder(&Allocator);
	Library.ExportLTAData(Builder);

	MPW2A sFile(wszFile);
	CLTANode* pHead = Builder.DetachHead();
	if(!CLTANodeWriter::SaveNode(pHead, sFile, CLTAUtil::IsFileCompressed(sFile)))
		return false;

	return true;
}

bool CStringEditDoc::CreateGUID()
{
	if(FAILED(CoCreateGuid(&m_GUID)))
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_OK | MB_ICONERROR, 132, 131);
		return false;
	}

	wchar_t szGUID[48];
	StringFromGUID2(m_GUID, szGUID, LTARRAYSIZE(szGUID));
	m_sGUID = szGUID;
	return true;
}

bool CStringEditDoc::GetSettingsFile(std::wstring& sFile)
{
	wchar_t szPath[1024];
	if(SHGetFolderPath(AfxGetMainWnd()->GetSafeHwnd(), CSIDL_APPDATA | CSIDL_FLAG_CREATE, NULL, SHGFP_TYPE_CURRENT, szPath) != S_OK)
		return false;

	std::wstring sGUID = m_sGUID.c_str();
	if(sGUID.c_str()[0] == L'\0')
		return false;

	sFile = szPath;
	sFile += L"\\Monolith Productions\\FEAR\\StringEdit\\";
	sFile += sGUID;
	sFile += L".ini";
	return true;
}

void CStringEditDoc::SaveSettings()
{
	std::wstring sFile;
	if(GetSettingsFile(sFile))
	{
		if(!m_Settings.IsEmpty())
			m_Settings.Export(sFile.c_str(), 1);
	}
}

void CStringEditDoc::LoadSettings()
{
	std::wstring sFile;
	if(!GetSettingsFile(sFile))
		return;

	m_Settings.Clear();
	m_Settings.Import(sFile.c_str());

	std::wstring sBasePath;
	if(m_Settings.ReadString(L"Game Path", L"(Global)", sBasePath))
		SetBasePath(sBasePath.c_str());
}

bool CStringEditDoc::GetLanguageName(std::wstring& sName)
{
	TStringLanguageList::iterator it = std::find(m_Languages.begin(), m_Languages.end(), sName.c_str());
	if(it != m_Languages.end())
		sName = it->m_sName;
	return true;
}

void CStringEditDoc::OnReleaseDocument()
{
	if(!m_StringItems.empty())
	{
		UpdateAllViews(NULL, UPDATEHINT_CLOSE);
		SaveSettings();
	}
}

void CStringEditDoc::Clear()
{
	for(TStringItemMap::iterator it = m_StringItems.begin(); it != m_StringItems.end(); it++)
	{
		delete it->second;
	}
	m_StringItems.clear();

	m_Columns.resize(0);
	m_Languages.resize(0);
	m_Filters.resize(0);
	m_sPostBuildStep.resize(0);
	m_PostBuildFiles.resize(0);
	m_Settings.Clear();
	m_bRequireVoice = true;
	m_nNextID = 0;
	m_nFilter = -1;
}

// Every item gets a value for every column
void CStringEditDoc::UpdateColumns()
{
	for(TStringItemMap::iterator it = m_StringItems.begin(); it != m_StringItems.end(); it++)
	{
		SStringItem* pItem = it->second;
		if(!pItem)
			continue;

		int nMissing = m_Columns.size() - pItem->m_Values.size();
		if(nMissing > 0)
			pItem->m_Values.insert(pItem->m_Values.end(), nMissing, SStringValue());
	}
}

// Inserts the directories in the post build step and in the names of the files it changes
bool CStringEditDoc::ExpandPostBuildStep()
{
	if(m_sPostBuildStep.empty())
		return true;

	CString sText(m_sPostBuildStep.c_str());
	CString sDirectory((const wchar_t*)m_sBasePath);
	sText.Replace(L"%GAMEDIR%", sDirectory);

	int nSlash = sDirectory.ReverseFind(L'\\');
	if(nSlash == -1)
		nSlash = sDirectory.ReverseFind(L'/');
	if(nSlash != -1)
		sDirectory.Delete(nSlash, sDirectory.GetLength());

	sText.Replace(L"%RUNTIMEDIR%", sDirectory);
	sText.Replace(L"%TOOLSDIR%", StripTrailingSlash(theApp.m_sToolsDirectory.c_str()).c_str());
	sText.Replace(L"%DATABASEDIR%", StripTrailingSlash(m_sDirectory).c_str());
	m_sPostBuildStep = sText;

	std::wstring sResult;
	for(uint32 nFile = 0; nFile < m_PostBuildFiles.size(); nFile++)
	{
		sText = m_PostBuildFiles[nFile].c_str();
		sText.Replace(L"%RUNTIMEDIR%", sDirectory);
		sText.Replace(L"%TOOLSDIR%", StripTrailingSlash(theApp.m_sToolsDirectory.c_str()).c_str());
		sText.Replace(L"%DATABASEDIR%", StripTrailingSlash(m_sDirectory).c_str());
		ResolveDotDirectories(sText, sResult);
		m_PostBuildFiles[nFile] = sResult;
	}

	return true;
}

// Loads the filters of this database, they are next to the program
void CStringEditDoc::LoadFilters()
{
	wchar_t szFile[1024];
	GetModuleFileName(AfxGetInstanceHandle(), szFile, LTARRAYSIZE(szFile));

	m_Filters.push_back(SStringFilter(FILTER_DIFFERENCE_ALL));
	m_Filters.push_back(SStringFilter(FILTER_DIFFERENCE_NEW));
	m_Filters.push_back(SStringFilter(FILTER_DIFFERENCE_DELETED));
	m_Filters.push_back(SStringFilter(FILTER_DIFFERENCE_CHANGED));

	wchar_t szDrive[_MAX_DRIVE + 1];
	wchar_t szDir[1024];
	_wsplitpath(szFile, szDrive, szDir, NULL, NULL);

	CString sPath;
	sPath += szDrive;
	sPath += szDir;
	sPath += L"StringEdit Filters\\";
	sPath += m_sGUID.c_str();
	sPath += L"\\*.skf";

	CFileFind Find;
	BOOL bFound = Find.FindFile(sPath);
	while(bFound)
	{
		bFound = Find.FindNextFile();
		LoadFilter(Find.GetFileName(), Find.GetFilePath());
	}
}

void CStringEditDoc::LoadFilter(const wchar_t* wszName, const wchar_t* wszFile)
{
	CString sName(wszName);
	int nDot = sName.ReverseFind(L'.');
	if(nDot != -1)
		sName.Delete(nDot, sName.GetLength());

	m_Filters.push_back(SStringFilter(sName));

	CUnicodeFileParse_ReadOnly Parse;
	Parse.Import(wszFile);

	for(uint32 nSection = 0; nSection < Parse.GetSections().size(); nSection++)
	{
		const wchar_t* wszSection = Parse.GetSections()[nSection].m_wszName;
		std::wstring sSection = wszSection;
		std::wstring sOperator;
		Parse.ReadString(sSection.c_str(), L"Operator", sOperator);
		std::wstring sValue;
		Parse.ReadString(sSection.c_str(), L"Value", sValue);

		m_Filters[m_Filters.size() - 1].m_Criteria.push_back(SFilterCriteria(Parse.GetSections()[nSection].m_wszName, sOperator.c_str(), sValue.c_str()));
	}
}
