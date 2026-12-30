// AssetView.cpp : defines the class behaviors for the application.
//

#include "stdafx.h"
#include "resource.h"
#include "AssetView.h"
#include "AssetViewDoc.h"
#include "AssetTreeView.h"
#include "MainFrm.h"
#include "AboutSharedDlg.h"
#include "MPMenu.h"
#include <mbctype.h>

BEGIN_MESSAGE_MAP(CAssetViewApp, CWinApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
	ON_COMMAND(ID_NULL_COMMAND, OnNullCommand)
END_MESSAGE_MAP()

CAssetViewApp::CAssetViewApp()
{
}

BOOL CAssetViewApp::WriteProfileFloat(LPCTSTR szSection, LPCTSTR szEntry, float fValue)
{
	return WriteProfileBinary(szSection, szEntry, (LPBYTE)&fValue, sizeof(fValue));
}

float CAssetViewApp::GetProfileFloat(LPCTSTR szSection, LPCTSTR szEntry, float fDefault)
{
	BYTE* pData = NULL;
	UINT nSize = 0;
	if(GetProfileBinary(szSection, szEntry, &pData, &nSize) && pData)
	{
		if(nSize != sizeof(float))
		{
			delete [] pData;
			return fDefault;
		}
		fDefault = *(float*)pData;
		delete [] pData;
	}
	return fDefault;
}

void CAssetViewApp::PumpMessages()
{
	MSG Msg;
	while(::PeekMessage(&Msg, NULL, 0, 0, PM_NOREMOVE))
		PumpMessage();
}

bool CAssetViewApp::LoadProject(LPCTSTR szFile)
{
	return LocateProject(szFile, m_ProjectDir, true);
}

void CAssetViewApp::FormatSize(uint64 nSize, CString& sSize)
{
	sSize.Format("%I64d KB", nSize / 1024);

	int nDigits = 0;
	for(int nChar = sSize.GetLength() - 1; nChar >= 0; --nChar)
	{
		if(_istdigit(sSize.LockBuffer()[nChar]))
			++nDigits;
		sSize.UnlockBuffer();

		if(nDigits == 4)
		{
			sSize.Insert(nChar + 1, ',');
			nDigits = 1;
		}
	}
}

REGISTER_UNHANDLED_EXCEPTION_HANDLER(LTMiniDumpFlagWithFullMemory, "Programmers");

CAssetViewApp theApp;

//{59383315-C642-485E-B925-A4BE7B3FD0C7}
static const GUID LIBID_AssetView =
{ 0x59383315, 0xC642, 0x485E, { 0xB9, 0x25, 0xA4, 0xBE, 0x7B, 0x3F, 0xD0, 0xC7 } };

BOOL CAssetViewApp::InitInstance()
{
	LTAssert::SetDisplayAssert(LTAssert::eDisplay_Always);

	InitCommonControls();

	CWinApp::InitInstance();

	if(!AfxOleInit())
	{
		AfxMessageBox(IDP_OLE_INIT_FAILED);
		return FALSE;
	}

	SetRegistryKey("Monolith Productions\\FEAR");
	LoadStdProfileSettings(16);

	m_pDocTemplate = new CSingleDocTemplate(IDR_MAINFRAME, RUNTIME_CLASS(CAssetViewDoc), RUNTIME_CLASS(CMainFrame), RUNTIME_CLASS(CAssetTreeView));
	if(!m_pDocTemplate)
		return FALSE;
	AddDocTemplate(m_pDocTemplate);

	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);

	if(cmdInfo.m_nShellCommand == CCommandLineInfo::AppUnregister)
		AfxOleUnregisterTypeLib(LIBID_AssetView, 1, 0);
	else
		AfxOleRegisterTypeLib(AfxGetInstanceHandle(), LIBID_AssetView);

	if(!ProcessShellCommand(cmdInfo))
		return FALSE;

	g_Menu.AddAccelerators(((CMainFrame*)AfxGetMainWnd())->m_hAccelTable);

	m_pMainWnd->ShowWindow(SW_SHOW);
	m_pMainWnd->UpdateWindow();
	return TRUE;
}

void CAssetViewApp::OnAppAbout()
{
	CAboutSharedDlg Dlg;
	Dlg.DoModal(NULL);
}

void CAssetViewApp::OnNullCommand()
{
}
