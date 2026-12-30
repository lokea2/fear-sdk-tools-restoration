#include "stdafx.h"
#include <afxdisp.h>
#include "AssetBuilder.h"
#include "AssetBuilderDlg.h"
#include "AssetBuilderOptionsDlg.h"
#include "AssetPackerList.h"
#include "CommandLine.h"
#include "BuilderLog.h"

REGISTER_UNHANDLED_EXCEPTION_HANDLER(LTMiniDumpFlagWithFullMemory);

BEGIN_MESSAGE_MAP(CAssetBuilderApp, CWinApp)
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

CAssetBuilderApp::CAssetBuilderApp() :
	m_nExitCode(0)
{
}

CAssetBuilderApp theApp;

BOOL CAssetBuilderApp::InitInstance()
{
	InitCommonControls();
	AfxInitRichEdit();

	CWinApp::InitInstance();

	AfxEnableControlContainer();

	SetRegistryKey("Monolith Productions\\FEAR");

	CAssetBuilderDlg Dlg;

	CCommandLine CommandLine;
	if(CommandLine.Parse(__argc, __argv))
	{
		if(!CommandLine.m_sLogFile.IsEmpty())
			CBuilderLog::GetSingleton().Open(CommandLine.m_sLogFile);
		if(CommandLine.m_bLogStream)
			CBuilderLog::GetSingleton().SetStreams(true, true);

		Dlg.m_sExtensions = CommandLine.m_sExtensions;
		Dlg.m_sPlatforms = CommandLine.m_sPlatforms;
		Dlg.m_bFullRebuild = CommandLine.m_bFullRebuild;
		Dlg.m_sProjectFile = CommandLine.m_sProjectFile;
		Dlg.m_bSourceControl = CommandLine.m_bSourceControl;
		Dlg.m_bPauseWhenDone = false;
	}
	else
	{
		CAssetBuilderOptionsDlg OptionsDlg;
		if(OptionsDlg.DoModal() != IDOK)
			return FALSE;

		if(!OptionsDlg.m_sLogFile.IsEmpty())
			CBuilderLog::GetSingleton().Open(OptionsDlg.m_sLogFile);

		Dlg.m_sExtensions = OptionsDlg.m_sExtensions;
		Dlg.m_sPlatforms = OptionsDlg.m_sPlatforms;
		Dlg.m_bFullRebuild = OptionsDlg.m_bFullRebuild;
		Dlg.m_sProjectFile = OptionsDlg.m_sProjectFile;
		Dlg.m_bSourceControl = OptionsDlg.m_bSourceControl;
		Dlg.m_bPauseWhenDone = OptionsDlg.m_bPauseWhenDone;
	}

	m_pMainWnd = &Dlg;
	Dlg.DoModal();

	if(Dlg.m_bFailed)
		m_nExitCode = 1;

	return FALSE;
}

int CAssetBuilderApp::ExitInstance()
{
	int nResult = CWinApp::ExitInstance();
	if(nResult)
		return nResult;

	CAssetPackerList::FreePackers();
	return m_nExitCode;
}

BOOL CAssetBuilderApp::WriteProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fValue)
{
	return WriteProfileBinary(pszSection, pszEntry, (LPBYTE)&fValue, sizeof(fValue));
}

float CAssetBuilderApp::GetProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fDefault)
{
	LPBYTE pData = NULL;
	UINT nSize = 0;
	if(GetProfileBinary(pszSection, pszEntry, &pData, &nSize) && pData)
	{
		if(nSize == sizeof(float))
		{
			fDefault = *(float*)pData;
			delete [] pData;
		}
		else
		{
			delete [] pData;
		}
	}
	return fDefault;
}
