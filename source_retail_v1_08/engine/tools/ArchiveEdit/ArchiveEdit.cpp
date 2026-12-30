//------------------------------------------------------------------
// ArchiveEdit.cpp
//
// The application and its command line
//------------------------------------------------------------------
#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "ArchiveConfig.h"
#include "ArchiveTreeView.h"
#include "MainFrm.h"
#include "MFCUtil.h"
#include "MPMenu.h"
#include "AboutSharedDlg.h"
#include "ShellFileClass.h"
#include "ltstrutils.h"
#include <atlconv.h>
#include <shlwapi.h>

#define KILOBYTE	1024
#define MEGABYTE	(1024 * KILOBYTE)
#define GIGABYTE	(1024 * MEGABYTE)
static const uint64 TERABYTE = (uint64)1024 * GIGABYTE;

BEGIN_MESSAGE_MAP(CArchiveEditApp, CWinApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
END_MESSAGE_MAP()

CArchiveEditApp theApp;

CArchiveEditApp::CArchiveEditApp() :
	m_bSilent(false),
	m_hResult(S_OK),
	m_bCommandLine(false)
{
}

CArchiveEditApp::~CArchiveEditApp()
{
	if(m_wndParent.m_hWnd)
		m_wndParent.Detach();
}

int CArchiveEditApp::ExitInstance()
{
	CoUninitialize();

	if(m_hResult)
		return m_hResult;

	int nResult = CWinApp::ExitInstance();
	if(m_bCommandLine)
		return m_hResult;
	return nResult;
}

void CArchiveEditApp::PumpMessages()
{
	MSG Msg;
	while(::PeekMessage(&Msg, NULL, 0, 0, PM_NOREMOVE))
		PumpMessage();
}

void CArchiveEditApp::InsertSeparators(CString& sNumber)
{
	int nDigits = 0;
	for(int nChar = sNumber.GetLength() - 1; nChar >= 0; --nChar)
	{
		if(_istdigit(sNumber.LockBuffer()[nChar]))
			++nDigits;
		sNumber.UnlockBuffer();

		if(nDigits == 4)
		{
			sNumber.Insert(nChar + 1, _T(','));
			nDigits = 1;
		}
	}
}

void CArchiveEditApp::FormatSize(uint64 nSize, CString& sSize)
{
	if(nSize >= 100 * TERABYTE)
	{
		sSize.Format(_T("%.3f TB"), (double)nSize / (double)TERABYTE);
	}
	else if(nSize >= (uint64)100 * GIGABYTE)
	{
		sSize.Format(_T("%.3f"), (double)nSize / (double)GIGABYTE);
		if(sSize.Find(_T('.')) < 3)
			sSize.Delete(4, sSize.GetLength());
		else
			sSize.Delete(sSize.Find(_T('.')), sSize.GetLength());
		sSize += _T(" GB");
	}
	else if(nSize >= MEGABYTE)
	{
		sSize.Format(_T("%.3f"), (double)nSize / (double)MEGABYTE);
		if(sSize.Find(_T('.')) < 3)
			sSize.Delete(4, sSize.GetLength());
		else
			sSize.Delete(sSize.Find(_T('.')), sSize.GetLength());
		sSize += _T(" MB");
	}
	else if(nSize >= KILOBYTE)
	{
		sSize.Format(_T("%.3f"), (double)nSize / (double)KILOBYTE);
		if(sSize.Find(_T('.')) < 3)
			sSize.Delete(4, sSize.GetLength());
		else
			sSize.Delete(sSize.Find(_T('.')), sSize.GetLength());
		sSize += _T(" KB");
	}
	else
	{
		sSize.Format(_T("%I64d B"), nSize);
	}
}

int CArchiveEditApp::OnDocumentDeleted()
{
	return 0;
}

BOOL CArchiveEditApp::OnIdle(LONG lCount)
{
	return CWinApp::OnIdle(lCount) ? TRUE : FALSE;
}

void CArchiveEditApp::RegisterFileTypes(bool bForce)
{
	uint32 nFlags = 0;
	if(bForce)
		nFlags |= CShellFileClass::eFlag_Overwrite;

	TCHAR szProgID[256];

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), _T("Arch00"), 0, _T("Monolith"));
	CShellFileClass::RegisterClass(szProgID, _T("FEAR Archive"), nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, _T("%1"), _T("open"), NULL, NULL);
	CShellFileClass::AssociateExtension(szProgID, _T(".Arch00"), nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), _T("Arch00s"), 0, _T("Monolith"));
	CShellFileClass::RegisterClass(szProgID, _T("FEAR Archive Script"), nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, _T("%1"), _T("-Config"), _T("open"), NULL, NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, _T("%1"), _T("edit"), _T("&Edit"), _T("notepad.exe"));
	CShellFileClass::AssociateExtension(szProgID, _T(".Arch00s"), nFlags);
}

HWND CArchiveEditApp::GetParentWindow(CArchiveEditCommandLineInfo& Info)
{
	if(Info.m_sWindow.IsEmpty())
		return NULL;

	uint32 nLength = Info.m_sWindow.GetLength();
	uint32 nWindow = 0;
	if(nLength > 2 && Info.m_sWindow.GetAt(0) == _T('0') &&
		(Info.m_sWindow.GetAt(1) == _T('x') || Info.m_sWindow.GetAt(1) == _T('X')))
	{
		LPCTSTR pszWindow = Info.m_sWindow.GetBuffer();
		_stscanf(pszWindow + 2, _T("%x"), &nWindow);
	}
	else
		_stscanf(Info.m_sWindow, _T("%d"), &nWindow);

	if(!nWindow)
		return NULL;

	HWND hWnd = (HWND)nWindow;
	if(!::IsWindow(hWnd))
	{
		if(!m_bSilent)
			CMFCUtil::MessageBox(NULL, MB_ICONERROR, IDS_NO_WINDOW_TITLE, IDS_NO_WINDOW, Info.m_sWindow);
		return NULL;
	}

	return hWnd;
}

// as CWinApp::ProcessShellCommand, but it keeps the document that was opened
BOOL CArchiveEditApp::ProcessShellCommand(CCommandLineInfo& rCmdInfo)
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
		m_pDocument = (CArchiveEditDoc*)OpenDocumentFile(rCmdInfo.m_strFileName);
		if(!m_pDocument)
			bResult = FALSE;
		break;

	case CCommandLineInfo::FilePrintTo:
	case CCommandLineInfo::FilePrint:
		m_nCmdShow = SW_HIDE;
		ASSERT(m_pCmdInfo == NULL);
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
		break;
	}
	return bResult;
}

BOOL CArchiveEditApp::WriteProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fValue)
{
	TCHAR szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), _T("%f"), fValue);
	return WriteProfileString(pszSection, pszEntry, szValue);
}

float CArchiveEditApp::GetProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fDefault)
{
	TCHAR szDefault[30];
	LTSNPrintF(szDefault, LTARRAYSIZE(szDefault), _T("%f"), fDefault);

	CString sValue = GetProfileString(pszSection, pszEntry, szDefault);

	float fValue = fDefault;
	_stscanf(sValue, _T("%f"), &fValue);
	return fValue;
}

void CArchiveEditApp::OnAppAbout()
{
	CAboutSharedDlg Dialog;
	Dialog.DoModal(NULL);
}

bool CArchiveEditApp::ProcessCommandLine(CArchiveEditCommandLineInfo& Info)
{
	if(!Info.m_sDecompress.IsEmpty())
	{
		if(!m_pDocument)
		{
			if(!m_bSilent)
				CMFCUtil::MessageBox(NULL, MB_ICONERROR, IDS_EXTRACT_NO_DOCUMENT_TITLE, IDS_EXTRACT_NO_DOCUMENT);
			m_hResult = E_FAIL;
			return true;
		}

		if(m_hResult)
			return true;

		DWORD dwAttributes = GetFileAttributes(Info.m_sDecompress);
		if(dwAttributes == INVALID_FILE_ATTRIBUTES)
		{
			if(!CreateDirectory(Info.m_sDecompress, NULL))
			{
				if(!m_bSilent)
					CMFCUtil::MessageBox(NULL, MB_ICONERROR, IDS_FOLDER_NOT_FOUND_TITLE, IDS_FOLDER_NOT_FOUND, Info.m_sDecompress);
				m_hResult = E_INVALIDARG;
				return true;
			}
			dwAttributes = GetFileAttributes(Info.m_sDecompress);
		}

		if(!(dwAttributes & FILE_ATTRIBUTE_DIRECTORY))
		{
			if(!m_bSilent)
				CMFCUtil::MessageBox(NULL, MB_ICONERROR, IDS_NOT_A_FOLDER_TITLE, IDS_NOT_A_FOLDER, Info.m_sDecompress);
			m_hResult = E_INVALIDARG;
			return true;
		}

		int nSlash = 0;
		if(Info.m_sDecompress.ReverseFind(_T('\\')) >= 0)
			nSlash = Info.m_sDecompress.ReverseFind(_T('\\'));
		if(nSlash <= Info.m_sDecompress.ReverseFind(_T('/')))
			nSlash = Info.m_sDecompress.ReverseFind(_T('/'));
		if(nSlash == Info.m_sDecompress.GetLength() - 1)
			Info.m_sDecompress.Delete(nSlash);

		std::vector<CString> Files;
		m_pDocument->CreateFullFileList(Files);

		HRESULT hResult = m_pDocument->Extract(Files, Info.m_sDecompress, _T("\\"), &m_wndParent, TRUE);
		if(FAILED(hResult))
			m_hResult = hResult;
		return true;
	}

	if(!Info.m_sConfig.IsEmpty())
	{
		if(!Info.m_strFileName.IsEmpty())
		{
			m_hResult = E_INVALIDARG;
			return true;
		}

		if(GetFileAttributes(Info.m_sConfig) == INVALID_FILE_ATTRIBUTES)
		{
			if(!m_bSilent)
				CMFCUtil::MessageBox(NULL, MB_ICONERROR, IDS_SCRIPT_NOT_FOUND_TITLE, IDS_SCRIPT_NOT_FOUND, Info.m_sConfig);
			m_hResult = E_INVALIDARG;
			return true;
		}

		CArchiveConfig Config;
		if(!Config.Load(Info.m_sConfig))
		{
			CMFCUtil::MessageBox(NULL, MB_ICONERROR, IDS_PARSE_ERROR_TITLE, IDS_PARSE_ERROR, Info.m_sConfig);
			m_hResult = E_INVALIDARG;
			return true;
		}
		Config.m_bSort = true;

		CArchiveEditDoc* pDoc = CArchiveEditDoc::GetActive();
		if(pDoc)
		{
			pDoc->SetConfig(Config);

			HRESULT hResult = pDoc->AddFiles(_T("\\"), Config, &m_wndParent);
			if(FAILED(hResult))
			{
				m_hResult = hResult;
				return true;
			}

			if(Config.m_sPacked.IsEmpty())
				return false;

			hResult = pDoc->SaveArchive(Config.m_sPacked, &m_wndParent);
			if(FAILED(hResult))
				m_hResult = hResult;
		}
		return true;
	}

	return false;
}

BOOL CArchiveEditApp::InitInstance()
{
	CoInitialize(NULL);
	AfxOleInit();
	InitCommonControls();

	CWinApp::InitInstance();

	SetRegistryKey(_T("Monolith Productions\\FEAR"));
	LoadStdProfileSettings(8);

	RegisterFileTypes(false);

	CSingleDocTemplate* pDocTemplate = new CSingleDocTemplate(IDR_MAINFRAME, RUNTIME_CLASS(CArchiveEditDoc),
		RUNTIME_CLASS(CMainFrame), RUNTIME_CLASS(CArchiveTreeView));
	if(!pDocTemplate)
		return FALSE;
	AddDocTemplate(pDocTemplate);

	CArchiveEditCommandLineInfo Info;
	ParseCommandLine(Info);

	m_bSilent = Info.m_bSilent;

	HWND hParent = GetParentWindow(Info);
	if(hParent)
		m_wndParent.Attach(hParent);

	m_pDocument = NULL;
	if(!ProcessShellCommand(Info))
	{
		m_bCommandLine = true;
		return FALSE;
	}

	if(ProcessCommandLine(Info))
	{
		m_bCommandLine = true;
		return FALSE;
	}

	m_pMainWnd->ShowWindow(SW_SHOW);
	m_pMainWnd->UpdateWindow();

	g_Menu.AddAccelerators(((CFrameWnd*)AfxGetMainWnd())->m_hAccelTable);

	if(hParent)
		m_wndParent.Detach();

	m_bSilent = false;
	return TRUE;
}

CArchiveEditCommandLineInfo::CArchiveEditCommandLineInfo()
{
	m_nParam = PARAM_NONE;
	m_bSilent = false;
}

void CArchiveEditCommandLineInfo::ParseSwitch(const char* pszSwitch)
{
	if(LTStrIEquals(pszSwitch, "Decompress"))
	m_nParam = PARAM_DECOMPRESS;
	else if(LTStrIEquals(pszSwitch, "Target"))
	m_nParam = PARAM_TARGET;
	else if(LTStrIEquals(pszSwitch, "Config"))
	m_nParam = PARAM_CONFIG;
	else if(LTStrIEquals(pszSwitch, "Packed"))
	m_nParam = PARAM_PACKED;
	else if(LTStrIEquals(pszSwitch, "Window"))
	m_nParam = PARAM_WINDOW;
	else if(LTStrIEquals(pszSwitch, "Silent"))
		m_bSilent = true;
}

void CArchiveEditCommandLineInfo::ResolvePath(CString& sPath)
{
	TCHAR szPath[1024];
	if(PathIsRelative(sPath))
	{
		TCHAR szModule[1024];
		GetModuleFileName(GetModuleHandle(NULL), szModule, LTARRAYSIZE(szModule));
		PathRemoveFileSpec(szModule);
		LTStrCat(szModule, _T("\\"), LTARRAYSIZE(szModule));

		sPath = szModule + sPath;
		PathCanonicalize(szPath, sPath);
		sPath = szPath;
	}

	if(GetLongPathName(sPath, szPath, LTARRAYSIZE(szPath)))
		sPath = szPath;
}

void CArchiveEditCommandLineInfo::ParseArgument(LPCWSTR pszArgument)
{
	if(m_nParam == PARAM_DECOMPRESS && m_sDecompress.IsEmpty())
	{
		m_sDecompress = pszArgument;
		ResolvePath(m_sDecompress);
	}
	else if(m_nParam == PARAM_TARGET && m_sTarget.IsEmpty())
	{
		m_sTarget = pszArgument;
		ResolvePath(m_sTarget);
	}
	else if(m_nParam == PARAM_CONFIG && m_sConfig.IsEmpty())
	{
		m_sConfig = pszArgument;
		ResolvePath(m_sConfig);
	}
	else if(m_nParam == PARAM_PACKED && m_sPacked.IsEmpty())
	{
		m_sPacked = pszArgument;
		ResolvePath(m_sPacked);
	}
	else if(m_nParam == PARAM_WINDOW && m_sWindow.IsEmpty())
	{
		m_sWindow = pszArgument;
	}
	else if(m_strFileName.IsEmpty())
	{
		m_strFileName = pszArgument;
		ResolvePath(m_strFileName);
	}
}

void CArchiveEditCommandLineInfo::ParseArgument(LPCSTR pszArgument)
{
	if(m_nParam == PARAM_DECOMPRESS && m_sDecompress.IsEmpty())
	{
		m_sDecompress = pszArgument;
		ResolvePath(m_sDecompress);
	}
	else if(m_nParam == PARAM_TARGET && m_sTarget.IsEmpty())
	{
		m_sTarget = pszArgument;
		ResolvePath(m_sTarget);
	}
	else if(m_nParam == PARAM_CONFIG && m_sConfig.IsEmpty())
	{
		m_sConfig = pszArgument;
		ResolvePath(m_sConfig);
	}
	else if(m_nParam == PARAM_PACKED && m_sPacked.IsEmpty())
	{
		m_sPacked = pszArgument;
		ResolvePath(m_sPacked);
	}
	else if(m_nParam == PARAM_WINDOW && m_sWindow.IsEmpty())
	{
		m_sWindow = pszArgument;
	}
	else if(m_strFileName.IsEmpty())
	{
		m_strFileName = pszArgument;
		ResolvePath(m_strFileName);
	}
}

void CArchiveEditCommandLineInfo::ParseParam(LPCWSTR pszParam, BOOL bFlag, BOOL bLast)
{
	if(bFlag)
	{
		USES_CONVERSION;
		ParseSwitch(W2CA(pszParam));
	}
	else
	{
		ParseArgument(pszParam);
	}

	ParseLast(bLast);
}

void CArchiveEditCommandLineInfo::ParseParam(LPCSTR pszParam, BOOL bFlag, BOOL bLast)
{
	if(bFlag)
		ParseSwitch(pszParam);
	else
		ParseArgument(pszParam);

	ParseLast(bLast);
}
