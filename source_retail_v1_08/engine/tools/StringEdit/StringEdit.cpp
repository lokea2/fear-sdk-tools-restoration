#include "stdafx.h"
#include "resource.h"
#include "StringEdit.h"
#include "StringEditCommandLineInfo.h"
#include "StringEditDoc.h"
#include "StringEditView.h"
#include "MainFrm.h"
#include "MPMenu.h"
#include "MFCUtil.h"
#include "UpdateDependencies.h"
#include "ShellFileClass.h"
#include "AboutSharedDlg.h"
#include "SharedSourceControlMgr.h"
#include "resourceextensions.h"

#ifndef _countof
#define _countof(array) (sizeof(array)/sizeof(array[0]))
#endif

extern CMPMenu g_Menu;

REGISTER_UNHANDLED_EXCEPTION_HANDLER(LTMiniDumpFlagWithFullMemory, "Tools");

CStringEditApp theApp;

BEGIN_MESSAGE_MAP(CStringEditApp, CWinApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
	ON_COMMAND(ID_REGISTER_FILE_TYPES, OnRegisterFileTypes)
END_MESSAGE_MAP()

CStringEditApp::CStringEditApp()
{
	m_bSilent = false;
	m_hResult = S_OK;
	m_bExit = false;
	m_pDocument = NULL;
	m_bReadOnly = false;
}

BOOL CStringEditApp::InitInstance()
{
	LTAssert::SetDisplayAssert(LTAssert::eDisplay_Always);

	InitCommonControls();
	CoInitialize(NULL);
	CWinApp::InitInstance();

	FindToolsDirectory();

	CSharedSourceControlMgr::GetSingleton().SetNames(L"StringEdit", L"Change set created by StringEdit");

	SetRegistryKey(L"Monolith Productions\\FEAR");
	LoadStdProfileSettings(8);

	RegisterFileTypes(false);

	CSingleDocTemplate* pDocTemplate = new CSingleDocTemplate(128,
		RUNTIME_CLASS(CStringEditDoc), RUNTIME_CLASS(CMainFrame), RUNTIME_CLASS(CStringEditView));
	if(!pDocTemplate)
		return FALSE;
	AddDocTemplate(pDocTemplate);

	CStringEditCommandLineInfo CommandLine;
	ParseCommandLine(CommandLine);

	m_bSilent = CommandLine.m_bSilent;
	m_nCmdShow = SW_HIDE;
	m_pDocument = NULL;

	if(!ProcessShellCommand(CommandLine))
		return FALSE;

	if(ProcessCommandLine(CommandLine))
	{
		m_bExit = true;
		return FALSE;
	}

	if(m_pMainWnd)
		m_pMainWnd->UpdateWindow();

	g_Menu.AddAccelerators(((CFrameWnd*)AfxGetMainWnd())->m_hAccelTable);
	return TRUE;
}

int CStringEditApp::ExitInstance()
{
	if(m_hResult != S_OK)
		return m_hResult;

	int nResult = CWinApp::ExitInstance();
	if(m_bExit)
		return m_hResult;

	return nResult;
}

void CStringEditApp::OnFinalRelease()
{
	CoUninitialize();
	CWinApp::OnFinalRelease();
}

void CStringEditApp::PumpMessages()
{
	MSG msg;
	while(PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE))
		PumpMessage();
}

bool CStringEditApp::RegisterFileTypes(bool bOverwrite)
{
	uint32 nFlags = 0;
	if(bOverwrite)
		nFlags |= CShellFileClass::eFlag_Overwrite;

	wchar_t szProgID[256];
	CShellFileClass::BuildProgID(szProgID, 256, RESEXT_UNICODE(RESEXT_STRINGEDIT_SOURCE), 0, L"Monolith");
	CShellFileClass::RegisterClass(szProgID, L"FEAR String Database", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, L"%1", L"open", NULL, NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, L"%1", L"edit", L"&Edit", L"notepad.exe");
	return CShellFileClass::AssociateExtension(szProgID, L"." RESEXT_UNICODE(RESEXT_STRINGEDIT_SOURCE), nFlags);
}

BOOL CStringEditApp::ProcessShellCommand(CCommandLineInfo& rCmdInfo)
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
#line 165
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

void CStringEditApp::OnAppAbout()
{
	CAboutSharedDlg AboutDlg;
	AboutDlg.DoModal(NULL);
}

// Defined in MFC (docmgr.cpp, filecore.cpp)
BOOL AFXAPI AfxFullPath(LPTSTR lpszPathOut, LPCTSTR lpszFileIn);
BOOL AFXAPI AfxResolveShortcut(CWnd* pWnd, LPCTSTR pszShortcutFile, LPTSTR pszPath, int cchPath);

// This is CDocManager::OpenDocumentFile without the check for an open document
CDocument* CStringEditApp::OpenDocumentFile(LPCTSTR lpszFileName)
{
	POSITION pos = m_pDocManager->GetFirstDocTemplatePosition();
	CDocTemplate::Confidence bestMatch = CDocTemplate::noAttempt;
	CDocTemplate* pBestTemplate = NULL;
	CDocument* pOpenDocument = NULL;

	TCHAR szPath[_MAX_PATH];
#line 272
	LTASSERT(lstrlen(lpszFileName) < _countof(szPath), "CStringEditApp::OpenDocumentFile");
	TCHAR szTemp[_MAX_PATH];
	if(lpszFileName[0] == '\"')
		++lpszFileName;
	lstrcpyn(szTemp, lpszFileName, _MAX_PATH);
	LPTSTR lpszLast = _tcsrchr(szTemp, '\"');
	if(lpszLast != NULL)
		*lpszLast = 0;
	if(AfxFullPath(szPath, szTemp) == FALSE)
	{
#line 283
		LTERROR("CStringEditApp::OpenDocumentFile");
		return NULL;
	}
	TCHAR szLinkName[_MAX_PATH];
	if(AfxResolveShortcut(AfxGetMainWnd(), szPath, szLinkName, _MAX_PATH))
		lstrcpy(szPath, szLinkName);

	while(pos != NULL)
	{
		CDocTemplate* pTemplate = m_pDocManager->GetNextDocTemplate(pos);
#line 295
		LTASSERT(pTemplate->IsKindOf(RUNTIME_CLASS(CDocTemplate)), "CStringEditApp::OpenDocumentFile");

		CDocTemplate::Confidence match;
		LTASSERT(pOpenDocument == NULL, "CStringEditApp::OpenDocumentFile");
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

	pOpenDocument = pBestTemplate->OpenDocumentFile(szPath);
	return pOpenDocument;
}

void CStringEditApp::FindToolsDirectory()
{
	wchar_t szFile[1024];
	GetModuleFileName(GetModuleHandle(NULL), szFile, 1024);

	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	_wsplitpath(szFile, szDrive, szDir, NULL, NULL);

	m_sToolsDirectory += szDrive;
	m_sToolsDirectory += szDir;
}

void CStringEditApp::OnRegisterFileTypes()
{
	RegisterFileTypes(true);
}

bool CStringEditApp::ProcessCommandLine(CStringEditCommandLineInfo& CommandLine)
{
	if(CommandLine.m_bPack)
	{
		if(!m_pDocument)
		{
			if(!m_bSilent)
				CMFCUtil::MessageBox(NULL, MB_OK | MB_ICONERROR, 184, 183);
			m_hResult = E_FAIL;
			return true;
		}

		if(m_hResult != S_OK)
			return true;

		CString sFile;
		if(CommandLine.m_sOutputFile.IsEmpty())
		{
			wchar_t szFile[512];
			LTStrCpy(szFile, m_pDocument->GetPathName(), 512);
			CResExtUtil::SetFileExtension(szFile, 512, RESEXT_UNICODE(RESEXT_STRINGEDIT_PACKLOC));
			sFile = szFile;
		}
		else
		{
			sFile = CommandLine.m_sOutputFile;
		}

		if(!((CStringEditDoc*)m_pDocument)->OnCompileDocument(sFile))
			m_hResult = E_FAIL;
		return true;
	}

	if(!CommandLine.m_sDependencyDir.IsEmpty())
	{
		UpdateDependencies(CommandLine.m_sDependencyDir);
		return true;
	}

	return false;
}
