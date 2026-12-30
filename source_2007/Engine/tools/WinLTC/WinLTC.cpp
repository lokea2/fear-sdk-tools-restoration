// WinLTC.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "WinLTC.h"
#include "WinLTCDlg.h"
#include "WinLTCCommandLineInfo.h"
#include "ltbasedefs.h"
#include "ltstrutils.h"
#include "resourceextensions.h"
#include "ShellFileClass.h"
#include "ltassert.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

REGISTER_UNHANDLED_EXCEPTION_HANDLER(LTMiniDumpFlagWithFullMemory, "Programmers");

/////////////////////////////////////////////////////////////////////////////
// CWinLTCApp

BEGIN_MESSAGE_MAP(CWinLTCApp, CWinApp)
	//{{AFX_MSG_MAP(CWinLTCApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CWinLTCApp construction

CWinLTCApp::CWinLTCApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CWinLTCApp object

CWinLTCApp theApp;

/////////////////////////////////////////////////////////////////////////////
// Shell support

void CWinLTCApp::RegisterFileTypes(bool bOverwrite)
{
	uint32 nFlags = 0;
	if (bOverwrite)
		nFlags = CShellFileClass::eFlag_Overwrite;

	//the other tools are in the directory of this one
	char szToolsDir[512];
	GetModuleFileName(GetModuleHandle(NULL), szToolsDir, LTARRAYSIZE(szToolsDir));

	char* pszName = strrchr(szToolsDir, '\\');
	if (!pszName)
		pszName = strrchr(szToolsDir, '/');

	if (!pszName)
		pszName = szToolsDir;
	else
		pszName++;

	if (pszName)
		*pszName = '\0';

	CString sLTC(szToolsDir);
	CString sWinLTC(szToolsDir);
	CString sWinPacker(szToolsDir);

	sLTC += "ltc.exe";
	sWinLTC += "WinLTC.exe";
	sWinPacker += "WinPacker.exe";

	CString sPackFlags;
	sPackFlags.Format("-PauseOnWarnings -PackerDir \"%spackers\" -file", szToolsDir);

	char szProgID[256];

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_MODEL_UNCOMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Uncompressed Model", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "view", "&View", NULL);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", "-vf", "viewfloat", "View &Floats", NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "compress", "&Compress", sLTC);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", sPackFlags, "pack", "Pack", sWinPacker);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_MODEL_UNCOMPRESSED, nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_MODEL_COMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Compressed Model", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "view", "&View", NULL);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", "-vf", "viewfloat", "View &Floats", NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "uncompress", "&Uncompress", sLTC);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", sPackFlags, "pack", "Pack", sWinPacker);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_MODEL_COMPRESSED, nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_WORLD_UNCOMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Uncompressed World", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "view", "&View", NULL);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", "-vf", "viewfloat", "View &Floats", NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "compress", "&Compress", sLTC);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", sPackFlags, "pack", "Pack", sWinPacker);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_WORLD_UNCOMPRESSED, nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_WORLD_COMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Compressed World", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "view", "&View", NULL);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", "-vf", "viewfloat", "View &Floats", NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "uncompress", "&Uncompress", sLTC);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", sPackFlags, "pack", "Pack", sWinPacker);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_WORLD_COMPRESSED, nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_EFFECT_UNCOMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Uncompressed Effect", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "view", "&View", NULL);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", "-vf", "viewfloat", "View &Floats", NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "compress", "&Compress", sLTC);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", sPackFlags, "pack", "Pack", sWinPacker);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_EFFECT_UNCOMPRESSED, nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_EFFECT_COMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Compressed Effect", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "view", "&View", NULL);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", "-vf", "viewfloat", "View &Floats", NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "uncompress", "&Uncompress", sLTC);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", sPackFlags, "pack", "Pack", sWinPacker);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_EFFECT_COMPRESSED, nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_KEY_UNCOMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Uncompressed Key", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "view", "&View", NULL);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", "-vf", "viewfloat", "View &Floats", NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "compress", "&Compress", sLTC);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_KEY_UNCOMPRESSED, nFlags);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID), RESEXT_KEY_COMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Compressed Key", nFlags, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "view", "&View", NULL);
	CShellFileClass::RegisterVerbWithFlags(szProgID, nFlags, "%1", "-vf", "viewfloat", "View &Floats", NULL);
	CShellFileClass::RegisterVerb(szProgID, nFlags, "%1", "uncompress", "&Uncompress", sLTC);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_KEY_COMPRESSED, nFlags);
}

/////////////////////////////////////////////////////////////////////////////
// CWinLTCApp initialization

BOOL CWinLTCApp::InitInstance()
{
	//tell the shell about our files, but leave alone what is already there
	RegisterFileTypes(false);

	CWinLTCCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);

	CWinLTCDlg dlg;

	if (!cmdInfo.m_strFileName.IsEmpty())
	{
		//only show this file, without the dialog
		dlg.SetSourceFile(cmdInfo.m_strFileName);

		if (cmdInfo.IsViewFloats())
			dlg.OnViewFloats();
		else
			dlg.OnView();

		return FALSE;
	}

	m_pMainWnd = &dlg;
	dlg.DoModal();

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}
