// The application object. (The names that no assert gives are reconstructed.)
#include "stdafx.h"
#include "resource.h"
#include "GDBEdit.h"
#include "GDBEditCommandLineInfo.h"
#include "GDBEditDoc.h"
#include "GDBEditGDIMgr.h"
#include "GDBEditListView.h"
#include "MainFrm.h"
#include "RecordFrame.h"
#include "MPMenu.h"
#include "MFCUtil.h"
#include "UpdateDependencies.h"
#include "ShellFileClass.h"
#include "AboutSharedDlg.h"
#include "resourceextensions.h"
#include <urlmon.h>
#include <afxadv.h>
#include <algorithm>

#ifndef _countof
#define _countof(array) (sizeof(array)/sizeof(array[0]))
#endif

extern CMPMenu g_Menu;

REGISTER_UNHANDLED_EXCEPTION_HANDLER(LTMiniDumpFlagWithFullMemory, "Tools");

CUndoMgr g_UndoMgr;

CGDBEditApp theApp;

BEGIN_MESSAGE_MAP(CGDBEditApp, CWinApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
	ON_COMMAND(ID_REGISTER_FILE_TYPES, OnRegisterFileTypes)
END_MESSAGE_MAP()

// Windows does not offer to report the errors of this program
static bool ExcludeFromErrorReporting()
{
	HMODULE hLibrary = LoadLibrary(L"faultrep.dll");
	if (!hLibrary)
		return true;
	wchar_t szFile[1024];
	GetModuleFileName(GetModuleHandle(NULL), szFile, 1024);
	wchar_t szName[256];
	wchar_t szExt[256];
	_wsplitpath(szFile, NULL, NULL, szName, szExt);
	typedef BOOL (APIENTRY *TExcludeFn)(LPCWSTR);
	char szFunction[] = "AddERExcludedApplicationW";
	TExcludeFn pfnExclude = (TExcludeFn)GetProcAddress(hLibrary, szFunction);
	if (pfnExclude)
	{
		std::wstring sName(szName);
		sName += szExt;
		if (!pfnExclude(sName.c_str()))
			return false;
	}
	return true;
}

bool CGDBEditApp::LoadHtmlResource(UINT nID, CString& sHTML)
{
	HRSRC hResource = FindResource(GetModuleHandle(NULL), MAKEINTRESOURCE(nID), RT_HTML);
	if (!hResource)
		return false;
	HGLOBAL hData = LoadResource(GetModuleHandle(NULL), hResource);
	if (!hData)
		return false;
	const wchar_t* pText = (const wchar_t*)LockResource(hData);
	if (!pText)
		return false;
	sHTML.SetString(pText, SizeofResource(GetModuleHandle(NULL), hResource) / sizeof(wchar_t));
	return true;
}

bool CGDBEditApp::LoadBinaryFile(UINT nID, void** ppBinaryData, DWORD* pSize)
{
#line 385
	LTASSERT(ppBinaryData, "CGDBEditApp::LoadBinaryFile");
	if (!ppBinaryData)
		return false;
	HRSRC hResource = FindResource(GetModuleHandle(NULL), MAKEINTRESOURCE(nID), RT_RCDATA);
	if (!hResource)
		return false;
	HGLOBAL hData = LoadResource(GetModuleHandle(NULL), hResource);
	if (!hData)
		return false;
	void* pData = LockResource(hData);
	if (!pData)
		return false;
	DWORD nSize = SizeofResource(GetModuleHandle(NULL), hResource);
	*ppBinaryData = new uint8[nSize];
	if (!*ppBinaryData)
		return false;
	memcpy(*ppBinaryData, pData, nSize);
	if (pSize)
		*pSize = nSize;
	return true;
}

bool CGDBEditApp::LoadSettings()
{
	if (GetProfileInt(L"General", L"OpenLast", 1))
		m_dwFlags |= OPTION_OPEN_LAST;
	else
		m_dwFlags &= ~OPTION_OPEN_LAST;
	if (GetProfileInt(L"General", L"Expand", 1))
		m_dwFlags |= OPTION_EXPAND_VIEWS;
	else
		m_dwFlags &= ~OPTION_EXPAND_VIEWS;
	return true;
}

bool CGDBEditApp::LoadBuildSettings()
{
	if (!theApp.GetProfileInt(L"Build", L"User.Interface", 0))
	{
		m_dwFlags &= ~OPTION_ALL_BUILDS;
		theApp.m_GDBEditMgr.SetBuild(theApp.m_GDBEditMgr.GetBuildNumber(NULL));
	}
	else
	{
		m_dwFlags |= OPTION_ALL_BUILDS;
		if (theApp.m_GDBEditMgr.GetSettings().ReadBoolean(L"Database", L"Use.Game.Build"))
			theApp.m_GDBEditMgr.SetBuild(theApp.m_GDBEditMgr.GetBuildNumber(NULL));
		else
			theApp.m_GDBEditMgr.SetBuild(theApp.m_GDBEditMgr.GetSettings().ReadInteger(L"Database", L"Active.Build"));
	}
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHANGED, NULL);
	return true;
}

bool CGDBEditApp::SaveSettings()
{
	WriteProfileString(L"General", L"BasePath", m_sRuntimeDir);
	WriteProfileInt(L"General", L"OpenLast", (m_dwFlags & OPTION_OPEN_LAST) == OPTION_OPEN_LAST);
	WriteProfileInt(L"General", L"Expand", (m_dwFlags & OPTION_EXPAND_VIEWS) == OPTION_EXPAND_VIEWS);
	return true;
}

int CGDBEditApp::ExitInstance()
{
	CoUninitialize();
	m_dwFlags |= OPTION_QUIET_CLOSE;
	SaveSettings();
	if (m_hResult != S_OK)
		return m_hResult;
	int nResult = CWinApp::ExitInstance();
	if (m_bExit)
		return m_hResult;
	return nResult;
}

bool CGDBEditApp::EscapeText(std::wstring& sText)
{
	CString sResult(sText.c_str());
	sResult.Replace(L"\\", L"\\\\");
	sResult.Replace(L"\r\n", L"\\n");
	sResult.Replace(L"\n", L"\\n");
	sResult.Replace(L"\r", L"\\n");
	sText = sResult;
	return true;
}

bool CGDBEditApp::UnescapeText(std::wstring& sText)
{
	CString sResult(sText.c_str());
	sResult.Replace(L"\\r\\n", L"\r\n");
	sResult.Replace(L"\\r", L"\r\n");
	sResult.Replace(L"\\n", L"\r\n");
	sResult.Replace(L"\\\\", L"\\");
	sText = sResult;
	return true;
}

// Defined in MFC (docmgr.cpp, filecore.cpp)
BOOL AFXAPI AfxFullPath(LPTSTR lpszPathOut, LPCTSTR lpszFileIn);
BOOL AFXAPI AfxResolveShortcut(CWnd* pWnd, LPCTSTR pszShortcutFile, LPTSTR pszPath, int cchPath);

// This is CDocManager::OpenDocumentFile without the check for an open document
CDocument* CGDBEditApp::OpenDocumentFile(LPCTSTR lpszFileName)
{
	POSITION pos = m_pDocManager->GetFirstDocTemplatePosition();
	CDocTemplate::Confidence bestMatch = CDocTemplate::noAttempt;
	CDocTemplate* pBestTemplate = NULL;
	CDocument* pOpenDocument = NULL;

	TCHAR szPath[_MAX_PATH];
#line 699
	ASSERT(lstrlen(lpszFileName) < _countof(szPath));
	TCHAR szTemp[_MAX_PATH];
	if(lpszFileName[0] == '\"')
		++lpszFileName;
	lstrcpyn(szTemp, lpszFileName, _MAX_PATH);
	LPTSTR lpszLast = _tcsrchr(szTemp, '\"');
	if(lpszLast != NULL)
		*lpszLast = 0;
	if(AfxFullPath(szPath, szTemp) == FALSE)
	{
#line 710
		ASSERT(FALSE);
		return NULL;
	}
	TCHAR szLinkName[_MAX_PATH];
	if(AfxResolveShortcut(AfxGetMainWnd(), szPath, szLinkName, _MAX_PATH))
		lstrcpy(szPath, szLinkName);

	while(pos != NULL)
	{
		CDocTemplate* pTemplate = m_pDocManager->GetNextDocTemplate(pos);
#line 722
		ASSERT_KINDOF(CDocTemplate, pTemplate);

		CDocTemplate::Confidence match;
#line 725
		ASSERT(pOpenDocument == NULL);
		match = pTemplate->MatchDocType(szPath, pOpenDocument);
		if(match > bestMatch)
		{
			bestMatch = match;
			pBestTemplate = pTemplate;
		}
		if(match == CDocTemplate::yesAlreadyOpen)
			break;
	}

	if(pBestTemplate == NULL)
	{
		AfxMessageBox(AFX_IDP_FAILED_TO_OPEN_DOC);
		return NULL;
	}

	return pBestTemplate->OpenDocumentFile(szPath);
}

// Hears about the changes of the settings
static int AppNotify(uint32 nMsg, void* pData, void* pUser)
{
	CGDBEditApp* pApp = (CGDBEditApp*)pUser;
	switch (nMsg)
	{
	case 1:
		pApp->LoadSettings();
		break;
	case 2:
		pApp->LoadBuildSettings();
		break;
	case 3:
		theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHANGED, NULL);
		break;
	}
	return 0;
}

// Shows an address as a page of its own
static void FormatURL(CString& sText)
{
	if (IsValidURL(NULL, sText, 0) == S_OK)
	{
		CString sFrame;
		sFrame.Format(L"<IFRAME SRC=\"%s\" WIDTH=\"100%%\" HEIGHT=\"300\" SCROLLING=\"auto\"></IFRAME>", sText);
		sText = sFrame;
	}
}

bool CGDBEditApp::FormatHelpText(CString& sText)
{
	if (IsValidURL(NULL, sText, 0) != S_OK)
	{
		CString sParagraph(L"<P STYLE=\"padding:3\">");
		sParagraph += sText;
		sParagraph += L"</P>";
		sText = sParagraph;
	}
	return true;
}

// The red and the blue part change places in a page (our name)
#define HTMLCOLOR(cr) (((cr & 0xFF) << 16) | (cr & 0xFF00) | HIWORD(cr))

bool CGDBEditApp::FormatColors(CString& sHTML)
{
	CString sHeader;
	sHeader.Format(L"#%6X", HTMLCOLOR(g_GDIMgr.m_Colors[1]));
	sHTML.Replace(L"<%COLORHEADER%>", sHeader);
	CString sItem;
	sItem.Format(L"#%6X", HTMLCOLOR(g_GDIMgr.m_Colors[5]));
	sHTML.Replace(L"<%COLORITEM%>", sItem);
	return true;
}

HWND CGDBEditApp::GetCommandLineWindow(CGDBEditCommandLineInfo& CommandLine)
{
	CString& sWindow = CommandLine.m_sWindow;
	if (sWindow.IsEmpty())
		return NULL;
	uint32 nLength = sWindow.GetLength();
	uint32 nWindow = 0;
	if (nLength > 2 && sWindow.GetAt(0) == '0' && (sWindow.GetAt(1) == 'x' || sWindow.GetAt(1) == 'X'))
	{
		const wchar_t* szWindow = sWindow.GetBuffer();
		swscanf(szWindow + 2, L"%x", &nWindow);
	}
	else
		swscanf(sWindow, L"%d", &nWindow);
	if (!nWindow)
		return NULL;
	HWND hWnd = (HWND)nWindow;
	if (!IsWindow(hWnd))
	{
		if (!m_bSilent)
			CMFCUtil::MessageBox(NULL, MB_OK | MB_ICONERROR, 142, 141, sWindow);
		return NULL;
	}
	return hWnd;
}

// The name behind the last slash of a path
static wchar_t* FindFileName(wchar_t* szPath)
{
	wchar_t* pSlash = wcsrchr(szPath, '\\');
	if (!pSlash)
		pSlash = wcsrchr(szPath, '/');
	if (!pSlash)
		return szPath;
	return pSlash + 1;
}

void CGDBEditApp::RegisterFileTypes(bool bOverwrite)
{
	uint32 nFlags = 0;
	if (bOverwrite)
		nFlags |= CShellFileClass::eFlag_Overwrite;

	wchar_t szDir[512];
	GetModuleFileName(GetModuleHandle(NULL), szDir, 512);
	wchar_t* szName = FindFileName(szDir);
	if (szName)
		*szName = 0;
	CString sLTC(szDir);
	CString sWinLTC(szDir);
	sLTC += L"ltc.exe";
	sWinLTC += L"WinLTC.exe";

	wchar_t szProgID[256];
	CShellFileClass::BuildProgID(szProgID, 256, RESEXT_UNICODE(RESEXT_GAMEDATABASE_SOURCE), 0, L"Monolith");
	CShellFileClass::RegisterClass(szProgID, L"FEAR Game Database", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, L"%1", L"open", NULL, NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, L"%1", L"edit", L"&Edit", L"notepad.exe");
	CShellFileClass::AssociateExtension(szProgID, L"." RESEXT_UNICODE(RESEXT_GAMEDATABASE_SOURCE), nFlags);

	CShellFileClass::BuildProgID(szProgID, 256, RESEXT_UNICODE(RESEXT_GAMEDATABASE_DEPENDENCY_UNCOMPRESSED), 0, L"Monolith");
	CShellFileClass::RegisterClass(szProgID, L"FEAR Uncompressed Game Database Dependency", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, L"%1", L"view", L"&View", sWinLTC);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags | 2, L"%1", L"-vf", L"viewfloat", L"View &Floats", sWinLTC);
	CShellFileClass::RegisterVerb(szProgID, nFlags, L"%1", L"compress", L"&Compress", sLTC);
	CShellFileClass::AssociateExtension(szProgID, L"." RESEXT_UNICODE(RESEXT_GAMEDATABASE_DEPENDENCY_UNCOMPRESSED), nFlags);

	CShellFileClass::BuildProgID(szProgID, 256, RESEXT_UNICODE(RESEXT_GAMEDATABASE_DEPENDENCY_COMPRESSED), 0, L"Monolith");
	CShellFileClass::RegisterClass(szProgID, L"FEAR Compressed Game Database Dependency", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, L"%1", L"view", L"&View", sWinLTC);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags | 2, L"%1", L"-vf", L"viewfloat", L"View &Floats", sWinLTC);
	CShellFileClass::RegisterVerb(szProgID, nFlags, L"%1", L"uncompress", L"&Uncompress", sLTC);
	CShellFileClass::AssociateExtension(szProgID, L"." RESEXT_UNICODE(RESEXT_GAMEDATABASE_DEPENDENCY_COMPRESSED), nFlags);
}

BOOL CGDBEditApp::ProcessShellCommand(CCommandLineInfo& rCmdInfo)
{
	BOOL bResult = TRUE;
	switch(rCmdInfo.m_nShellCommand)
	{
	case CCommandLineInfo::FileNew:
		if(!AfxGetApp()->OnCmdMsg(ID_FILE_NEW, 0, NULL, NULL))
			OnFileNew();
		if(m_pMainWnd == NULL)
			bResult = FALSE;
		break;

	case CCommandLineInfo::FileOpen:
		m_pDocument = OpenDocumentFile(rCmdInfo.m_strFileName);
		if(!m_pDocument)
			bResult = FALSE;
		break;

	case CCommandLineInfo::FilePrintTo:
	case CCommandLineInfo::FilePrint:
		m_nCmdShow = SW_HIDE;
#line 260
		LTASSERT(m_pCmdInfo == 0, "");
		if(OpenDocumentFile(rCmdInfo.m_strFileName))
		{
			m_pCmdInfo = &rCmdInfo;
			m_pMainWnd->SendMessage(WM_COMMAND, ID_FILE_PRINT_DIRECT);
			m_pCmdInfo = NULL;
		}
		bResult = FALSE;
		break;

	case CCommandLineInfo::FileDDE:
		m_pCmdInfo = (CCommandLineInfo*)(UINT_PTR)m_nCmdShow;
		m_nCmdShow = SW_HIDE;
		break;

	case CCommandLineInfo::AppRegister:
		Register();
		bResult = FALSE;

		if(m_pCmdInfo == NULL)
		{
			m_pCmdInfo = new CCommandLineInfo;
			m_pCmdInfo->m_nShellCommand = CCommandLineInfo::AppUnregister;
		}
		break;

	case CCommandLineInfo::AppUnregister:
		{
			BOOL bUnregistered = Unregister();

			if(!rCmdInfo.m_bRunEmbedded)
			{
				if(bUnregistered)
					AfxMessageBox(AFX_IDP_UNREG_DONE);
				else
					AfxMessageBox(AFX_IDP_UNREG_FAILURE);
			}
			bResult = FALSE;

			if(m_pCmdInfo == NULL)
			{
				m_pCmdInfo = new CCommandLineInfo;
				m_pCmdInfo->m_nShellCommand = CCommandLineInfo::AppUnregister;
			}
		}
		break;
	}

	return bResult;
}

void CGDBEditApp::OnAppAbout()
{
	CAboutSharedDlg AboutDlg;
	AboutDlg.DoModal(NULL);
}

// Writes a picture of the help pages to a file
bool CGDBEditApp::ExtractIcon(const wchar_t* szName, UINT nID, std::wstring& sFileName)
{
	wchar_t szDir[1024];
	GetTempPath(1024, szDir);
	std::wstring sFile(szDir);
	sFile += L"Monolith Productions\\";
	CreateDirectory(sFile.c_str(), NULL);
	sFile += L"GDBEdit\\";
	CreateDirectory(sFile.c_str(), NULL);
	sFile += szName;
	sFile += L".ico";
	void* pData;
	DWORD nSize;
	if (!LoadBinaryFile(nID, &pData, &nSize))
		return false;
	if (!pData)
		return false;
	FILE* pFile = _wfopen(sFile.c_str(), L"wb");
	if (!pFile)
		return false;
	fwrite(pData, 1, nSize, pFile);
	fclose(pFile);
	sFileName = sFile.c_str();
	delete[] (uint8*)pData;
	return true;
}

BOOL CGDBEditApp::WriteProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fValue)
{
	TCHAR szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), _T("%f"), fValue);
	return WriteProfileString(pszSection, pszEntry, szValue);
}

float CGDBEditApp::GetProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fDefault)
{
	TCHAR szDefault[30];
	LTSNPrintF(szDefault, LTARRAYSIZE(szDefault), _T("%f"), fDefault);

	CString sValue = GetProfileString(pszSection, pszEntry, szDefault);

	float fValue = fDefault;
	_stscanf(sValue, _T("%f"), &fValue);
	return fValue;
}

bool CGDBEditApp::FormatIcons(CString& sHTML)
{
	wchar_t szError[] = L"<IMG SRC=\"<%ICONERROR%>\" ALIGN=\"left\">";
	wchar_t szExclamation[] = L"<IMG SRC=\"<%ICONEXCLAMATION%>\" ALIGN=\"left\">";
	wchar_t szQuestion[] = L"<IMG SRC=\"<%ICONQUESTION%>\" ALIGN=\"left\">";
	wchar_t szInformation[] = L"<IMG SRC=\"<%ICONINFORMATION%>\" ALIGN=\"left\">";
	sHTML.Replace(L"<%PUTICONERROR%>", szError);
	sHTML.Replace(L"<%PUTICONEXCLAMATION%>", szExclamation);
	sHTML.Replace(L"<%PUTICONWARNING%>", szExclamation);
	sHTML.Replace(L"<%PUTICONQUESTION%>", szQuestion);
	sHTML.Replace(L"<%PUTICONINFORMATION%>", szInformation);
	sHTML.Replace(L"<%ICONERROR%>", m_sIconError.c_str());
	sHTML.Replace(L"<%ICONEXCLAMATION%>", m_sIconExclamation.c_str());
	sHTML.Replace(L"<%ICONWARNING%>", m_sIconExclamation.c_str());
	sHTML.Replace(L"<%ICONQUESTION%>", m_sIconQuestion.c_str());
	sHTML.Replace(L"<%ICONINFORMATION%>", m_sIconInformation.c_str());
	if (!FormatColors(sHTML))
		return false;
	return true;
}

bool CGDBEditApp::ProcessCommandLine(CGDBEditCommandLineInfo& CommandLine)
{
	if (CommandLine.m_bPack)
	{
		if (!m_pDocument)
		{
			if (!m_bSilent)
				CMFCUtil::MessageBox(NULL, MB_OK | MB_ICONERROR, 144, 143);
			m_hResult = E_FAIL;
			return true;
		}

		if (m_hResult != S_OK)
			return true;

		uint32 nBuild = theApp.m_GDBEditMgr.GetBuildNumber(NULL);
		if (!CommandLine.m_sBuildNumber.IsEmpty())
			nBuild = _wtoi(CommandLine.m_sBuildNumber);

		CString sFile;
		if (CommandLine.m_sOutputFile.IsEmpty())
			sFile = theApp.m_GDBEditMgr.m_sPackedFile.c_str();
		else
		{
			const wchar_t* szOutput = CommandLine.m_sOutputFile;
			sFile = szOutput;
		}
		if (!theApp.m_GDBEditMgr.Build(0, sFile, nBuild))
			m_hResult = E_FAIL;
		return true;
	}

	if (!CommandLine.m_sDependencyDir.IsEmpty())
	{
		UpdateDependencies(CommandLine.m_sDependencyDir);
		return true;
	}

	return false;
}

void CGDBEditApp::OnRegisterFileTypes()
{
	RegisterFileTypes(true);
}

BOOL CGDBEditApp::InitInstance()
{
	LTAssert::SetDisplayAssert(LTAssert::eDisplay_Always);

	CoInitialize(NULL);
	InitCommonControls();
	CWinApp::InitInstance();

	g_GDIMgr.Init();
	if (LoadHtmlResource(171, m_sAttribHtml))
		LoadHtmlResource(257, m_sStructHtml);
	ExtractIcon(L"error", 251, m_sIconError);
	ExtractIcon(L"exclamation", 249, m_sIconExclamation);
	ExtractIcon(L"information", 248, m_sIconInformation);
	ExtractIcon(L"question", 250, m_sIconQuestion);
	ExcludeFromErrorReporting();

	SetRegistryKey(L"Monolith Productions\\FEAR");
	LoadStdProfileSettings(8);
	LoadSettings();
	LoadBuildSettings();

	if (m_pMainTemplate)
	{
		delete m_pMainTemplate;
		m_pMainTemplate = NULL;
	}
	RegisterFileTypes(false);

	m_pMainTemplate = new CSingleDocTemplate(128,
		RUNTIME_CLASS(CGDBEditDoc), RUNTIME_CLASS(CMainFrame), RUNTIME_CLASS(CGDBEditListView));
	if (!m_pMainTemplate)
		return FALSE;
	AddDocTemplate(m_pMainTemplate);

	CGDBEditCommandLineInfo CommandLine;
	ParseCommandLine(CommandLine);
	m_bSilent = CommandLine.m_bSilent;
	m_sLogFile = CommandLine.m_sLogFile;

	HWND hWnd = GetCommandLineWindow(CommandLine);
	if (hWnd)
		m_Window.Attach(hWnd);

	m_nCmdShow = SW_HIDE;
	m_pDocument = NULL;
	if (!ProcessShellCommand(CommandLine))
		return FALSE;

	if (ProcessCommandLine(CommandLine))
	{
		m_bExit = true;
		return FALSE;
	}

	if (m_pRecordTemplate)
	{
		delete m_pRecordTemplate;
		m_pRecordTemplate = NULL;
	}
	m_pRecordTemplate = new CMultiDocTemplate(188,
		RUNTIME_CLASS(CGDBEditDoc), RUNTIME_CLASS(CRecordFrame), RUNTIME_CLASS(CGDBEditListView));
	if (!m_pRecordTemplate)
		return FALSE;
	AddDocTemplate(m_pRecordTemplate);

	AfxGetMainWnd()->UpdateWindow();
	g_Menu.AddAccelerators(((CFrameWnd*)AfxGetMainWnd())->m_hAccelTable);

	if (m_dwFlags & OPTION_OPEN_LAST)
	{
		if (m_pRecentFileList && (*m_pRecentFileList)[0].GetLength())
			OnOpenRecentFile(ID_FILE_MRU_FILE1);
	}

	if (hWnd)
		m_Window.Detach();
	return TRUE;
}

bool CGDBEditApp::FormatAttribHtml(CString& sHTML, const wchar_t* szName, const wchar_t* szHelp, const wchar_t* szComment, const wchar_t* szRecordComment)
{
	sHTML = GetAttribHtml();
	CString sName;
	if (szName)
		sName = szName;
	sHTML.Replace(L"<%ATTRIBNAME%>", szName);
	if (szComment && szComment[0])
	{
		CString sText(szComment);
		FormatURL(sText);
		sHTML.Replace(L"<%ATTRIBCOMMENT%>", sText);
	}
	else
	{
		wchar_t szBegin[] = L"<%BEGINATTRIBCOMMENT%>";
		wchar_t szEnd[] = L"<%ENDATTRIBCOMMENT%>";
		int nBegin = sHTML.Find(szBegin);
		int nEnd = sHTML.Find(szEnd);
		if (nBegin != -1 && nEnd != -1 && nEnd > nBegin)
			sHTML.Delete(nBegin, nEnd - nBegin + LTARRAYSIZE(szEnd));
	}
	if (szRecordComment && szRecordComment[0])
	{
		CString sText(szRecordComment);
		FormatURL(sText);
		sHTML.Replace(L"<%RECORDCOMMENT%>", sText);
	}
	else
	{
		wchar_t szBegin[] = L"<%BEGINRECORDCOMMENT%>";
		wchar_t szEnd[] = L"<%ENDRECORDCOMMENT%>";
		int nBegin = sHTML.Find(szBegin);
		int nEnd = sHTML.Find(szEnd);
		if (nBegin != -1 && nEnd != -1 && nEnd > nBegin)
			sHTML.Delete(nBegin, nEnd - nBegin + LTARRAYSIZE(szEnd));
	}
	if (szHelp && szHelp[0])
	{
		CString sText(szHelp);
		FormatURL(sText);
		sHTML.Replace(L"<%ATTRIBHELP%>", sText);
	}
	else
	{
		wchar_t szBegin[] = L"<%BEGINATTRIBHELP%>";
		wchar_t szEnd[] = L"<%ENDATTRIBHELP%>";
		int nBegin = sHTML.Find(szBegin);
		int nEnd = sHTML.Find(szEnd);
		if (nBegin != -1 && nEnd != -1 && nEnd > nBegin)
			sHTML.Delete(nBegin, nEnd - nBegin + LTARRAYSIZE(szEnd));
	}
	FormatIcons(sHTML);
	return true;
}

bool CGDBEditApp::FormatStructHtml(CString& sHTML, const wchar_t* szStructHelp, const wchar_t* szName, const wchar_t* szHelp, const wchar_t* szComment)
{
	sHTML = GetStructHtml();
	sHTML.Delete(0);
	CString sHelp(szHelp);
	FormatURL(sHelp);
	CString sStructHelp(szStructHelp);
	FormatURL(sStructHelp);
	if (szComment && szComment[0])
	{
		CString sText(szComment);
		FormatURL(sText);
		sHTML.Replace(L"<%ATTRIBCOMMENT%>", sText);
	}
	else
	{
		wchar_t szBegin[] = L"<%BEGINATTRIBCOMMENT%>";
		wchar_t szEnd[] = L"<%ENDATTRIBCOMMENT%>";
		int nBegin = sHTML.Find(szBegin);
		int nEnd = sHTML.Find(szEnd);
		if (nBegin != -1 && nEnd != -1 && nEnd > nBegin)
			sHTML.Delete(nBegin, nEnd - nBegin + LTARRAYSIZE(szEnd));
	}
	sHTML.Replace(L"<%STRUCTATTRIBHELP%>", sStructHelp);
	sHTML.Replace(L"<%ATTRIBNAME%>", szName);
	sHTML.Replace(L"<%ATTRIBHELP%>", sHelp);
	FormatIcons(sHTML);
	return true;
}

void CGDBEditApp::Notify(uint32 nMsg, void* pData)
{
	for (uint32 i = 0; i < m_aNotify.size(); ++i)
		m_aNotify[i].m_pFn(nMsg, pData, m_aNotify[i].m_pUser);
}

void CGDBEditApp::SetRuntimeDir(const wchar_t* szDir)
{
	m_sRuntimeDir = szDir;
	if (!m_sRuntimeDir.IsEmpty())
	{
		switch (m_sRuntimeDir[m_sRuntimeDir.GetLength() - 1])
		{
		case '/':
		case '\\':
			m_sRuntimeDirSlash = m_sRuntimeDir;
			m_sRuntimeDir.Truncate(m_sRuntimeDir.GetLength() - 1);
			break;
		default:
			m_sRuntimeDirSlash = m_sRuntimeDir;
			if (wcsrchr(m_sRuntimeDir, '/'))
				m_sRuntimeDirSlash += L"/";
			else
				m_sRuntimeDirSlash += L"\\";
			break;
		}
	}
	else
	{
		m_sRuntimeDirSlash.Empty();
	}
	Notify(0, (void*)(const wchar_t*)m_sRuntimeDirSlash);
}

bool CGDBEditApp::RemoveNotify(NotifyFn pFn, void* pUser)
{
	std::vector<SNotify>::iterator it = std::find(m_aNotify.begin(), m_aNotify.end(), SNotify(pFn, pUser));
	if (it == m_aNotify.end())
		return false;
	m_aNotify.erase(it);
	return true;
}

bool CGDBEditApp::AddNotify(NotifyFn pFn, void* pUser)
{
	SNotify Notify(pFn, pUser);
	if (std::find(m_aNotify.begin(), m_aNotify.end(), Notify) != m_aNotify.end())
		return false;
	m_aNotify.push_back(Notify);
	return true;
}

CGDBEditApp::~CGDBEditApp()
{
}

CGDBEditApp::CGDBEditApp()
{
	m_dwFlags = 0;
	m_bSilent = false;
	m_hResult = S_OK;
	m_bExit = false;
	m_pMainTemplate = NULL;
	m_pRecordTemplate = NULL;
	EnableHtmlHelp();
	AddNotify(AppNotify, this);
}
