//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// DEdit.cpp : Defines the class behaviors for the application.
//

#include "bdefs.h"
#include "dedit.h"

#include "optionsdisplay.h"
#include "mainfrm.h"
#include "projectdirdlg.h"

#include "edithelpers.h"

#include "regiondoc.h"
#include "regionview.h"
#include "regionframe.h"

#include "editortransfer.h"
#include "regmgr.h"
#include "resourcemgr.h"

#include "projectbar.h"
#include "stringdlg.h"
#include "globalhotkeydb.h"

#include "newprojectdlg.h"
#include "keyconfigdlg.h"
#include "deditoptions.h"
#include "deditcommandlineinfo.h"
#include "aboutshareddlg.h"
#include "shellfileclass.h"
#include "filefilter.h"
#include "resourceextensions.h"
#include "updateallobjects.h"
#include "materialdependencies.h"
#include "textureanimdependencies.h"
#include "thumbnaillistctrl.h"
#include <io.h>
#define PLAT_WIN 1
#include "scintilla.h"

#include "optionsmodels.h"
#include "eventnames.h"
#include "optionsmisc.h"
#include "ltamgr.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


#define HOTKEY_REG_PATH  "HKEY_CURRENT_USER\\Software\\Monolith Productions\\FEAR\\WorldEdit\\Settings\\Hotkeys"

TCHAR szRegKeyCompany[] = _T( "Monolith Productions\\FEAR" );



/////////////////////////////////////////////////////////////////////////////
// CDEditApp

BEGIN_MESSAGE_MAP(CDEditApp, CWinApp)
	//{{AFX_MSG_MAP(CDEditApp)
	ON_COMMAND(ID_HELP_WWWDE, OnDEHomePage)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ON_COMMAND(ID_FILE_NEWPROJECT, OnFileNewProject)
	ON_COMMAND(ID_FILE_SAVE, OnFileSave)
	ON_COMMAND(ID_FILE_OPENWORLD, OnFileOpenWorld)
	ON_COMMAND(ID_EDIT_KEY_CONFIGURATION, OnEditKeyConfiguration)
	ON_UPDATE_COMMAND_UI(ID_FILE_SAVE, OnUpdateFileSave)
	ON_COMMAND(ID_FILE_CLOSEPROJECT, OnFileCloseProject)
	ON_UPDATE_COMMAND_UI(ID_FILE_CLOSEPROJECT, OnUpdateFileCloseProject)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ON_COMMAND(ID_FILE_NEWWORLD, OnFileNewWorld)
	ON_UPDATE_COMMAND_UI(ID_FILE_NEWWORLD, OnUpdateFileNewWorld)
	ON_COMMAND(ID_FILE_RELOADWORLD, OnFileReloadWorld)
	ON_UPDATE_COMMAND_UI(ID_FILE_RELOADWORLD, OnUpdateFileReloadWorld)
	ON_COMMAND(ID_FILE_SAVEWORLDAS, OnFileSaveWorldAs)
	ON_UPDATE_COMMAND_UI(ID_FILE_SAVEWORLDAS, OnUpdateFileSaveWorldAs)
	ON_COMMAND(ID_FILE_CLOSEWORLD, OnFileCloseWorld)
	ON_UPDATE_COMMAND_UI(ID_FILE_CLOSEWORLD, OnUpdateFileCloseWorld)
	ON_COMMAND_EX_RANGE(ID_FILE_MRU_FILE1, ID_FILE_MRU_FILE16, OnOpenRecentFile)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDEditApp construction

CDEditApp::CDEditApp()
{
	m_pWorldTemplate		= NULL;
	m_TextureDisplaySize	= 64;
	m_bFullUpdate			= TRUE;

	m_RecentMenuMgr.SetApp(this);

	EnableHtmlHelp();
}


CDEditApp::~CDEditApp()
{
	Scintilla_ReleaseResources();
}
BOOL g_bGlobalUndoDisable=FALSE;
static char* FindArg( char *pName )
{
	int		i;
	char	withDash[256];

	LTSNPrintF( withDash, LTARRAYSIZE(withDash), "-%s", pName );

	for( i=0; i < __argc; i++ )
	{
		if( LTStrIEquals(__argv[i], pName) || LTStrIEquals(__argv[i], withDash) )
		{
			if( i < (__argc-1) )
				return __argv[i+1];
			else
				return "";
		}
	}
	return NULL;
}
static void ProcessSpecialArgs()
{
	if(FindArg("noundo"))
		g_bGlobalUndoDisable = TRUE;
}
REGISTER_UNHANDLED_EXCEPTION_HANDLER(LTMiniDumpFlagWithFullMemory, "Tools");
/////////////////////////////////////////////////////////////////////////////
// The one and only CDEditApp object
CDEditApp theApp;
/////////////////////////////////////////////////////////////////////////////
// CDEditApp initialization
//the filters of the recently used files
static bool IsProjectFile(LPCTSTR pszFilename)
{
	return CResExtUtil::IsFileOfType(pszFilename, "dep");
}

static bool IsWorldFile(LPCTSTR pszFilename)
{
	return	CResExtUtil::IsFileOfType(pszFilename, RESEXT_WORLD_UNCOMPRESSED) ||
			CResExtUtil::IsFileOfType(pszFilename, RESEXT_WORLD_COMPRESSED);
}

BOOL CDEditApp::InitInstance()
{
	//initialize the global hotkey database, and then overwrite the configuration with
	//that found in the registry (this allows new keys to be added to the database
	//and not have to be contained in the registry)
	CGlobalHotKeyDB::Init();
	CGlobalHotKeyDB::m_DB.LoadFromRegistry(m_genRegMgr, HOTKEY_REG_PATH, false);

	// Set the working directory and the EXE directory
	GetCurrentDirectory( sizeof(m_WorkingDir), m_WorkingDir );

	char szModuleFilename[MAX_PATH];
	GetModuleFileName(m_hInstance, szModuleFilename, MAX_PATH);

	char szDrive[_MAX_DIR];
	char szPath[MAX_PATH];
	_splitpath(szModuleFilename, szDrive, szPath, NULL, NULL);

	LTSNPrintF(m_ExeDirectory, LTARRAYSIZE(m_ExeDirectory), "%s%s", szDrive, szPath);

	// Setup the path of the help file
	char szHelpFile[MAX_PATH];
	LTSNPrintF(szHelpFile, LTARRAYSIZE(szHelpFile), "%sHelp\\WorldEdit.chm", m_ExeDirectory);

	if(m_pszHelpFilePath)
		free((void*)m_pszHelpFilePath);
	m_pszHelpFilePath = _tcsdup(szHelpFile);

	RegisterEditorTransferFormat();

	SetRegistryKey( szRegKeyCompany );

	// Parse command line for standard shell commands, DDE, file open
	CDEditCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);
	CMPSplashWnd::EnableSplashScreen(cmdInfo.m_bShowSplash == TRUE);

	RegisterFileTypes();

	// Setup the recently used files
	m_RecentMenuMgr.AddList(ID_FILE_RECENT_PROJECT1, "Recent Project Files", "File%d", IsProjectFile, 8, false, 60);
	m_RecentMenuMgr.AddList(ID_FILE_RECENT_WORLD1, "Recent World Files", "File%d", IsWorldFile, 8, false, 60);

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.
	AfxInitRichEdit();

	LoadStdProfileSettings(0);  // Load standard INI file options

	// Register the application's document templates.  Document templates
	//  serve as the connection between documents, frame windows and views.
	m_pWorldTemplate = new CMultiDocTemplate(
		IDR_MAINFRAME,		
		RUNTIME_CLASS(CRegionDoc),
		RUNTIME_CLASS(CRegionFrame), // custom MDI child frame
		RUNTIME_CLASS(CRegionView));
	AddDocTemplate(m_pWorldTemplate);

	// enable file manager drag/drop and DDE Execute open
	EnableShellOpen();
	RegisterShellFileTypes();

	LoadRegistryStuff();

	//setup our model manager
	GetModelMgr().Create(GetOptions().GetModelsOptions()->IsRunLowPriority(), GetOptions().GetModelsOptions()->GetMaxMemoryUse());

	// create main MDI Frame window
	CMainFrame* pMainFrame = new CMainFrame;
	if (!pMainFrame->LoadFrame(IDR_MAINFRAME))
		return FALSE;
	m_pMainWnd = pMainFrame;

	// The main window has been initialized, so show and update it.
	pMainFrame->UpdateWindow();

	ProcessSpecialArgs();

	// Sanity check on Window Size
	RECT screen, window, final;
	::SystemParametersInfo(SPI_GETWORKAREA, NULL, &screen, NULL);
	m_pMainWnd->GetWindowRect(&window);

	// Clip to window size
	screen.top < window.top ? final.top = window.top : final.top = screen.top;
	screen.left < window.left ? final.left = window.left : final.left = screen.left;
	screen.right > window.right ? final.right = window.right : final.right = screen.right;
	screen.bottom > window.bottom ? final.bottom = window.bottom : final.bottom = screen.bottom;

	// Check if window is off screen
	if (window.top > screen.bottom)  final.top = screen.top;
	if (window.left > screen.right)  final.left = screen.left;
	if (window.right < screen.left)  final.right = screen.right;
	if (window.bottom < screen.top)  final.bottom = screen.bottom;

	m_pMainWnd->MoveWindow(&final, true);

	// Setup the text editing control
	Scintilla_LinkLexers();
	Scintilla_RegisterClasses(m_hInstance);

	//now handle what was specified on the command line, or load up the last saved project
	bool bExit = false;
	if(!ProcessCommandLine(cmdInfo, bExit) && GetApp()->GetOptions().GetMiscOptions()->IsAutoLoadProj())
	{
		CString sLastProject = GetApp()->GetOptions().GetMiscOptions()->GetStringValue("LastProject", "");
		if(!sLastProject.IsEmpty() && (_access(sLastProject, 0) != -1))
		{
			//load up this project
			GetProjectBar()->Open(sLastProject);
		}
	}

	GetMainFrame()->HideSplashScreen(2000);

	return !bExit;
}

//executes what was specified on the command line. Returns if a file was opened
bool CDEditApp::ProcessCommandLine(const CDEditCommandLineInfo& cmdInfo, bool& bExit)
{
	bExit = false;

	if(!cmdInfo.m_sUpdateWorldsProject.IsEmpty())
	{
		if(GetProjectBar()->m_Project.OnOpenProject(cmdInfo.m_sUpdateWorldsProject, cmdInfo.m_sUpdateWorldsProject))
		{
			UpdateAllLevelObjects(cmdInfo.m_sUpdateWorldsProject);
			bExit = true;
		}
	}
	else if(!cmdInfo.m_sMaterialDependenciesFile.IsEmpty())
	{
		if(GetProjectBar()->m_Project.OnOpenProject(cmdInfo.m_sMaterialDependenciesFile, cmdInfo.m_sMaterialDependenciesFile))
		{
			CreateMaterialDependencies(cmdInfo.m_sMaterialDependenciesFile);
			bExit = true;
		}
	}
	else if(!cmdInfo.m_sTextureAnimationDependenciesFile.IsEmpty())
	{
		if(GetProjectBar()->m_Project.OnOpenProject(cmdInfo.m_sTextureAnimationDependenciesFile, cmdInfo.m_sTextureAnimationDependenciesFile))
		{
			CreateTextureAnimationDependencies(cmdInfo.m_sTextureAnimationDependenciesFile);
			bExit = true;
		}
	}
	else if(OpenFile(cmdInfo.m_strFileName))
	{
		return true;
	}

	return false;
}

//registers the file types of the editor with the shell
void CDEditApp::RegisterFileTypes()
{
	char szProgID[200 + 1];

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID) - 1, RESEXT_WORLD_UNCOMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Uncompressed World", 0, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, 0, "%1", "open", NULL, NULL);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_WORLD_UNCOMPRESSED, 0);

	CShellFileClass::BuildProgID(szProgID, LTARRAYSIZE(szProgID) - 1, RESEXT_WORLD_COMPRESSED, 0, "Monolith");
	CShellFileClass::RegisterClass(szProgID, "FEAR Compressed World", 0, 0, 0, 0, 0);
	CShellFileClass::RegisterVerb(szProgID, 0, "%1", "open", NULL, NULL);
	CShellFileClass::AssociateExtension(szProgID, "." RESEXT_WORLD_COMPRESSED, 0);
}

BOOL CDEditApp::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	// Give the recently used files a chance to handle it
	if(m_RecentMenuMgr.OnCmdMsg(nID, nCode, pExtra, pHandlerInfo))
		return TRUE;

	return CWinApp::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}











void CDEditApp::OnAppAbout()
{
	CAboutSharedDlg aboutDlg;
	aboutDlg.DoModal(NULL);
}
/////////////////////////////////////////////////////////////////////////////
// CDEditApp commands
void CDEditApp::OnFileNewProject() 
{
	CString str, projFilename, fileExtension;
	FILE *fp;
	char dirName[500], dirNumString[10], title[200];
	int dirNum;
	DWORD dwAttribs;
	CNewProjectDlg dlg(GetMainWnd());
	// Fill in the defaults.
	for(dirNum=0; dirNum < 32000; dirNum++)
	{
		CHelpers::ExtractNames(m_pszExeName, dirName, NULL, NULL, NULL);
		LTSNPrintF(dirNumString, LTARRAYSIZE(dirNumString), "%d", dirNum);
		dlg.m_ProjectDir = dirName;
		dlg.m_ProjectDir = dfm_BuildName(dlg.m_ProjectDir, "Project");
		dlg.m_ProjectDir += dirNumString;
		// If it doesn't exist, terminate the loop.. we've found a good name.
		dwAttribs = GetFileAttributes(dlg.m_ProjectDir);
		if(dwAttribs == 0xFFFFFFFF)
			break;
	}
	// Set the project dir to the full path.
	GetFullPathName(dlg.m_ProjectDir, 500, dirName, NULL);
	dlg.m_ProjectDir = dirName;
	CHelpers::ExtractNames(m_pszExeName, dirName, NULL, NULL, NULL);
	// Let them edit the stuff.
	if(dlg.DoModal() == IDOK)
	{
		// Save the current project...
		if(GetProjectBar()->IsProjectOpen())
			GetProjectBar( )->Save( );
		// Create project directory...
		if( !CreateDirectory(dlg.m_ProjectDir, NULL) )
		{
			if (GetLastError() != ERROR_ALREADY_EXISTS)
			{
				str.FormatMessage(IDS_UNABLETOCREATEDIR, dlg.m_ProjectDir);
				AfxGetMainWnd()->MessageBox(str, AfxGetAppName(), MB_OK);
				return;
			}
		}
		fileExtension.LoadString(IDS_DEP_EXTENSION);
		CHelpers::ExtractNames(dlg.m_ProjectDir, NULL, title, NULL, NULL);
		projFilename = dfm_BuildName(dlg.m_ProjectDir, title + fileExtension);
		// Create project file...
		fp = fopen(projFilename, "wb");
		if(fp)
		{
			fclose(fp);
		}
		else
		{
			str.FormatMessage(IDS_ERRORCREATING_PROJECT, projFilename);
			AppMessageBox( str, MB_OK );
			return;
		}
		// Open the new project...
		if( GetProjectBar()->Open( projFilename ))
			m_RecentMenuMgr.AddFile( projFilename );
		else
			return;
	}
	else
	{
		return;
	}
	if( !CResourceMgr::CreateDir( "Worlds", RESTYPE_WORLD ) ||
		!CResourceMgr::CreateDir( "TexAnims", RESTYPE_TEXANIM ) ||
		!CResourceMgr::CreateDir( "Textures", RESTYPE_TEXTURE ) ||
		!CResourceMgr::CreateDir( "Sounds", RESTYPE_SOUND ) ||
		!CResourceMgr::CreateDir( "Models", RESTYPE_MODEL ) ||
		!CResourceMgr::CreateDir( "Prefabs", RESTYPE_PREFAB ) ||
		!CResourceMgr::CreateDir( "Materials", RESTYPE_MATERIAL ) ||
		!CResourceMgr::CreateDir( "SpecialEffects", RESTYPE_SPECIALEFFECT ))
	{
			str.FormatMessage( IDS_ERRORCREATING_PROJECT, title );
			AppMessageBox( str, MB_OK );
			return;
	}
}
//----------------------------------------------------------------------------------------
//
//  CDEditApp::OnFileOpen() 
//
//  Purpose:	Opens project file.  This is done through a common open file dialog.  The
//				path is sent to the project bar object, which loads the layout file.  If
//				everything is successful, the file is added to the recent file list.
//
//----------------------------------------------------------------------------------------
void CDEditApp::OnFileOpen() 
{
	CString			ext, filter;
	ext.LoadString( IDS_DEP_EXTENSION );
	filter.LoadString( IDS_FILEOPEN_FILTER );
	CFileDialog		dlg( TRUE, ext, NULL, 
							OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, 
							filter, AfxGetMainWnd( ));
	if( dlg.DoModal() == IDOK )
	{
		if( GetProjectBar( )->GetProjFilename( )[0])
			GetProjectBar( )->Save( );
		if( GetProjectBar()->Open( dlg.GetPathName( )))
			m_RecentMenuMgr.AddFile( dlg.GetPathName( ));
	}
}
//----------------------------------------------------------------------------------------
//
//  CDEditApp::OnOpenRecentFile() 
//
//  Purpose:	Overrides default CWinApp::OnOpenRecentFile().  The override was needed
//				because the project file isn't a CDocument and doesn't follow the 
//				Doc/View framework.
//
//----------------------------------------------------------------------------------------
BOOL CDEditApp::OnOpenRecentFile(UINT nID)
{
	TCHAR szTemp[_MAX_PATH];
	ASSERT_VALID(this);
	ASSERT(m_pRecentFileList != NULL);

	ASSERT(nID >= ID_FILE_MRU_FILE1);
	ASSERT(nID < ID_FILE_MRU_FILE1 + (UINT)m_pRecentFileList->GetSize());
	int nIndex = nID - ID_FILE_MRU_FILE1;
	ASSERT((*m_pRecentFileList)[nIndex].GetLength() != 0);

	TRACE2("MRU: open file (%d) '%s'.\n", (nIndex) + 1,
			(LPCTSTR)(*m_pRecentFileList)[nIndex]);

	lstrcpy(szTemp, ( LPCTSTR )( *m_pRecentFileList )[ nIndex ]);
	if( strlen( GetProjectBar( )->GetProjFilename( )))
		GetProjectBar( )->Save( );
	if( GetProjectBar()->Open( szTemp ))
		m_RecentMenuMgr.AddFile( szTemp );
	else
		m_pRecentFileList->Remove(nIndex);

	return TRUE;
}


BOOL CDEditApp::OnIdle( LONG lCount )
{
	if(OnIdleViews(lCount))
		return TRUE;
	else if(OnIdleAutoSave(lCount))
		return TRUE;
	else if(CWinApp::OnIdle(lCount))
		return TRUE;
	else
		return CBaseImgDlg::UpdateNextThumbnail() ? TRUE : FALSE;	// Load the thumbnails that are still missing
}

//lets the views process their input
bool CDEditApp::OnIdleViews( LONG lCount )
{
	// Call all the views.
	for( POSITION docPos = m_pWorldTemplate->GetFirstDocPosition(); docPos != NULL; )
	{
		CDocument* pDoc = m_pWorldTemplate->GetNextDoc( docPos );

		for( POSITION viewPos = pDoc->GetFirstViewPosition(); viewPos != NULL; )
		{
			CView* pView = pDoc->GetNextView( viewPos );
			
			if( pView->IsKindOf( RUNTIME_CLASS(CRegionView) ) )
			{
				((CRegionView*)pView)->OnIdle( lCount );
			}
		}
	}

	return false;
}

//saves the backups of the worlds
bool CDEditApp::OnIdleAutoSave( LONG lCount )
{
	if(lCount != 0)
		return false;

	static DWORD lastSaveTime = timeGetTime();
	DWORD dwCurrTime = timeGetTime();

	//see if we need to test for autosaving
	if(GetApp()->GetOptions().IsAutoSave())
	{
		// Get the autosave time
		DWORD dwAutoSaveTime = GetApp()->GetOptions().GetAutoSaveTime() * 60000;
		if((dwCurrTime - lastSaveTime) > dwAutoSaveTime)
		{
			//save the current time for the next time around
			lastSaveTime = dwCurrTime;

			for( POSITION docPos = m_pWorldTemplate->GetFirstDocPosition(); docPos != NULL; )
			{
				CRegionDoc* pDoc = (CRegionDoc*)m_pWorldTemplate->GetNextDoc( docPos );
				CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();

				//update the status bar so that it will reflect the state
				CString csTemp = "Auto-saving: " + pDoc->m_FileName;
				pFrame->UpdateStatusText(0, csTemp);

				//update the backup filename in case the options changed
				pDoc->UpdateBackupName(pDoc->m_FileName);

				//save the actual backup file
				pDoc->SaveLTA(false);

				//return the status to ready
				pFrame->UpdateStatusText(0, "Ready");
			}
		}
	}

	return false;
}


BOOL CDEditApp::PreTranslateMessage(MSG* pMsg)
{
	return CWinApp::PreTranslateMessage(pMsg);
}

void CDEditApp::LoadRegistryStuff()
{	
	// Load the options
	m_DEditOptions.Init(&m_genRegMgr, "HKEY_CURRENT_USER\\Software\\Monolith Productions\\FEAR\\WorldEdit");
	m_DEditOptions.Load();

	/*
	CString sProject=m_DEditOptions.GetStringValue("Project", "");
	if (sProject.GetLength() > 0)
	{
		CMoFileIO file;
		if( file.Open(sProject, "rb"))
		{
			file.Close();
			GetProjectBar()->Open( sProject );
		}
	}
	*/
}


void CDEditApp::SaveRegistryStuff()
{
	// Save the current project	
	// m_DEditOptions.SetStringValue("Project", GetProjectBar()->m_ProjectFileName);	
	
	// Save the options
	m_DEditOptions.Save();
}

BOOL CDEditApp::SaveAllModified() 
{
	//GetProjectBar()->Save();	
	SaveRegistryStuff();

	return CWinApp::SaveAllModified();
}

void CDEditApp::OnDEHomePage()
{
	ShellExecute(AfxGetMainWnd()->GetSafeHwnd(), "open", "http://www.lith.com", NULL, NULL, SW_SHOW);
}

//opens a world, and the project that it belongs to
bool CDEditApp::OpenWorldFile(const char* pszFilename)
{
	CProjectBar* pProjectBar = GetProjectBar();
	if(pProjectBar)
	{
		char szProject[MAX_PATH] = "";

		// Search the directories above the world for a project
		char szPath[MAX_PATH];
		strcpy(szPath, pszFilename);

		for(;;)
		{
			char* pszSlash = _tcsrchr(szPath, '\\');
			if(!pszSlash)
				pszSlash = _tcsrchr(szPath, '/');
			if(!pszSlash)
				break;

			pszSlash[1] = '\0';

			char szSearch[MAX_PATH];
			sprintf(szSearch, "%s*.dep", szPath);

			WIN32_FIND_DATA FindData;
			HANDLE hFind = FindFirstFile(szSearch, &FindData);
			if(hFind != INVALID_HANDLE_VALUE)
			{
				FindClose(hFind);
				sprintf(szProject, "%s%s", szPath, FindData.cFileName);
				break;
			}

			*pszSlash = '\0';
		}

		if(szProject[0])
		{
			CMainFrame* pMainFrame = GetMainFrame();

			// If there are worlds open they have to belong to the same project
			if(pProjectBar->GetProjFilename()[0] && pMainFrame && pMainFrame->MDIGetActive())
			{
				if(_tcsicmp(pProjectBar->GetProjFilename(), szProject) != 0)
				{
					CString sError;
					sError.LoadString(IDS_WORLDINOTHERPROJECT);
					pMainFrame->MessageBox(sError, "Open World Error", MB_OK | MB_ICONERROR);
					return false;
				}
			}
			else
			{
				if(!pProjectBar->Open(szProject))
					return false;

				m_RecentMenuMgr.AddFile(szProject);
			}

			if(pProjectBar->OpenRegionDoc(pszFilename))
			{
				m_RecentMenuMgr.AddFile(pszFilename);
				return true;
			}
		}
	}

	return false;
}

//opens a project or a world, depending on the type of the file
bool CDEditApp::OpenFile(const char* pszFilename)
{
	if(CResExtUtil::IsFileOfType(pszFilename, RESEXT_WORLD_UNCOMPRESSED) || CResExtUtil::IsFileOfType(pszFilename, RESEXT_WORLD_COMPRESSED))
	{
		return OpenWorldFile(pszFilename);
	}
	else if(CResExtUtil::IsFileOfType(pszFilename, "dep"))
	{
		if(GetProjectBar()->Open(pszFilename))
			m_RecentMenuMgr.AddFile(pszFilename);

		return true;
	}

	return false;
}

void CDEditApp::OnFileOpenWorld()
{
	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_World, eFileFilter_All);

	CFileDialog dlg(TRUE, RESEXT_WORLD_COMPRESSED, NULL, OFN_EXPLORER | OFN_ENABLESIZING | OFN_HIDEREADONLY, sFilter.c_str(), AfxGetMainWnd());
	dlg.GetOFN().lpstrTitle = "Open World";

	if(dlg.DoModal() == IDOK)
	{
		if(!OpenWorldFile(dlg.GetPathName()))
		{
			CWnd* pWnd = GetMainFrame();

			CString sError;
			sError.LoadString(IDS_ERROR_OPENWORLDPROJECT);
			if(pWnd)
				pWnd->MessageBox(sError, "Open World Error", MB_OK | MB_ICONERROR);
			else
				::MessageBox(NULL, sError, "Open World Error", MB_OK | MB_ICONERROR);
		}
	}
}


void CDEditApp::OnFileReloadWorld()
{
	//get the currently active document
	CRegionDoc* pDoc = GetActiveRegionDoc();

	if(!pDoc)
		return;

	//alright, now see if it has changed
	if(pDoc->IsModified())
	{
		if(MessageBox(AfxGetMainWnd()->GetSafeHwnd(), "Reloading this world will cause changes to be lost. Are you sure you want to do this?", "Reload World", MB_ICONQUESTION | MB_OKCANCEL) != IDOK)
		{
			//they canceled
			return;
		}
	}

	//pull up a wait cursor instantly so the user knows what is going on
	CWaitCursor	WaitCursor;

	//alright, close out this document and reopen it
	CString sWorldName = pDoc->m_FileName;

	//if they went this far, they wanted to discard changes anyway
	pDoc->SetModifiedFlag(FALSE);

	//send a message to ourself to close the document
	SendMessage(AfxGetMainWnd()->GetSafeHwnd(), WM_COMMAND, MAKEWPARAM(ID_FILE_CLOSE, 0), 0);

	//now we need to reopen it
	if(GetProjectBar()->OpenRegionDoc(sWorldName))
		m_RecentMenuMgr.AddFile(sWorldName);
}

void CDEditApp::OnUpdateFileReloadWorld(CCmdUI* pCmdUI)
{
	//see if they have a currently active document
	pCmdUI->Enable(GetActiveRegionDoc() != NULL);
}

void CDEditApp::OnFileNewWorld()
{
	CStringDlg			dlg;
	CString				fileName, extension, fullName, str;
	BOOL				bCreate = TRUE;
	int					status;
	DDirIdent *pIdent;
	CString msg;


	if( GetProjectBar( )->VerifyProjectIsOpen() )
	{
		//make sure we have already selected a world dir
		if(LTStrEquals(GetProjectBar( )->m_Project.m_BaseProjectDir, GetWorldsDlg()->GetCurDirPath( )))
		{
			AfxMessageBox(IDS_BADWORLDDIR,MB_OK | MB_ICONINFORMATION);
			return;
		}

		dlg.m_bAllowFile = TRUE;
		dlg.m_MaxStringLen = 70;
		dlg.m_bBeeping = TRUE;

		if( dlg.DoModal(IDS_NEWWORLD, IDS_ENTERWORLDNAME) == IDOK )
		{
			if(GetApp()->GetOptions().GetMiscOptions()->IsDefaultCompressed())
			{
				extension = "." RESEXT_WORLD_COMPRESSED;
			}
			else
			{
				extension = "." RESEXT_WORLD_UNCOMPRESSED;
			}
			
			// Make sure they have a worlds directory selected.
			if(GetWorldsDlg()->IsDirectorySelected())
			{
				pIdent = GetWorldsDlg()->GetSelectedDirectory();
				if(!pIdent)
					return;
			}
			else
			{
				pIdent = GetWorldsDlg()->GetFirstDirectory();
				if(pIdent)
				{
					msg.FormatMessage(IDS_NOWORLDDIRSELECTED, pIdent->m_Filename);
					if(AppMessageBox(msg, MB_OKCANCEL) == IDOK)
					{
					}
					else
					{
						return;
					}
				}
				else
				{
					AppMessageBox(IDS_MUSTHAVEONEWORLDSDIRECTORY, MB_OK);
					return;
				}
			}

			fileName = dfm_BuildName(pIdent->m_Filename, dlg.m_EnteredText + extension);
			fullName = dfm_GetFullFilename(GetFileMgr(), fileName);

			// If the file already exist, ask if they want to overwrite...
			if( dfm_DoesFileExist( GetFileMgr(), fileName ))
			{
				str.FormatMessage( IDS_WORLD_ALREADY_EXISTS, dlg.m_EnteredText );
				status = AfxMessageBox( str, MB_YESNOCANCEL | MB_ICONQUESTION );
			
				if( status == IDNO )
				{
					bCreate = FALSE;
				}
				else if( status == IDCANCEL )
				{
					return;
				}
			}

			/*
				( nodehierarchy 
					( worldnode 
						( type null )
						( label "Container" ) 
						( nodeid 1 ) 
						( flags ( worldroot expanded ) ) 
						( properties
							( propid  0 ) 
						)
			*/

			if( bCreate )
			{
				CLTAWriter OutFile;

				if( OutFile.Open(fullName, CLTAUtil::IsFileCompressed(fullName)) )
 				{
 					OutFile.WriteF(false, "\n( world								");
 					OutFile.WriteF(false, "\n		( header						");
 					OutFile.WriteF(false, "\n			( versioncode 1249 )		");
 					OutFile.WriteF(false, "\n		)								");
					OutFile.WriteF(false, "\n		( nodehierarchy					");
					OutFile.WriteF(false, "\n			( worldnode					");
 					OutFile.WriteF(false, "\n				( type null )			");	
 					OutFile.WriteF(false, "\n				( label \"%s\" )		", dlg.m_EnteredText);
 					OutFile.WriteF(false, "\n				( nodeid 1 )			");
 					OutFile.WriteF(false, "\n				( flags (worldroot expanded) ) ");
 					OutFile.WriteF(false, "\n				( properties			");
 					OutFile.WriteF(false, "\n					( propid  0 )		");
 					OutFile.WriteF(false, "\n				)						");
 					OutFile.WriteF(false, "\n				( childlist ( ) )		");
 					OutFile.WriteF(false, "\n			)							");
					OutFile.WriteF(false, "\n		)								");
					OutFile.WriteF(false, "\n		( globalproplist (				");
					OutFile.WriteF(false, "\n			( proplist (				");
					OutFile.WriteF(false, "\n		) )								");
 					OutFile.WriteF(false, "\n)										");
 
 					OutFile.Close();
 				}
 				else
 				{
 					str.FormatMessage( IDS_ERRORCREATING_WORLD, dlg.m_EnteredText );
 					AppMessageBox( str, MB_OK );
 					return;
 				}
			}

			if(GetProjectBar( )->OpenRegionDoc(fullName))
				m_RecentMenuMgr.AddFile(fullName);

			GetWorldsDlg()->UpdateDirectories( );
			GetWorldsDlg()->PopulateList( );
		}
	}
}

void CDEditApp::OnUpdateFileNewWorld( CCmdUI *pCmdUI )
{
	if( GetProjectBar( )->IsProjectOpen() )
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}

void CDEditApp::OnFileSave()
{
	GetProjectBar()->Save();

	return;
}

void CDEditApp::OnUpdateFileSave( CCmdUI *pCmdUI )
{
	if( GetProjectBar( )->IsProjectOpen() )
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);

}

void CDEditApp::OnFileCloseProject()
{
	GetProjectBar()->Close();

	return;
}

void CDEditApp::OnUpdateFileCloseProject( CCmdUI *pCmdUI )
{
	if( GetProjectBar( )->IsProjectOpen() )
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);

}

void CDEditApp::OnFileCloseWorld()
{
	CMDIFrameWnd *pFrame = (CMDIFrameWnd*)AfxGetApp()->m_pMainWnd;
	CMDIChildWnd *pChild = (CMDIChildWnd *) pFrame->GetActiveFrame();
	CView *pView = (CView *) pChild->GetActiveView();
	CRegionDoc *pDoc = (CRegionDoc*)pView->GetDocument();

	if(pDoc->SaveModifiedLTA()) // User didn't click cancel on the save request box
	{
		m_pWorldTemplate->RemoveDocument( pDoc );
		pDoc->OnCloseDocument();
	}

	return;
}

void CDEditApp::OnUpdateFileCloseWorld( CCmdUI *pCmdUI )
{
	if( ((CMainFrame*)m_pMainWnd)->GetNumRegionDocs() > 0 )
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}

void CDEditApp::OnFileSaveWorldAs()
{
	CString			sFileName;
	sFileName.Format("%s\\Worlds\\*.%s;*.%s", GetProject()->m_BaseProjectDir, RESEXT_WORLD_UNCOMPRESSED, RESEXT_WORLD_COMPRESSED);

	// List the default type first
	std::string		sFilter;
	const char*		pszExtension;
	if(GetApp()->GetOptions().GetMiscOptions()->IsDefaultCompressed())
	{
		BuildFileFilter(sFilter, 3, eFileFilter_WorldCompressed, eFileFilter_WorldUncompressed, eFileFilter_All);
		pszExtension = "." RESEXT_WORLD_COMPRESSED;
	}
	else
	{
		BuildFileFilter(sFilter, 3, eFileFilter_WorldUncompressed, eFileFilter_WorldCompressed, eFileFilter_All);
		pszExtension = "." RESEXT_WORLD_UNCOMPRESSED;
	}

	CFileDialog		dlg(FALSE, pszExtension, sFileName, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, sFilter.c_str(), AfxGetMainWnd( ));

	if( dlg.DoModal() == IDOK )
	{
		CMDIFrameWnd *pFrame = (CMDIFrameWnd*)AfxGetApp()->m_pMainWnd;
		CMDIChildWnd *pChild = (CMDIChildWnd *) pFrame->GetActiveFrame();
		CView *pView = (CView *) pChild->GetActiveView();
		CRegionDoc *pDoc = (CRegionDoc*)pView->GetDocument();

		char	pathName[_MAX_PATH], fileName[_MAX_PATH];
		char	worldName[_MAX_PATH], extension[_MAX_PATH], backupName[_MAX_PATH];

		CHelpers::ExtractPathAndFileName( dlg.GetPathName(), pathName, fileName );
		CHelpers::ExtractFileNameAndExtension( fileName, worldName, extension );

		pDoc->m_FileName = dlg.GetPathName();	
		pDoc->m_WorldName = worldName;
		pDoc->SetTitle(false);
		pDoc->SetPathName(dlg.GetPathName(),FALSE);

		//update the name of the backup file
		pDoc->UpdateBackupName(dlg.GetPathName());

		pDoc->SaveLTA(true);
		GetProjectBar( )->UpdateAll();
	}

	return;
}

void CDEditApp::OnUpdateFileSaveWorldAs( CCmdUI *pCmdUI )
{
	if( ((CMainFrame*)m_pMainWnd)->GetNumRegionDocs() > 0 )
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}


void CDEditApp::OnEditKeyConfiguration()
{
	CKeyConfigDlg KeyConfigDlg(CGlobalHotKeyDB::m_DB);

	if(KeyConfigDlg.DoModal() == IDOK)
	{
		SetHotKeyDB(KeyConfigDlg.m_Config);
	}
}


//sets up the hot key database to reflect a specified database
void CDEditApp::SetHotKeyDB(const CHotKeyDB& NewDB)
{
	CGlobalHotKeyDB::m_DB = NewDB;

	//one thing we need to do is make sure that the draw poly tracker is handled correctly.
	//this means clearing out its end event list and making sure that it is escape instead
	const CHotKey* pDrawPoly = CGlobalHotKeyDB::m_DB.GetHotKey(UIE_DRAW_POLY);
	if(pDrawPoly)
	{
		CHotKey NewDrawPoly(*pDrawPoly);
		NewDrawPoly.ClearEndEventList();
		NewDrawPoly.m_EndEventList.Add(new CUIKeyEvent(UIEVENT_KEYDOWN, VK_ESCAPE));
		CGlobalHotKeyDB::m_DB.SetHotKey(NewDrawPoly);
	}

	CGlobalHotKeyDB::m_DB.SaveToRegistry(m_genRegMgr, HOTKEY_REG_PATH);

	//have all the views reset their trackers now that they have a new configuration to use
	POSITION position;
	for( position = m_pWorldTemplate->GetFirstDocPosition(); position != NULL; )
	{
		CDocument* pDoc = m_pWorldTemplate->GetNextDoc( position );
		if( pDoc != NULL )
		{
			POSITION viewPos;
			for( viewPos = pDoc->GetFirstViewPosition(); viewPos != NULL; )
			{
				CRegionView* pView = (CRegionView*)pDoc->GetNextView( viewPos );
				if( pView != NULL )
				{
					pView->OnHotKeysChanged();
				}
			}
		}
	}
}

// Hook Stdlith's base allocators.
void* DefStdlithAlloc(uint32 size)
{
	return malloc(size);
}

void DefStdlithFree(void *ptr)
{
	free(ptr);
}
