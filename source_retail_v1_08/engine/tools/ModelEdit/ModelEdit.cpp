// ModelEdit.cpp : Defines the class behaviors for the application.
//

#include "precompile.h"
#include "modeledit.h"
#include "modeleditdlg.h"
#include "updatemodels.h"
#include "shellfileclass.h"
#include "resourceextensions.h"
#include <direct.h>
#include <algorithm>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

TCHAR szRegKeyCompany[] = _T( "Monolith Productions" );
TCHAR szRegKeyApp[] = _T( "FEAR" );
TCHAR szRegKeyVer[] = _T( "ModelEdit" );
char g_szStartPath[_MAX_PATH];	// working directory at launch
char g_szExePath[_MAX_PATH];	// path to executable


/////////////////////////////////////////////////////////////////////////////
// CModelEditApp

BEGIN_MESSAGE_MAP(CModelEditApp, CWinApp)
	//{{AFX_MSG_MAP(CModelEditApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CModelEditApp construction

CModelEditApp::CModelEditApp()
{
	m_RecentMenuMgr.SetApp(this);
}

REGISTER_UNHANDLED_EXCEPTION_HANDLER(LTMiniDumpFlagWithFullMemory, "Tools");

/////////////////////////////////////////////////////////////////////////////
// The one and only CModelEditApp object

CModelEditApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CModelEditApp initialization

// Filter of the recent file menu
static bool IsModelFile(LPCTSTR lpszPathName)
{
	return CResExtUtil::IsFileOfType(lpszPathName, RESEXT_MODEL_UNCOMPRESSED) ||
		   CResExtUtil::IsFileOfType(lpszPathName, RESEXT_MODEL_COMPRESSED);
}

BOOL CModelEditApp::InitInstance()
{
	AfxEnableControlContainer();
	InitCommonControls();

	CWinApp::InitInstance();

	CString sRegKey;
	sRegKey.Format("%s\\%s", szRegKeyCompany, szRegKeyApp);
	SetRegistryKey(sRegKey);

	ParseCommandLine(m_CommandLineInfo);

	_getcwd(g_szStartPath,_MAX_PATH);	// Save off the starting path...

	// save off the path to the executable
	char exePath[_MAX_PATH];
	if( GetModuleFileName( NULL, exePath, _MAX_PATH ) )
	{
		*strrchr( exePath,'\\') = '\0';
		strcpy( g_szExePath, exePath );
	}
	else
		g_szExePath[0] = '\0';

	RegisterFileTypes(false);

	m_RecentMenuMgr.AddList(ID_FILE_RECENT_MODEL, "Recent Model Files", "File%d", IsModelFile, 8, false, 60);

	CModelEditDlg dlg;
	m_pMainWnd = &dlg;
	dlg.DoModal();

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}

BOOL CModelEditApp::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	if(m_RecentMenuMgr.OnCmdMsg(nID, nCode, pExtra, pHandlerInfo))
		return TRUE;

	return CWinApp::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}

void CModelEditApp::RegisterFileTypes(bool bOverwrite)
{
	uint32 nFlags = 0;
	if(bOverwrite)
		nFlags = CShellFileClass::eFlag_Overwrite;

	char szProgID[256];

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_MODEL_UNCOMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Uncompressed Model", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "open", NULL, NULL);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_MODEL_UNCOMPRESSED, nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_MODEL_COMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Compressed Model", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "open", NULL, NULL);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_MODEL_COMPRESSED, nFlags);
}

bool CModelEditApp::ProcessCommandLine()
{
	if(!m_CommandLineInfo.m_sUpdateModelsDir.IsEmpty())
	{
		UpdateModels(m_CommandLineInfo.m_sUpdateModelsDir);
		return false;
	}

	return true;
}

bool CModelEditApp::AddSettingsCallback(TSettingsCallbackFn pFn, void* pUser)
{
	SSettingsCallback Callback(pFn, pUser);

	std::vector<SSettingsCallback>::iterator it = std::find(m_SettingsCallbacks.begin(), m_SettingsCallbacks.end(), Callback);
	if(it != m_SettingsCallbacks.end())
		return false;

	m_SettingsCallbacks.push_back(Callback);
	return true;
}

bool CModelEditApp::RemoveSettingsCallback(TSettingsCallbackFn pFn, void* pUser)
{
	SSettingsCallback Callback(pFn, pUser);

	std::vector<SSettingsCallback>::iterator it = std::find(m_SettingsCallbacks.begin(), m_SettingsCallbacks.end(), Callback);
	if(it == m_SettingsCallbacks.end())
		return false;

	m_SettingsCallbacks.erase(it);
	return true;
}

void CModelEditApp::CallSettingsCallbacks(UINT nMsg, DWORD dwParam)
{
	for(uint32 nCurr = 0; nCurr < m_SettingsCallbacks.size(); nCurr++)
	{
		m_SettingsCallbacks[nCurr].m_pFn(nMsg, dwParam, m_SettingsCallbacks[nCurr].m_pUser);
	}
}
