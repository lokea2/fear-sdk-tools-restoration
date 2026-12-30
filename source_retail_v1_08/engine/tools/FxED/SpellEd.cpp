// SpellEd.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "SpellEd.h"

#include "MainFrm.h"
#include "ChildFrm.h"
#include "SpellEdDoc.h"
#include "SpellEdView.h"
#include "SpellEdLTA.h"
#include "SpellEdPacker.h"
#include "Splash.h"
#include "GameInfoDlg.h"
#include "AboutSharedDlg.h"
#include "FxEdCommandLineInfo.h"
#include "UpdateFx.h"
#include "MPMenu.h"
#include "MFCUtil.h"
#include "SharedSourceControlMgr.h"
#include "resourceextensions.h"

extern CMPMenu g_Menu;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSpellEdApp

BEGIN_MESSAGE_MAP(CSpellEdApp, CWinApp)
	//{{AFX_MSG_MAP(CSpellEdApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ON_COMMAND(ID_FILE_NEW, OnFileNew)
	ON_COMMAND(ID_EFFECT_NEW, OnEffectNew)
	ON_UPDATE_COMMAND_UI(ID_FILE_SAVESPELLS, OnUpdateFileSave)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ON_COMMAND(ID_FILE_SAVESPELLS, OnFileSave)
	ON_COMMAND(ID_FILE_SAVESPELLS_AS, OnFileSaveAs)
	ON_COMMAND(ID_FILE_PACK, OnFilePack)
	ON_COMMAND(ID_FILE_PACK_AS, OnFilePackAs)
	ON_COMMAND(ID_FILE_SAVEANDPACK, OnFileSaveAndPack)
	ON_COMMAND(ID_FILE_SAVEPACKLAUNCH, OnFileSavePackLaunch)
	ON_COMMAND(ID_FILE_LAUNCH, OnFileLaunch)
	ON_COMMAND(ID_FILE_EDITGAMEINFO, OnFileEditgameinfo)
	ON_COMMAND(ID_SOURCECONTROL_ADD, OnSourceControlAdd)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_ADD, OnUpdateSourceControlAdd)
	ON_COMMAND(ID_SOURCECONTROL_SUBMIT, OnSourceControlSubmit)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_SUBMIT, OnUpdateSourceControlSubmit)
	ON_COMMAND(ID_SOURCECONTROL_UNDO, OnSourceControlUndo)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_UNDO, OnUpdateSourceControlUndo)
	ON_COMMAND(ID_SOURCECONTROL_CHECKOUT, OnSourceControlCheckOut)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_CHECKOUT, OnUpdateSourceControlCheckOut)
	ON_COMMAND(ID_SOURCECONTROL_GETLATEST, OnSourceControlGetLatest)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_GETLATEST, OnUpdateSourceControlGetLatest)
	ON_COMMAND(ID_SOURCECONTROL_HISTORY, OnSourceControlHistory)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_HISTORY, OnUpdateSourceControlHistory)
	ON_COMMAND(ID_SOURCECONTROL_CONNECT, OnSourceControlConnect)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_CONNECT, OnUpdateSourceControlConnect)
	ON_COMMAND(ID_SOURCECONTROL_DISCONNECT, OnSourceControlDisconnect)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_DISCONNECT, OnUpdateSourceControlDisconnect)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSpellEdApp construction

CSpellEdApp::CSpellEdApp()
{
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CSpellEdApp object

REGISTER_UNHANDLED_EXCEPTION_HANDLER(LTMiniDumpFlagWithFullMemory, "Tools");

CSpellEdApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CSpellEdApp initialization

BOOL CSpellEdApp::InitInstance()
{
	{
		CCommandLineInfo cmdInfo;
		ParseCommandLine(cmdInfo);
		CSplashWnd::EnableSplashScreen(cmdInfo.m_bShowSplash);
	}

	CSharedSourceControlMgr::GetSingleton().SetNames(L"FXEdit", L"Change set created by FXEdit");

	AfxEnableControlContainer();

	// Create the image list

	m_collImages.Create(16, 16, ILC_COLOR24 | ILC_MASK, 5, 5);
	m_collImages.SetBkColor(GetSysColor(COLOR_WINDOW));

	// Add the images, the folders are those of the system

	SHFILEINFO FileInfo = { 0 };

	SHGetFileInfo("C:\\Windows", FILE_ATTRIBUTE_DIRECTORY, &FileInfo, sizeof(FileInfo),
		SHGFI_USEFILEATTRIBUTES | SHGFI_ICON | SHGFI_SMALLICON);
	m_collImages.Add(FileInfo.hIcon);

	SHGetFileInfo("C:\\Windows", FILE_ATTRIBUTE_DIRECTORY, &FileInfo, sizeof(FileInfo),
		SHGFI_USEFILEATTRIBUTES | SHGFI_ICON | SHGFI_SMALLICON | SHGFI_OPENICON);
	m_collImages.Add(FileInfo.hIcon);

	m_collImages.Add(LoadIcon(IDI_SPELL));
	m_collImages.Add(LoadIcon(IDI_RESOURCE));

	// Change the registry key under which our settings are stored.
	SetRegistryKey(_T("Monolith Productions\\FEAR"));

	LoadStdProfileSettings();  // Load standard INI file options (including MRU)

	CFxEdCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);

	// Register document templates

	m_pDocTemplate = new CMultiDocTemplate(
		IDR_MAINFRAME,
		RUNTIME_CLASS(CSpellEdDoc),
		RUNTIME_CLASS(CChildFrame), // custom MDI child frame
		RUNTIME_CLASS(CSpellEdView));
	AddDocTemplate(m_pDocTemplate);

	// create main MDI Frame window
	CMainFrame* pMainFrame = new CMainFrame;
	if (!pMainFrame->LoadFrame(IDR_MAINFRAME))
		return FALSE;
	m_pMainWnd = pMainFrame;

	if (!cmdInfo.m_sUpdateDir.IsEmpty())
	{
		UpdateFxDirectory(cmdInfo.m_sUpdateDir);
		return FALSE;
	}

	pMainFrame->ShowWindow(SW_SHOWMAXIMIZED);
	pMainFrame->UpdateWindow();

	g_Menu.AddAccelerators(((CFrameWnd *)AfxGetMainWnd())->m_hAccelTable);

	char pszPath[MAX_PATH + 1];
	GetModuleFileName(AfxGetInstanceHandle(), pszPath, MAX_PATH);

	//now load up the last file if applicable
	CString sLastOpenedFile = GetProfileString("", "LastOpenedFile", "");
	if (sLastOpenedFile.GetLength() > 0)
		LoadSpells(sLastOpenedFile);
	else
		OnFileNew();

	return TRUE;
}

// App command to run the dialog
void CSpellEdApp::OnAppAbout()
{
	CAboutSharedDlg aboutDlg;
	aboutDlg.DoModal(NULL);
}

/////////////////////////////////////////////////////////////////////////////
// CSpellEdApp commands

//------------------------------------------------------------------
//
//   FUNCTION : OnFileOpen()
//
//------------------------------------------------------------------

void CSpellEdApp::OnFileOpen() 
{
	char sDir[MAX_PATH + 1];
	GetCurrentDirectory(MAX_PATH + 1, sDir);

	CFileDialog dlg(TRUE, "Fx00c", "*.Fx00a;*.Fx00c", OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY,
		"Effect Files (*.Fx00a,*.Fx00c)|*.Fx00a;*.Fx00c|All Files (*.*)|*.*||");
	dlg.GetOFN().lpstrInitialDir = sDir;

	if (dlg.DoModal() == IDOK)
		LoadSpells(dlg.GetPathName());
}

//------------------------------------------------------------------
//
//   FUNCTION : LoadSpells()
//
//------------------------------------------------------------------

BOOL CSpellEdApp::LoadSpells(const char *sFilename)
{
	m_sDicFile = sFilename;

	CMainFrame *pMainWnd = (CMainFrame *)AfxGetMainWnd();
	if (!pMainWnd)
		return FALSE;

	CloseAllViews();
	m_spellMgr.Term();

	CMainFrame *pFrame = (CMainFrame *)AfxGetMainWnd();
	if (pFrame)
	{
		pFrame->GetEffectListDlg()->Clear();
		pFrame->GetPrefabListDlg()->Clear();
	}

	if (!LocateProject(sFilename, m_ProjectDir, true))
	{
		CString sError;
		sError.Format("Unable to find a project locator file in the same directory or above the file %s. Please make sure that there is a %s file.",
			sFilename, "proj00");
		::MessageBox(NULL, sError, "Error Loading", MB_OK | MB_ICONERROR);
		return FALSE;
	}

	CSharedSourceControlMgr::GetSingleton().SetProject(m_ProjectDir);

	if (CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONQUESTION, IDS_CHECKOUT_TITLE, IDS_CHECKOUT, sFilename) == IDYES)
		CSharedSourceControlMgr::GetSingleton().CheckOutFile(sFilename);

	if (!m_fxMgr.Init(m_ProjectDir.m_sClientFx.c_str()))
	{
		CString sError;
		sError.Format("Unable to load the ClientFX library %s for handling this file", m_ProjectDir.m_sClientFx.c_str());
		::MessageBox(NULL, sError, "Error Loading", MB_OK | MB_ICONERROR);
		return FALSE;
	}

	m_sResourceRoot = m_ProjectDir.m_sResourceRoot.c_str();

	CString sLoadError;
	if (!LoadEffectFile(sFilename, m_spellMgr, m_fxMgr, &pMainWnd->GetEffectListDlg()->m_tree,
		&pMainWnd->GetPrefabListDlg()->m_tree, sLoadError))
	{
		CString sError;
		sError.Format("Failed loading the file %s:\r\n%s", sFilename, sLoadError);
		::MessageBox(NULL, sError, "Error Loading", MB_OK | MB_ICONERROR);

		OnFileNew();
		m_sDicFile = "";
		return FALSE;
	}

	WriteProfileString("", "LastOpenedFile", sFilename);
	return TRUE;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnFileNew()
//
//------------------------------------------------------------------

void CSpellEdApp::OnFileNew() 
{
	m_sDicFile = "";

	CMainFrame *pMainWnd = (CMainFrame *)AfxGetMainWnd();
	if (!pMainWnd)
		return;

	CloseAllViews();
	m_spellMgr.Term();

	CMainFrame *pFrame = (CMainFrame *)AfxGetMainWnd();
	if (pFrame)
	{
		pFrame->GetEffectListDlg()->Clear();
		pFrame->GetPrefabListDlg()->Clear();
	}

	pMainWnd->GetEffectListDlg()->m_tree.InsertItem("[Effects]", 0, 1, NULL);
	pMainWnd->GetPrefabListDlg()->m_tree.InsertItem("[Prefabs]", 0, 1, NULL);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnEffectNew()
//
//------------------------------------------------------------------

void CSpellEdApp::OnEffectNew()
{
	CSpell *pSpell = m_spellMgr.AddSpell();

	CMainFrame *pMainWnd = (CMainFrame *)AfxGetMainWnd();
	CTreeCtrl &tree = pMainWnd->GetEffectListDlg()->m_tree;

	HTREEITEM hItem = tree.InsertItem(pSpell->GetName(), 2, 2, tree.GetRootItem());
	tree.SetItemData(hItem, (DWORD)pSpell);
	tree.EnsureVisible(hItem);

	CDocument *pDoc = m_pDocTemplate->CreateNewDocument();
	CChildFrame *pFrame = (CChildFrame *)m_pDocTemplate->CreateNewFrame(pDoc, NULL);
	pFrame->GetView()->Init(pSpell);
	pFrame->GetView()->GetDocument()->SetTitle(pSpell->GetName());
	m_pDocTemplate->InitialUpdateFrame(pFrame, NULL);

	pMainWnd->RecalcLayout();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnFileSave()
//
//------------------------------------------------------------------

void CSpellEdApp::OnFileSave() 
{
	SaveSpells();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnFileSaveAs()
//
//------------------------------------------------------------------

void CSpellEdApp::OnFileSaveAs() 
{
	SaveSpellsAs();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnUpdateFileSave()
//
//------------------------------------------------------------------

void CSpellEdApp::OnUpdateFileSave(CCmdUI* pCmdUI) 
{
	pCmdUI->Enable(!m_sDicFile.IsEmpty());
}

//------------------------------------------------------------------
//
//   FUNCTION : SaveSpellsAs()
//
//------------------------------------------------------------------

bool CSpellEdApp::SaveSpellsAs()
{
	CString sFile = m_sDicFile;

	CFileStatus fs;
	if (sFile.IsEmpty() || !CFile::GetStatus(sFile, fs))
		sFile = "*.Fx00c";

	char sDir[MAX_PATH + 1];
	GetCurrentDirectory(MAX_PATH + 1, sDir);

	CFileDialog dlg(FALSE, "*.Fx00c", sFile, OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY,
		"Effect Files (*.Fx00a,*.Fx00c)|*.Fx00a;*.Fx00c|All Files (*.*)|*.*||");
	dlg.GetOFN().lpstrInitialDir = sDir;

	if (dlg.DoModal() == IDOK)
	{
		m_sDicFile = dlg.GetPathName();
		return SaveSpells();
	}
	return false;
}

//------------------------------------------------------------------
//
//   FUNCTION : SaveSpells()
//
//------------------------------------------------------------------

bool CSpellEdApp::SaveSpells()
{
	CMainFrame *pMainWnd = (CMainFrame *)AfxGetMainWnd();
	if (!pMainWnd)
		return false;

	if (m_sDicFile.IsEmpty())
		return SaveSpellsAs();

	CSharedSourceControlMgr::GetSingleton().EditFile(m_sDicFile);

	if (!SaveEffectFile(m_sDicFile, &pMainWnd->GetEffectListDlg()->m_tree, &pMainWnd->GetPrefabListDlg()->m_tree))
	{
		CString sError;
		sError.Format("An error occurred saving the file %s. Please make sure that the file is writable and there is room on the drive.",
			m_sDicFile);
		HWND hWnd = pMainWnd->m_hWnd;
		::MessageBox(hWnd, sError, "Error Saving", MB_OK | MB_ICONWARNING);
		return false;
	}

	WriteProfileString("", "LastOpenedFile", m_sDicFile);
	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : PackSpells()
//
//------------------------------------------------------------------

bool CSpellEdApp::PackSpells()
{
	if (m_sDicFile.IsEmpty())
		return PackSpellsAs();

	CString sPackedFile = m_sDicFile;
	sPackedFile.Replace('/', '\\');

	int nDot = sPackedFile.ReverseFind('.');
	if (nDot > sPackedFile.ReverseFind('\\'))
		sPackedFile = sPackedFile.Left(nDot);
	sPackedFile += ".Fx00p";

	CSharedSourceControlMgr::GetSingleton().EditFile(sPackedFile);

	if (!PackEffectFile(sPackedFile, m_spellMgr, m_fxMgr))
	{
		CWnd *pMainWnd = AfxGetMainWnd();

		CString sError;
		sError.Format("An error occurred packing the file %s. Please make sure that the file is writable and there is room on the drive.",
			sPackedFile);
		::MessageBox(pMainWnd ? pMainWnd->m_hWnd : NULL, sError, "Error Packing", MB_OK | MB_ICONWARNING);
		return false;
	}
	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : PackSpellsAs()
//
//------------------------------------------------------------------

bool CSpellEdApp::PackSpellsAs()
{
	CFileDialog dlg(FALSE, "*.Fx00p", NULL, OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY,
		"Packed Effect Files (*.Fx00p)|*.Fx00p|All Files (*.*)|*.*||");

	if (dlg.DoModal() == IDOK)
		return PackEffectFile(dlg.GetPathName(), m_spellMgr, m_fxMgr);

	return false;
}

void CSpellEdApp::OnFilePack()
{
	PackSpells();
}

void CSpellEdApp::OnFilePackAs()
{
	PackSpellsAs();
}

void CSpellEdApp::OnFileSaveAndPack()
{
	if (SaveSpells())
		PackSpells();
}

void CSpellEdApp::OnFileSavePackLaunch()
{
	if (SaveSpells() && PackSpells())
		OnFileLaunch();
}

//------------------------------------------------------------------
//
//   FUNCTION : GetViewBySpell()
//
//------------------------------------------------------------------

CSpellEdView* CSpellEdApp::GetViewBySpell(CSpell *pSpell)
{
	POSITION pos = m_pDocTemplate->GetFirstDocPosition();
	while (pos)
	{
		CDocument *pDoc = m_pDocTemplate->GetNextDoc(pos);
		if (pDoc)
		{
			POSITION viewPos = pDoc->GetFirstViewPosition();
			CSpellEdView *pView = (CSpellEdView *)pDoc->GetNextView(viewPos);
			if (pView->GetSpell() == pSpell)
				return pView;
		}
	}
	return NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : UpdateViewNames()
//
//------------------------------------------------------------------

void CSpellEdApp::UpdateViewNames()
{
	POSITION pos = m_pDocTemplate->GetFirstDocPosition();
	while (pos)
	{
		CDocument *pDoc = m_pDocTemplate->GetNextDoc(pos);
		if (pDoc)
		{
			POSITION viewPos = pDoc->GetFirstViewPosition();
			CSpellEdView *pView = (CSpellEdView *)pDoc->GetNextView(viewPos);
			pDoc->SetTitle(pView->GetSpell()->GetName());
		}
	}
}

int CSpellEdApp::ExitInstance()
{
	return CWinApp::ExitInstance();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnFileLaunch()
//
//------------------------------------------------------------------

void CSpellEdApp::OnFileLaunch()
{
	CString sExe = m_ProjectDir.m_sPCBinary.c_str();
	CString sCmdLine = GetProfileString("", "CommandLine", "");

	if (sExe.IsEmpty())
		return;

	sExe.Replace('/', '\\');

	CString sDir;
	int nSlash = sExe.ReverseFind('\\');
	if (nSlash >= 0)
		sDir = sExe.Left(nSlash);

	char sCurrentDir[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, sCurrentDir);
	SetCurrentDirectory(sDir);

	STARTUPINFO StartupInfo;
	memset(&StartupInfo, 0, sizeof(StartupInfo));
	StartupInfo.cb = sizeof(StartupInfo);

	PROCESS_INFORMATION ProcessInfo;
	CreateProcess(sExe, (LPTSTR)(LPCTSTR)sCmdLine, NULL, NULL, FALSE, 0, NULL, NULL, &StartupInfo, &ProcessInfo);

	SetCurrentDirectory(sCurrentDir);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnFileEditgameinfo()
//
//------------------------------------------------------------------

void CSpellEdApp::OnFileEditgameinfo()
{
	CString sCmdLine;
	sCmdLine = GetProfileString("", "CommandLine", "");

	CGameInfoDlg dlg(sCmdLine);
	if (dlg.DoModal())
		WriteProfileString("", "CommandLine", dlg.m_sCmdLine);
}

//------------------------------------------------------------------
//
//   FUNCTION : CloseSpellViews()
//
//------------------------------------------------------------------

void CSpellEdApp::CloseSpellViews(CSpell *pSpell)
{
	CMultiDocTemplate *pDocTemplate = m_pDocTemplate;
	POSITION pos = pDocTemplate->GetFirstDocPosition();
	while (pos)
	{
		CDocument *pDoc = pDocTemplate->GetNextDoc(pos);
		POSITION viewPos = pDoc->GetFirstViewPosition();
		CSpellEdView *pView = (CSpellEdView *)pDoc->GetNextView(viewPos);
		if (pView && pView->GetSpell() == pSpell)
		{
			pDocTemplate->RemoveDocument(pDoc);
			pDoc->OnCloseDocument();
		}
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : CloseAllViews()
//
//------------------------------------------------------------------

void CSpellEdApp::CloseAllViews()
{
	CMultiDocTemplate *pDocTemplate = m_pDocTemplate;
	POSITION pos = pDocTemplate->GetFirstDocPosition();
	while (pos)
	{
		CDocument *pDoc = pDocTemplate->GetNextDoc(pos);
		POSITION viewPos = pDoc->GetFirstViewPosition();
		CSpellEdView *pView = (CSpellEdView *)pDoc->GetNextView(viewPos);
		if (pView)
		{
			pDocTemplate->RemoveDocument(pDoc);
			pDoc->OnCloseDocument();
		}
	}
}

BOOL CSpellEdApp::PreTranslateMessage(MSG* pMsg)
{
	// CG: The following lines were added by the Splash Screen component.
	if (CSplashWnd::PreTranslateAppMessage(pMsg))
		return TRUE;

	return CWinApp::PreTranslateMessage(pMsg);
}

/////////////////////////////////////////////////////////////////////////////
// Source control

void CSpellEdApp::OnSourceControlConnect()
{
	if (m_sDicFile.IsEmpty())
	{
		if (CMFCUtil::MessageBox(AfxGetMainWnd(), MB_YESNO | MB_ICONWARNING, IDS_SAVE_REQUIRED_TITLE, IDS_SAVE_REQUIRED) == IDNO)
			return;
		if (!SaveSpells())
			return;
	}
	CSharedSourceControlMgr::GetSingleton().GetMgr();
}

void CSpellEdApp::OnUpdateSourceControlConnect(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(!CSharedSourceControlMgr::GetSingleton().IsConnected());
}

void CSpellEdApp::OnSourceControlDisconnect()
{
	CSharedSourceControlMgr::GetSingleton().Term();
}

void CSpellEdApp::OnUpdateSourceControlDisconnect(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(CSharedSourceControlMgr::GetSingleton().IsConnected());
}

void CSpellEdApp::OnSourceControlAdd()
{
	CSharedSourceControlMgr::GetSingleton().AddFile(m_sDicFile);
}

void CSpellEdApp::OnUpdateSourceControlAdd(CCmdUI* pCmdUI)
{
	if (!CSharedSourceControlMgr::GetSingleton().IsConnected())
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	if (m_sDicFile.IsEmpty())
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	if (CSharedSourceControlMgr::GetSingleton().SourceControlStateForFile(m_sDicFile) != CSharedSourceControlMgr::FILESTATE_NOTCONTROLLED)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	pCmdUI->Enable(TRUE);
}

void CSpellEdApp::OnSourceControlSubmit()
{
	CSharedSourceControlMgr::GetSingleton().SubmitFile(m_sDicFile);
}

void CSpellEdApp::OnUpdateSourceControlSubmit(CCmdUI* pCmdUI)
{
	if (!CSharedSourceControlMgr::GetSingleton().IsConnected())
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	uint32 nState = CSharedSourceControlMgr::GetSingleton().SourceControlStateForFile(m_sDicFile);
	switch (nState)
	{
		case CSharedSourceControlMgr::FILESTATE_NOTCONTROLLED :
		case CSharedSourceControlMgr::FILESTATE_AVAILABLE :
		case CSharedSourceControlMgr::FILESTATE_LOCKED :
			pCmdUI->Enable(FALSE);
			break;

		default :
			pCmdUI->Enable(TRUE);
			break;
	}
}

void CSpellEdApp::OnSourceControlUndo()
{
	CSharedSourceControlMgr::GetSingleton().RevertFile(m_sDicFile);
}

void CSpellEdApp::OnUpdateSourceControlUndo(CCmdUI* pCmdUI)
{
	if (!CSharedSourceControlMgr::GetSingleton().IsConnected())
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	uint32 nState = CSharedSourceControlMgr::GetSingleton().SourceControlStateForFile(m_sDicFile);
	switch (nState)
	{
		case CSharedSourceControlMgr::FILESTATE_NOTCONTROLLED :
		case CSharedSourceControlMgr::FILESTATE_AVAILABLE :
		case CSharedSourceControlMgr::FILESTATE_LOCKED :
			pCmdUI->Enable(FALSE);
			break;

		default :
			pCmdUI->Enable(TRUE);
			break;
	}
}

void CSpellEdApp::OnSourceControlCheckOut()
{
	CSharedSourceControlMgr::GetSingleton().CheckOutFile(m_sDicFile);
}

void CSpellEdApp::OnUpdateSourceControlCheckOut(CCmdUI* pCmdUI)
{
	if (!CSharedSourceControlMgr::GetSingleton().IsConnected())
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	uint32 nState = CSharedSourceControlMgr::GetSingleton().SourceControlStateForFile(m_sDicFile);
	switch (nState)
	{
		case CSharedSourceControlMgr::FILESTATE_NOTCONTROLLED :
		case CSharedSourceControlMgr::FILESTATE_CHECKEDOUT_OTHER :
		case CSharedSourceControlMgr::FILESTATE_LOCKED :
			pCmdUI->Enable(FALSE);
			break;

		default :
			pCmdUI->Enable(TRUE);
			break;
	}
}

void CSpellEdApp::OnSourceControlGetLatest()
{
	CSharedSourceControlMgr::GetSingleton().GetLatestFile(m_sDicFile);
}

void CSpellEdApp::OnUpdateSourceControlGetLatest(CCmdUI* pCmdUI)
{
	if (!CSharedSourceControlMgr::GetSingleton().IsConnected())
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	uint32 nState = CSharedSourceControlMgr::GetSingleton().SourceControlStateForFile(m_sDicFile);
	switch (nState)
	{
		case CSharedSourceControlMgr::FILESTATE_NOTCONTROLLED :
			pCmdUI->Enable(FALSE);
			break;

		default :
			pCmdUI->Enable(TRUE);
			break;
	}
}

void CSpellEdApp::OnSourceControlHistory()
{
	CSharedSourceControlMgr::GetSingleton().ShowHistory(m_sDicFile);
}

void CSpellEdApp::OnUpdateSourceControlHistory(CCmdUI* pCmdUI)
{
	if (!CSharedSourceControlMgr::GetSingleton().IsConnected())
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	uint32 nState = CSharedSourceControlMgr::GetSingleton().SourceControlStateForFile(m_sDicFile);
	switch (nState)
	{
		case CSharedSourceControlMgr::FILESTATE_NOTCONTROLLED :
			pCmdUI->Enable(FALSE);
			break;

		default :
			pCmdUI->Enable(TRUE);
			break;
	}
}
