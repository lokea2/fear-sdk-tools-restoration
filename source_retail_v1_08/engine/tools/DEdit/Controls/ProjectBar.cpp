#include "bdefs.h"
#include "dedit.h"
#include "projectbar.h"
#include "materialpropertiesdlg.h"
#include "streamsim_fear.h"
#include "objrefhtml.h"
#include "ltstrutils.h"
#include "resource.h"
#include "mainfrm.h"
#include "stringdlg.h"
#include "spriteeditdlg.h"
#include "regionview.h"
#include "regionframe.h"
#include "texture.h"
#include "sysstreamsim.h"
#include "resnewdir.h"
#include "model.h"
#include "mainfrm.h"
#include "optionswindows.h"
#include "prefabdlg.h"
#include "ltamgr.h"
#include "optionsmisc.h"
#include "renameresourcedlg.h"
#include "optionsrun.h"
#include "resourceextensions.h"

#include <direct.h>		//for _mkdir

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif




/////////////////////////////////////////////////////////////////////////////
// CProjectBar

BEGIN_MESSAGE_MAP(CProjectBar, CMRCSizeDialogBar)
	//{{AFX_MSG_MAP(CProjectBar)

	ON_WM_SIZE()
	ON_NOTIFY(TCN_SELCHANGE, IDC_PROJECTVIEW_TABS, OnTabsSelChange)
	ON_COMMAND(ID_POPUP_IMPORTTEXTURES, OnImportTextures)
	ON_COMMAND(ID_POPUP_IMPORTDDS, OnImportDDSTextures)
	ON_COMMAND(ID_IMPORT_TGA_FILES, OnImportTgaFiles)
	ON_COMMAND(ID_IMPORT_NORMALMAP, OnImportNormalMap)
	ON_COMMAND(ID_IMPORT_CUBEMAP, OnImportCubeMap)
	ON_COMMAND(ID_POPUP_EXPORTPCX, OnExportPcxFile)
	ON_COMMAND(ID_POPUP_TEXTUREPROP, OnTextureProperties)
	ON_COMMAND(ID_RENAME_TEXTURE, OnRenameTexture)
	ON_COMMAND(ID_POPUP_IMPORTSOUNDS, OnImportSounds)
	ON_COMMAND(ID_POPUP_CREATENEWSPRITE, OnPopupCreateNewSprite)
	ON_COMMAND(ID_POPUP_UPDATE, OnPopupUpdate)
	ON_COMMAND(ID_WORLD_ADDDIR, OnAddDir)
	ON_COMMAND(ID_REZDLG_REFRESH, OnRefresh)

	ON_COMMAND(ID_PREFAB_OPEN, OnPrefabOpen)
	ON_COMMAND(ID_RELOAD_PREFAB, OnReloadPrefab)
	ON_COMMAND(ID_EDIT_PREFAB_DESCRIPTION, OnEditPrefabDescription)
	ON_COMMAND(ID_REPLACE_SELECTED_PREFABS, OnReplaceSelectedPrefabs)
	ON_COMMAND(ID_RENAME_PREFAB, OnRenamePrefab)
	ON_COMMAND(ID_FX_CREATE_NEW, OnCreateNewEffect)
	ON_COMMAND(ID_FX_ADD_AT_MARKER, OnAddEffectAtMarker)
	ON_COMMAND(ID_FX_EDIT, OnEditEffect)
	ON_COMMAND(ID_MATERIAL_NEW_INSTANCE, OnNewMaterialInstance)
	ON_COMMAND(ID_MATERIAL_CREATE_COPY, OnCreateMaterialCopy)
	ON_COMMAND(ID_MATERIAL_MAKE_WRITABLE, OnMakeMaterialsWritable)
	ON_COMMAND(ID_MATERIAL_EDIT_SELECTED, OnEditSelectedMaterials)
	ON_COMMAND(ID_MATERIAL_ADD_TO_PALETTE, OnAddMaterialToPalette)
	ON_COMMAND(ID_MATERIAL_RENAME, OnRenameMaterial)
	ON_COMMAND(ID_MATERIAL_FIND_IN_WORLD, OnFindMaterialInWorld)
	ON_WM_ERASEBKGND()
	ON_COMMAND(ID_POPUP_MAKETEXTUREWRITABLE, OnMakeTextureWritable)
	ON_COMMAND(ID_POPUP_SHOWTHUMBNAILS, OnShowThumbnails)
	ON_UPDATE_COMMAND_UI(ID_POPUP_SHOWTHUMBNAILS, OnUpdateShowThumbnails)

	//}}AFX_MSG_MAP
END_MESSAGE_MAP()




CProjectBar::CProjectBar()
{
	m_pCurTextureSel		= NULL;
	m_pCurMaterialSel		= NULL;
	m_pNewRegionDoc			= NULL;
	m_ProjectFileName[0]	= 0;
	m_szCurOcclusion[0]		= 0;
	m_TabInfo.SetSize(0);
	m_pTabImagesBitmap		= new CBitmap;
	m_bShowThumbnails		= true;
}


CProjectBar::~CProjectBar()
{
	DeleteAndClearArray(m_TabInfo);

	if(m_pTabImagesBitmap)
		delete m_pTabImagesBitmap;
}

BOOL CProjectBar::Init(CMainFrame *pFrame)
{
	CRect			rect;
	DWORD			i;
	CString			str;

	m_bShowThumbnails = true;

	// Set the project bar for the tab control
	m_Tabs.SetProjectBar(this);

	// Get the window options
	COptionsWindows *pOptions=GetApp()->GetOptions().GetWindowsOptions();

	// Setup our tab window list.
	DeleteAndClearArray(m_TabInfo);
	for (i=0; i < pOptions->GetNumBarControls(); i++)
	{
		pFrame->AddProjectControlInfo(m_TabInfo, pOptions->GetBarControl(i));
	}

	static CString strWndClass;
	if (strWndClass.IsEmpty())
	{
		strWndClass = AfxRegisterWndClass(CS_DBLCLKS);
	}

	if(!CMRCSizeDialogBar::Create(pFrame,IDD_PROJECTBAR_DLG,

	   /*WS_VISIBLE | WS_CHILD | WS_CLIPCHILDREN | */CBRS_LEFT | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_HIDE_INPLACE | CBRS_SIZE_DYNAMIC,
									   ID_VIEW_PROJECT_WINDOW))
		return FALSE;

	EnableDocking( CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT );

	str.LoadString( IDS_PROJECTBAR_TITLE );
	SetWindowText( str );

	// Setup all the tabs and stuff.
	GetClientRect( &rect );

	m_Tabs.Create(WS_CHILD|WS_VISIBLE|TCS_TOOLTIPS|TCS_MULTILINE, rect,
		this, IDC_PROJECTVIEW_TABS );

	// Load tab images
	m_TabImages.Create(20, 20, ILC_COLOR32 | ILC_MASK, 11, 1);
	m_pTabImagesBitmap->LoadBitmap(IDB_PROJECT_ICONS);
	m_TabImages.Add(m_pTabImagesBitmap, RGB(0,255,0));

	m_Tabs.SetImageList( &m_TabImages );
	m_Tabs.SetPadding( CSize(4,4) );
	m_Tabs.SetItemSize( CSize(22,22) );

	// Use the status bar's font
	m_Tabs.SetFont(pFrame->GetStatusBar()->GetFont());

	m_ToolTips.Create( this, TTS_ALWAYSTIP );

	//m_Tabs.SetTooltips( &m_ToolTips );
	//m_Tabs.EnableToolTips( FALSE );


	TC_ITEM item;
	memset( &item, 0, sizeof(item) );
	item.mask = TCIF_TEXT | TCIF_IMAGE;
	CString csTemp;

	// Load Icon info

	// Setup the tabs.
	for(i=0; i < m_TabInfo; i++)
	{
		csTemp.LoadString(m_TabInfo[i]->m_TitleStringID);
		item.pszText = csTemp.GetBuffer(0);
		item.cchTextMax = csTemp.GetLength();
		item.iImage = m_TabInfo[i]->m_ControlType;  // Specific icon for tab
		m_Tabs.InsertItem( i, &item );

		// Create the dialog.
		CMRCSizeDialogBar *pDlgBar=(CMRCSizeDialogBar *)m_TabInfo[i]->m_pWnd;
		pDlgBar->Create(&m_Tabs, MAKEINTRESOURCE(m_TabInfo[i]->m_DialogID), CBRS_NOALIGN, m_TabInfo[i]->m_SelectID);
		pDlgBar->ShowWindow(SW_HIDE);
	}

	// Select the first tab
	m_Tabs.SetCurSel(0);

	// Create the debug window
	m_DebugDlg.Create( IDD_DEBUGDLG, pFrame );

	// Show the first window
	if (m_TabInfo.GetSize() > 0)
	{
		m_pVisibleDlg = m_TabInfo[0]->m_pWnd;
		m_pVisibleDlg->ShowWindow( SW_SHOW );
	}
	else
	{
		m_pVisibleDlg=NULL;
	}

	ResizeElements();
	UpdateAll();

	Invalidate();
	UpdateWindow();

	return TRUE;
}

void CProjectBar::Term()
{
	//we also need to make sure that the rename resource dialog is no longer visible
	//so that user's can mix up resources going between projects
	GetRenameResourceDlg()->FreeAllItems();
	GetRenameResourceDlg()->ShowWindow(SW_HIDE);

	m_pCurTextureSel = NULL;
	m_pCurMaterialSel = NULL;
	m_szCurOcclusion[0] = 0;
	ClearAll();
	CloseAllRegionDocs( );
	GetProject()->Term();
}

/************************************************************************/
// This destroys the control windows that the project bar owns
void CProjectBar::DestroyControlWindows()
{
	int i;
	for (i=0; i < m_TabInfo.GetSize(); i++)
	{
		m_TabInfo[i]->m_pWnd->DestroyWindow();
	}
}

//this will take the specified resource identifier, and write it out as the
//file specified
bool CProjectBar::CreateFileFromResource(LPCTSTR pResourceID, LPCTSTR pResType, const char* pszFilename)
{
	//Note: I really feel like these resources should be freed, but all the MSDN
	//documentation says that it is uneeded, and the functions to free the
	//resources are under the obsolete section

	//the resource handle we will be loading
	HRSRC hRes = ::FindResource(GetApp()->m_hInstance, pResourceID, pResType);

	//get the size of the resource
	DWORD	nSize = ::SizeofResource(GetApp()->m_hInstance, hRes);

	//check for failure
	if(nSize == 0)
	{
		AfxMessageBox("There was an error getting the size of a resource");
		return false;
	}

	//get the memory associated with the resource
	HGLOBAL hGlob = ::LoadResource(GetApp()->m_hInstance, hRes);

	LPVOID pData = ::LockResource(hGlob);

	//check for failure
	if(pData == NULL)
	{
		AfxMessageBox("There was an error getting the data of a resource");
		return false;
	}

	//now we can write out the data to disk
	FILE* pFile = fopen(pszFilename, "wb");

	//make sure that we opened the file
	if(pFile == NULL)
	{
		CString sError;
		sError.Format("Unable to open up the file %s for writing", pszFilename);
		AfxMessageBox(sError);
		return false;
	}

	//alright, we have the file, so write it out
	fwrite(pData, nSize, 1, pFile);

	//close up and bail
	fclose(pFile);

	return true;
}


BOOL CProjectBar::Open( const char *pFilename )
{
	char pathBuffer[MAX_PATH], fileBuffer[MAX_PATH];

	CHelpers::ExtractPathAndFileName( pFilename, pathBuffer, fileBuffer );

	CWaitCursor WaitCursor;

	Term( );

	// Really load the project.
	ILTInStream* pFile = OpenInFile(pFilename);
	if( pFile )
	{
		m_Project.LoadProjectFile( *pFile );
		pFile->Release();
	}
	else
	{
		AppMessageBox( IDS_ERR_OPENFILE, MB_OK );
		return FALSE;
	}

	// Init the directory names in the project.
	if( !m_Project.OnOpenProject(pathBuffer, pFilename) )
		return FALSE;

	CString sentryFile = pathBuffer;

	// Load the layout file.
	if(GetApp()->GetOptions().GetMiscOptions()->IsLoadLYTFile())
		LoadLayoutFile( pFilename );

	LTStrCpy( m_ProjectFileName, pFilename, LTARRAYSIZE(m_ProjectFileName) );

	// Try to load the project-based run options
	GetApp()->GetOptions().GetRunOptions()->LoadFromOptionsFile();

	// Bring the object reference up to date
	g_ObjRefHtml.Generate( fileBuffer );

	// Finish up
	UpdateAll();

	GetMainFrame()->GetStatusBar()->SetPaneText(0, "Done.");

	return TRUE;
}




BOOL CProjectBar::Save()
{
	if( strlen(m_ProjectFileName) > 0 )
	{
		// Save the project file.
		ILTOutStream* pFile = OpenOutFile(m_ProjectFileName);
		if( pFile )
		{
			GetProject()->SaveProjectFile( *pFile );
			pFile->Release();
		}

		SaveLayoutFile( m_ProjectFileName );

		// Close texture palette and save if necessary
		if( IsWindow( GetMaterialDlg()->m_AllTextureDlg.m_hWnd ))
			GetMaterialDlg()->m_AllTextureDlg.DestroyWindow(false);

		// Save the project-based run options
		GetApp()->GetOptions().GetRunOptions()->SaveToOptionsFile();
	}

	return true;
}


BOOL CProjectBar::Close()
{
	if( !Save( ))
		return FALSE;

	if( !CloseAllRegionDocs( ))
		return FALSE;

	Term();
	memset(m_ProjectFileName, 0, sizeof(m_ProjectFileName));

	return TRUE;
}


BOOL CProjectBar::CloseAllRegionDocs( )
{
	// Close ALL region documents.
	while( m_RegionDocs > 0 )
	{
		CRegionDoc *pDoc = m_RegionDocs[0];

		if( !pDoc->SaveModified())
			return FALSE;
		GetApp()->m_pWorldTemplate->RemoveDocument( pDoc );
		pDoc->OnCloseDocument();
	}

	return TRUE;
}

BOOL CProjectBar::IsProjectOpen()
{
	return !LTStrEmpty(m_ProjectFileName);
}


BOOL CProjectBar::VerifyProjectIsOpen()
{
	if( IsProjectOpen() )
	{
		return TRUE;
	}
	else
	{
		AppMessageBox( IDS_NOPROJECTOPEN, MB_OK );
		return FALSE;
	}
}


void CProjectBar::ResizeElements()
{
	CRect rcWnd,rect, rcItem;
	DWORD i;


	if( ::IsWindow(m_Tabs.m_hWnd) && ::IsWindow(m_hWnd) )
	{
		// the rect of the dialog bar
		GetClientRect(&rcWnd);

		if( IsFloating() )
		{
			rcWnd.DeflateRect( 2, 2 );
			rcWnd.OffsetRect( 2, -1 );
		}
		else
		{
			rcWnd.DeflateRect( 2, 6 );
			rcWnd.OffsetRect( 2, -3 );
		}

		m_Tabs.MoveWindow( &rcWnd, FALSE );

		// move them
		m_Tabs.GetItemRect(m_Tabs.GetCurSel(),&rect);
		m_Tabs.GetClientRect(&rcWnd);
		rcWnd.top = rect.top;

		m_Tabs.GetItemRect( 0, &rcItem );
		rcWnd.top += rcItem.Height();
		rcWnd.DeflateRect( 3, 3 );

		for(i=0; i < m_TabInfo; i++)
		{
			if( ::IsWindow(m_TabInfo[i]->m_pWnd->m_hWnd) )
				m_TabInfo[i]->m_pWnd->MoveWindow( &rcWnd, TRUE );
		}
	}

}


void CProjectBar::UpdateAll()
{
	if(IsProjectOpen())
	{
		CBaseRezDlg::AnalyzeDirectoryStructure();
	}
}

void CProjectBar::ClearAll()
{
	GetTextureDlg()->ClearAll();
	UpdatePropertiesDlg();
	GetWorldsDlg()->ClearAll();
	GetSoundDlg()->ClearAll();
	GetSpriteDlg()->ClearAll();
	GetPrefabDlg()->ClearAll();
	GetMaterialDlg()->ClearAll();
	GetSpecialEffectDlg()->ClearAll();
}

void CProjectBar::UpdateTextureDlg()
{
	GetTextureDlg()->UpdateDirectories();
}

void CProjectBar::UpdatePropertiesDlg( )
{
	GetPropertiesDlg()->Redraw();
}


void CProjectBar::UpdateWorldsDlg()
{
	GetWorldsDlg()->UpdateDirectories( );
}

void CProjectBar::UpdateSoundDlg()
{
	GetSoundDlg()->UpdateDirectories( );
}

void CProjectBar::UpdateMaterialDlg()
{
	GetMaterialDlg()->UpdateDirectories( );
}

void CProjectBar::UpdateSpecialEffectDlg()
{
	GetSpecialEffectDlg()->UpdateDirectories( );
}

void CProjectBar::UpdateOcclusionDlg()
{
	GetOcclusionDlg()->UpdateDirectories( );
}

void CProjectBar::UpdateSpriteDlg()
{
	GetSpriteDlg()->UpdateDirectories( );
}

void CProjectBar::UpdatePrefabDlg()
{
	GetPrefabDlg()->UpdateDirectories( );
}

void CProjectBar::OnSize(UINT nType, int cx, int cy)
{
	CMRCSizeDialogBar::OnSize(nType, cx, cy);

	ResizeElements();
}


void CProjectBar::OnTabsSelChange(NMHDR* pNMHDR, LRESULT* pResult)
{
	CMainFrame::ProjectControl controlType = m_TabInfo[m_Tabs.GetCurSel()]->m_ControlType;

	SetTab( controlType );

	*pResult = 0;
	ResizeElements();
}






























































void CProjectBar::SetTab(CMainFrame::ProjectControl controlType)
{
	if (m_pVisibleDlg)
	{
		m_pVisibleDlg->ShowWindow( SW_HIDE );
	}
	// Set the visible dialog
	BOOL bFound=FALSE;
	int nTabIndex=0;
	int i;
	for (i=0; i < m_TabInfo.GetSize(); i++)
	{
		if (controlType == m_TabInfo[i]->m_ControlType)
		{
			m_pVisibleDlg = m_TabInfo[i]->m_pWnd;
			nTabIndex=i;
			bFound=TRUE;
			break;
		}
	}
	ASSERT(bFound);

	if (m_pVisibleDlg)
	{
		m_pVisibleDlg->ShowWindow( SW_SHOW );
	}

	m_Tabs.SetCurSel(nTabIndex);
}

/************************************************************************/
// This undocks a tab and docks it to the mainframe
void CProjectBar::UndockTab(int nIndex, CPoint position, bool bHide)
{
	// The info for thie index
	CProjectControlBarInfo *pInfo=m_TabInfo[nIndex];

	// Get the control bar
	CMRCSizeDialogBar *pControlBar=pInfo->m_pWnd;

	// Terminate the tab
	SpecialCaseTabTerm(pControlBar, pInfo->m_ControlType);

	// Destroy the control bar window
	pControlBar->DestroyWindow();

	// Get the main frame
	CMainFrame *pFrame=GetMainFrame();

	// Create the control bar
	if (pFrame->CreateProjectControlBar(pInfo->m_ControlType) != pControlBar)
	{
		ASSERT(FALSE);
	}

	if (bHide)  // Make floating tab invisible
		pFrame->ShowControlBar(pControlBar, FALSE, FALSE);

	// Dock the window to the mainframe
	pFrame->FloatControlBar(pControlBar, position);

	// Make sure that the window gets properly sized
	pControlBar->RepositionControls();

	// Do special case initialization for this tab
	SpecialCaseTabInit(pControlBar, pInfo->m_ControlType);

	// Delete the tab info for this window
	delete m_TabInfo[nIndex];
	m_TabInfo.Remove(nIndex);

	// Remove the tab for this window
	m_Tabs.DeleteItem(nIndex);

	// There is not a visible dialog anymore (until a new tab is selected)
	m_pVisibleDlg=NULL;

	// Set the new tab
	int nTabs=m_TabInfo.GetSize();
	if (nTabs > 0)
	{
		if (nTabs <= nIndex)
		{
			// Go to the last tab
			SetTab(m_TabInfo[nTabs-1]->m_ControlType);
		}
		else
		{
			// Go the next tab in line
			SetTab(m_TabInfo[nIndex]->m_ControlType);
		}
	}

	// Redraw
	Invalidate();
	UpdateWindow();
}

/************************************************************************/
// This takes an undocked control bar and inserts it into the tab dialog
void CProjectBar::DockTab(CWnd *pWnd, CMainFrame::ProjectControl controlType)
{
	// Get the control bar
	CMRCSizeDialogBar *pControlBar=(CMRCSizeDialogBar *)pWnd;

	// Terminate the window
	SpecialCaseTabTerm(pControlBar, controlType);

	// Destroy the control bar window
	CWnd *pDestroyedWindow=GetMainFrame()->DestroyProjectControlBar(controlType);
	ASSERT(pDestroyedWindow);
	ASSERT(pDestroyedWindow == pControlBar);

	// Add the tab info
	CProjectControlBarInfo *pTabInfo=GetMainFrame()->AddProjectControlInfo(m_TabInfo, controlType);

	// Make sure that the correct window was added
	ASSERT(pTabInfo->m_pWnd->GetSafeHwnd() == pControlBar->GetSafeHwnd());

	// Create a new control bar window and attach it to the tab dialog
	pControlBar->Create(&m_Tabs, pTabInfo->m_DialogID, CBRS_NOALIGN, pTabInfo->m_SelectID);
	pControlBar->ShowWindow(SW_HIDE);

	// Do special case initialization for this tab
	SpecialCaseTabInit(pControlBar, controlType);

	// Add the tab to the tab control
	int nTabIndex=m_TabInfo.GetSize()-1;

	TC_ITEM item;
	memset( &item, 0, sizeof(item) );
	item.mask = TCIF_TEXT | TCIF_IMAGE;

	CString sTemp;
	sTemp.LoadString(pTabInfo->m_TitleStringID);
	item.pszText = sTemp.GetBuffer(0);
	item.cchTextMax = sTemp.GetLength();

	// Set the item's image index
	item.iImage = m_TabInfo[nTabIndex]->m_ControlType;  // Specific icon for tab

	m_Tabs.InsertItem(nTabIndex, &item );

	// Resize the items
	ResizeElements();

	// Select tab
	SetTab(m_TabInfo[nTabIndex]->m_ControlType);

	// Redraw
	Invalidate();

	// Save the settings in the registry
	GetApp()->GetOptions().GetWindowsOptions()->SetBarControlArray(m_TabInfo);
}
/************************************************************************/
// Do special case initialization (for docking and undocking)
void CProjectBar::SpecialCaseTabInit(CMRCSizeDialogBar *pControlBar, CMainFrame::ProjectControl controlType)
{
	// Get the region doc
	CRegionDoc *pDoc=GetActiveRegionDoc();
	// Switch on the tab type
	switch (controlType)
	{
	case CMainFrame::CB_WORLDSVIEW:		// The world view
		{
			UpdateWorldsDlg();
			break;
		}
	case CMainFrame::CB_TEXTUREVIEW:	// The texture view
		{
			UpdateTextureDlg();
			break;
		}
	case CMainFrame::CB_NODESVIEW:
		{
			// The node view does not require any special case initialization
			break;
		}
	case CMainFrame::CB_PROPERTIESVIEW:	// The properties view
		{
			if (pDoc)
			{
				pDoc->SetupPropertiesDlg(FALSE);
			}
			break;
		}
	case CMainFrame::CB_SOUNDVIEW:		// The sound view
		{
			UpdateSoundDlg();
			break;
		}
	case CMainFrame::CB_SPRITEVIEW:		// The sprite view
		{
			UpdateSpriteDlg();
			break;
		}
	case CMainFrame::CB_PREFABVIEW:
		{
			UpdatePrefabDlg();
			break;
		}
	case CMainFrame::CB_MATERIALVIEW:	// The material view
		{
			UpdateMaterialDlg();
			break;
		}
	case CMainFrame::CB_FXVIEW:			// The special effects do not require any special case initialization
		{
			break;
		}
	case CMainFrame::CB_OCCLUSIONVIEW:	// The occlusion view
		{
			UpdateOcclusionDlg();
			break;
		}
	default:
		{
			ASSERT(FALSE);
		}
	}
}

/************************************************************************/
// Do special case termination (for docking and undocking)
void CProjectBar::SpecialCaseTabTerm(CMRCSizeDialogBar *pControlBar, CMainFrame::ProjectControl controlType)
{
	// Switch on the tab type
	switch (controlType)
	{
	case CMainFrame::CB_PROPERTIESVIEW:
		{
			GetPropertiesDlg()->Term();
			break;
		}
	}
}

int CProjectBar::FindTabBySelectID(DWORD id)
{
	DWORD i;
	for(i=0; i < m_TabInfo; i++)
		if(m_TabInfo[i]->m_SelectID == id)
			return (int)i;
	return -1;
}

void CProjectBar::OnImportSounds()
{
	if( VerifyProjectIsOpen() )
	{
		GetSoundDlg()->DoImportOperation();
	}
}

void CProjectBar::OnImportTgaFiles()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoImportOperation(TGA_TO_TEXTURE);
	}
}

void CProjectBar::OnImportCubeMap()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoImportCubeMapOperation();
	}
}

void CProjectBar::OnImportNormalMap()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoImportNormalMapOperation();
	}
}

void CProjectBar::OnExportPcxFile()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoExportPcxOperation();
	}
}

void CProjectBar::OnRenameTexture()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoRenameTexture();
	}
}

void CProjectBar::OnTextureProperties()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoTextureProperties();
	}
}

void CProjectBar::OnImportTextures()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoImportOperation(DTX_TO_TEXTURE);
	}
}

void CProjectBar::OnImportDDSTextures()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoImportOperation(DDS_TO_TEXTURE);
	}
}

void CProjectBar::OnShowThumbnails()
{
	m_bShowThumbnails = !m_bShowThumbnails;
	GetApp()->GetOptions().GetMiscOptions()->SetShowThumbnails(m_bShowThumbnails);

	//CMenu* pMenu = GetMenu();
	//pMenu->CheckMenuItem(ID_POPUP_SHOWTHUMBNAILS, MF_CHECKED );
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoShowThumbnails(m_bShowThumbnails);
		GetPrefabDlg()->DoShowThumbnails(m_bShowThumbnails);
		GetSpriteDlg()->DoShowThumbnails(m_bShowThumbnails);
		GetMaterialDlg()->DoShowThumbnails(m_bShowThumbnails);
		GetSpecialEffectDlg()->DoShowThumbnails(m_bShowThumbnails);
	}
}

void CProjectBar::OnUpdateShowThumbnails(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bShowThumbnails);
}

void CProjectBar::OnPopupCreateNewSprite()
{
	CString				fileName, extension, str, fullName;
	FILE				*fp;
	DFileIdent *pIdent;
	int status;
	if( VerifyProjectIsOpen() )
	{
		CStringDlg dlg;

		dlg.m_bAllowNumbers = TRUE;
		dlg.m_bAllowLetters = TRUE;
		dlg.m_bAllowFile	= TRUE;
		dlg.m_MaxStringLen = 70;
		if( dlg.DoModal(IDS_NEWSPRITE, IDS_ENTERSPRITENAME) == IDOK )
		{
			extension = ".TxAnm00";
			fileName = dfm_BuildName(GetSpriteDlg()->m_csCurrentDir, dlg.m_EnteredText + extension);
			fullName = dfm_GetFullFilename( GetFileMgr( ), fileName );
			BOOL bCreate = TRUE;

			// If the file already exist, ask if they want to overwrite...
			if( dfm_DoesFileExist( GetFileMgr(), fileName ))
			{
				str.FormatMessage( IDS_SPRITE_ALREADY_EXISTS, dlg.m_EnteredText );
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
			if( bCreate )
			{
				fp = fopen( fullName, "wb" );
				if( !fp )
				{
					str.FormatMessage( IDS_ERRORCREATING_SPRITE, dlg.m_EnteredText );
					AppMessageBox( str, MB_OK );
					return;
				}
				fclose( fp );
			}

			// Create the dialog and hook it to the document's stuff.
			dfm_GetFileIdentifier(GetFileMgr(), fileName, &pIdent);
			if(pIdent)
			{
				EditSpriteFile(pIdent);
			}
			GetSpriteDlg()->PopulateList();
		}
	}
}

void CProjectBar::OnPopupUpdate()
{
	UpdateAll();
}

void CProjectBar::GetLayoutFilename( const char *pGetFrom, char *pOutput, uint32 nOutputSize )
{
	char		pathName[256], fileName[256];
	char		baseFilename[256], extension[256];
	CString		layoutFileName;
	CString		layoutExtension;
	CHelpers::ExtractPathAndFileName( pGetFrom, pathName, fileName );
	CHelpers::ExtractFileNameAndExtension( fileName, baseFilename, extension );
	layoutExtension.LoadString( IDS_LAYOUT_EXTENSION );
	layoutFileName = pathName;
	layoutFileName = dfm_BuildName( layoutFileName, baseFilename + layoutExtension );
	LTStrCpy( pOutput, layoutFileName, nOutputSize );
}












//------------------------------------------------------------------------------
//
//  CProjectBar::LoadLayoutFile()
//
//  Purpose:	Loads layout file containing regions left open when project was
//				closed.
//
//------------------------------------------------------------------------------
void CProjectBar::LoadLayoutFile( const char *pPathName )
{
	char				layoutFilename[MAX_PATH], docName[MAX_PATH];
	CString				docFilename, ext;
	BYTE				statusByte;
	CRect				rect;
	uint32				i, nRegionDocs;
	CRegionView			*pRegionView;
	CRegionFrame		*pRegionFrame;
	CSplitterWnd		*pSplitter;
	POSITION			pos;
	CRegionDoc			*pRegionDoc;
	CObject				*pObj;
	CMultiDocTemplate	*pRegionTemp = GetApp()->m_pWorldTemplate;

	// Create layout name based on project name...
	GetLayoutFilename( pPathName, layoutFilename, LTARRAYSIZE(layoutFilename) );

	//figure out what the path is for this project
	char directoryName[MAX_PATH];
	char fileName[MAX_PATH];
	CHelpers::ExtractPathAndFileName( pPathName, directoryName, fileName );
	ILTInStream* pFile = OpenInFile(layoutFilename);
	if( pFile )
	{
		ILTInStream& file = *pFile;

		// Read in all the Region docs and views.
		file >> nRegionDocs;
		nRegionDocs = MIN(nRegionDocs, 20);
		for( i=0; i < nRegionDocs; i++ )
		{
   			// Read document name...
   			file.ReadString(docName, MAX_PATH);

			//if the file is relative, we need to prepend the directory name onto it
			if(!CHelpers::IsFileAbsolute(docName))
			{
				LTStrCpy(docName, dfm_BuildName(directoryName, docName), LTARRAYSIZE(docName));
			}

			//now figure out the filename and extension
 			char filename[MAX_PATH];
 			char filenameExt[MAX_PATH];
			CHelpers::ExtractFileNameAndExtension( docName, filename, filenameExt );

			// Open the region document...
			pRegionDoc = OpenRegionDoc( docName );
			if( pRegionDoc )
			{
				// Read all views...
				pos = pRegionDoc->GetFirstViewPosition();
				while(1)
				{
					// Read status byte...
					// This byte is '1' if there is another view for this document, or '0'
					// if the last view was already read...
					file >> statusByte;

					// Handle condition when finished reading views...
					if( statusByte == 0 )
					{
						// Get the frame for the document...
						pRegionFrame = ( CRegionFrame * )pRegionView->GetParent()->GetParent();
						ASSERT( pRegionFrame );

						// Read in the window placement...
						WINDOWPLACEMENT wp;
						uint32 temp;
						wp.length = sizeof( WINDOWPLACEMENT );
						file >> temp;  wp.flags = temp;
						file >> temp;  wp.showCmd = temp;
						file >> temp;	wp.ptMinPosition.x = temp;
						file >> temp;	wp.ptMinPosition.y = temp;
						file >> temp;	wp.ptMaxPosition.x = temp;
						file >> temp;	wp.ptMaxPosition.y = temp;
						file >> temp;	wp.rcNormalPosition.left = temp;
						file >> temp;	wp.rcNormalPosition.top = temp;
						file >> temp;	wp.rcNormalPosition.right = temp;
						file >> temp;	wp.rcNormalPosition.bottom = temp;
						pRegionFrame->SetWindowPlacement( &wp );


						// Split the window panes evenly...
						pRegionFrame->GetClientRect( &rect );
						pSplitter = pRegionFrame->GetSplitter( );
						ASSERT( pSplitter );
						pSplitter->SetRowInfo( 0, rect.Height()/2, 10 );
						pSplitter->SetColumnInfo( 0, rect.Width()/2, 10 );
						pSplitter->RecalcLayout();
						pRegionFrame->Invalidate( FALSE );
						break;
					}

					// Handle condition when another view needs to be read...
					else if( statusByte == 1 )
					{
						// Get pointer to view...
						if( pos )
						{
							pObj = (CRegionView*)pRegionDoc->GetNextView( pos );
						}
						else
						{
							pObj = pRegionDoc->CreateNewRegionView();
						}

						// Load info about the view...
						if( pObj->IsKindOf( RUNTIME_CLASS( CRegionView )))
						{
							pRegionView = (CRegionView*)pObj;
							pRegionView->LoadProjFile( file );
						}
					}
					else
						return;
				}
			}
		}
		file.Release();
	}
}







//------------------------------------------------------------------------------
//
//  CProjectBar::SaveLayoutFile()
//
//  Purpose:	Saves layout file containing regions left open when project was
//				closed.
//
//------------------------------------------------------------------------------
void CProjectBar::SaveLayoutFile( const char *pPathName )
{
	char			layoutFilename[MAX_PATH];
	char			directoryName[MAX_PATH];
	char			fileName[MAX_PATH];
	uint32			i;
	CRegionDoc		*pDoc;
	CRegionView		*pRegionView;
	POSITION		pos;
	CRect			rect;

	// Create layout file name based on project file name...
	GetLayoutFilename( pPathName, layoutFilename, LTARRAYSIZE(layoutFilename) );

	//get the path and filename
	CHelpers::ExtractPathAndFileName( pPathName, directoryName, fileName );
	ILTOutStream* pFile = OpenOutFile(layoutFilename);
	if( pFile )
	{
		ILTOutStream& file = *pFile;

		// Write out the CRegionDoc and view descriptions.
		file << m_RegionDocs.GetSize();
		for( i=0; i < m_RegionDocs; i++ )
		{
			pDoc = m_RegionDocs[i];

			//make the files inside be relative to the path
			CString sFilename = pDoc->m_FileName;

			//if it starts up with the same directory, save it
			uint32 nDirLen = strlen(directoryName);
			if(sFilename.Left(nDirLen).CompareNoCase(directoryName) == 0)
			{
				sFilename = sFilename.Mid(nDirLen);
				if(sFilename.GetLength() && ((sFilename[0] == '\\') || (sFilename[0] == '/')))
					sFilename = sFilename.Mid(1);
			}

			// Write the filename of the doc...
			file.WriteString( (char*)((const char*)sFilename) );

			// Write out info on views...
			pos = pDoc->GetFirstViewPosition();
			while( pos )
			{
				pRegionView = (CRegionView*)pDoc->GetNextView(pos);
				if( pRegionView->IsKindOf(RUNTIME_CLASS(CRegionView)) )
				{
					// Write status byte which says view info follows...
					file << (BYTE)1;
					pRegionView->SaveProjFile( file );
				}
			}

			// Write status byte which says finished writing view info...
			file << (BYTE)0;
			WINDOWPLACEMENT wp;
			uint32 temp;
			CRegionFrame *pRegionFrame;

			// Write out frame position info...
			wp.length = sizeof( WINDOWPLACEMENT );
			ASSERT( pRegionView->GetParent( ));
			pRegionFrame = ( CRegionFrame * )pRegionView->GetParent()->GetParent( );
			ASSERT( pRegionFrame );
			pRegionFrame->GetWindowPlacement( &wp );
			wp.flags = 0;
			if( GetMainFrame( )->IsZoomed( ))
				wp.flags |= WPF_RESTORETOMAXIMIZED;
			temp = wp.flags;  file << temp;
			temp = wp.showCmd;  file << temp;
			file << wp.ptMinPosition.x;
			file << wp.ptMinPosition.y;
			file << wp.ptMaxPosition.x;
			file << wp.ptMaxPosition.y;
			file << wp.rcNormalPosition.left;
			file << wp.rcNormalPosition.top;
			file << wp.rcNormalPosition.right;
			file << wp.rcNormalPosition.bottom;
		}
		file.Release();
	}
}
















CRegionDoc* CProjectBar::OpenRegionDoc(const char* fullName, bool bForceSyncObjects, bool bAllowPropSync)
{
	CRegionDoc			*pDoc;
	CMultiDocTemplate	*pDocTemp = GetApp()->m_pWorldTemplate;
	POSITION			docPos;

	// This whole block replaces this line .. I had to prevent MFC from adding it to the MRU list.
	// pDoc = (CRegionDoc*)pDocTemp->OpenDocumentFile( pName, TRUE );
	{
		BOOL				bAutoDelete;
		CFrameWnd			*pFrame;
		for( docPos = pDocTemp->GetFirstDocPosition(); docPos != NULL; )
		{
			pDoc = ( CRegionDoc * )pDocTemp->GetNextDoc( docPos );
			if( !pDoc->m_FileName.CompareNoCase(fullName))
			{
				POSITION pos;
				CView *pView;
				pos = pDoc->GetFirstViewPosition( );
				if( pos == NULL )
					return NULL;
				pView = pDoc->GetNextView( pos );
				pView->GetParentFrame( )->BringWindowToTop( );
				return NULL;
			}
		}
		pDoc = (CRegionDoc*)pDocTemp->CreateNewDocument();
		ASSERT_VALID(pDoc);
		bAutoDelete = pDoc->m_bAutoDelete;
		pDoc->m_bAutoDelete = FALSE;   // don't destroy if something goes wrong
		pFrame = pDocTemp->CreateNewFrame(pDoc, NULL);
		ASSERT_VALID(pFrame);
		pDoc->m_bAutoDelete = bAutoDelete;

		// open an existing document
		CWaitCursor wait;
		if (!pDoc->InitDocument(fullName, bForceSyncObjects, bAllowPropSync))
		{
			// user has be alerted to what failed in OnOpenDocument
			TRACE0("CDocument::OnOpenDocument returned FALSE.\n");
			pFrame->DestroyWindow();
			return NULL;
		}
		pDoc->SetPathName(fullName, FALSE);
		pDocTemp->InitialUpdateFrame( pFrame, pDoc, TRUE );
	}
	pDoc->SetTitle(pDoc->IsModified());
	m_RegionDocs.Append( pDoc );

	// Set view info...
	POSITION pos;
	CRegionView *pView;
	CRegionFrame *pRegionFrame;
	pos = pDoc->GetFirstViewPosition();
	ASSERT( pos );
	pView = ( CRegionView * )pDoc->GetNextView( pos );

	ASSERT( pView );
	pRegionFrame = ( CRegionFrame * )pView->GetParent()->GetParent();
	ASSERT( pRegionFrame );
	CRect rect;
	WINDOWPLACEMENT wPlace;
	AfxGetMainWnd( )->GetClientRect( &rect );
	AfxGetMainWnd( )->ClientToScreen( &rect );
	wPlace.length = sizeof( WINDOWPLACEMENT );
	pRegionFrame->GetWindowPlacement( &wPlace );
	wPlace.showCmd = SW_SHOWMAXIMIZED;
	pRegionFrame->SetWindowPlacement( &wPlace );
	pView->On4ViewConfiguration( );
	GetNodeView()->Init(pDoc);
	pDoc->NotifySelectionChange();
	return pDoc;
}

void CProjectBar::RemoveRegionDoc( CRegionDoc *pDoc )
{
	DWORD		index = m_RegionDocs.FindElement(pDoc);
	if( index != BAD_INDEX )
		m_RegionDocs.Remove( index );
}

void CProjectBar::EditSpriteFile(DFileIdent *pIdent)
{
	CSpriteEditDlg SpriteEditDlg;
	SpriteEditDlg.m_pFile = pIdent;
	SpriteEditDlg.DoModal();
}

bool CProjectBar::EditFile(const char* pszFile)
{
	if(!m_ProjectFileName)
		return false;
	if(!m_ProjectFileName[0])
		return false;
	int nExtension = CResExtUtil::GetExtensionIndex(pszFile);
	if(nExtension < 0)
		return false;
	const char* pszExtension = &pszFile[nExtension];

	DFileIdent* pIdent;
	dfm_GetFileIdentifier(GetFileMgr(), pszFile, &pIdent);
	if(!pIdent)
		return false;

	if(LTStrICmp(pszExtension, "dds") == 0)
	{
		CMoArray<DFileIdent*> Selections;
		Selections.Insert(0, pIdent);
		GetTextureDlg()->DoTextureProperties(Selections);
	}
	else if(LTStrICmp(pszExtension, "TxAnm00") == 0)
	{
		GetProjectBar()->EditSpriteFile(pIdent);
	}
	else if(LTStrIEquals(pszExtension, "Mat00"))
	{
		CMaterialPropertiesDlg Dlg(NULL);
		Dlg.m_Materials.Append(pIdent);
		Dlg.DoModal();
	}
	else if(LTStrIEquals(pszExtension, "wav"))
	{
		CString sFullName = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
		PlaySound(sFullName, AfxGetInstanceHandle(), SND_FILENAME | SND_ASYNC | SND_PURGE);
	}

	return true;
}

//given the name this will find and select the prefab in the prefab pane
bool CProjectBar::SelectPrefab(const char* pszPrefabName)
{
	return GetPrefabDlg()->SelectPrefab(pszPrefabName);
}

void CProjectBar::SetCurTextureSel(DFileIdent *pIdent)
{
	m_pCurTextureSel = pIdent;
}

void CProjectBar::SetCurMaterialSel(DFileIdent *pIdent)
{
	m_pCurMaterialSel = pIdent;
}

void CProjectBar::SetCurOcclusion(const char* pszName)
{
	LTStrCpy(m_szCurOcclusion, pszName, LTARRAYSIZE(m_szCurOcclusion));
}

static const TCHAR szProjectBarSection[] = _T("%s-ProjectBar");
static const TCHAR szProjectBarDefaultCx[] = _T("Default.Cx");
static const TCHAR szProjectBarDefaultCy[] = _T("Default.Cy");
void CProjectBar::RestoreRegistryInfo( LPCTSTR lpszProfileName )
{
	CWinApp* pApp = AfxGetApp();
	TCHAR szSection[256];
	wsprintf( szSection, szProjectBarSection, lpszProfileName);
//	m_sizeDefault.cx = pApp->GetProfileInt( szSection, szProjectBarDefaultCx, m_sizeDefault.cx );
//	m_sizeDefault.cy = pApp->GetProfileInt( szSection, szProjectBarDefaultCy, m_sizeDefault.cy );
//	m_sizeDocked = m_sizeFloating = m_sizeDefault;
	m_bShowThumbnails = GetApp()->GetOptions().GetMiscOptions()->GetShowThumbnails();
}

void CProjectBar::SaveRegistryInfo( LPCTSTR lpszProfileName )
{
	CWinApp* pApp = AfxGetApp();
	TCHAR szSection[256];
	wsprintf( szSection, szProjectBarSection, lpszProfileName);
//	pApp->WriteProfileInt( szSection, szProjectBarDefaultCx, m_sizeDocked.cx );
//	pApp->WriteProfileInt( szSection, szProjectBarDefaultCy, m_sizeDocked.cy );
	// Save Icons preferences
	// Save Thumbnails preferences
	GetApp()->GetOptions().GetMiscOptions()->SetShowThumbnails(m_bShowThumbnails);

	// Save the settings in the registry
	GetApp()->GetOptions().GetWindowsOptions()->SetBarControlArray(m_TabInfo);
}

void CProjectBar::OnReplaceSelectedPrefabs()
{
	GetPrefabDlg()->OnReplaceSelectedPrefabs();
}

void CProjectBar::OnRenamePrefab()
{
	GetPrefabDlg()->OnRenamePrefab();
}

void CProjectBar::OnPrefabOpen() 
{
	GetPrefabDlg()->OnPrefabOpen();	
}

// NOTE: This function uses ID_WORLD_ADDDIR but is actually where the directory-adding code goes.
void CProjectBar::OnAddDir()
{
	CString path;
	CResNewDir dlg;
	CBaseRezDlg *pVisibleDlg;
	if(m_pVisibleDlg)
	{
		if(m_pVisibleDlg->IsKindOf(RUNTIME_CLASS(CBaseRezDlg)))
		{
			pVisibleDlg = (CBaseRezDlg*)m_pVisibleDlg;
			if(dlg.DoModal() == IDOK)
			{
				path = dfm_BuildName(pVisibleDlg->m_csCurrentDir, dlg.m_szNewDir);
				CResourceMgr::CreateDir(path, pVisibleDlg->m_ResourceType);
				pVisibleDlg->UpdateDirectories();
				pVisibleDlg->Invalidate(FALSE);
			}
		}
	}
}

BOOL CProjectBar::GetModelDims( const char *szModelFile, LTVector *pDims )
{
	if( !pDims || !szModelFile )
		return FALSE;

	pDims->Init();

	if(!CResExtUtil::IsFileOfType(szModelFile, RESEXT_MODEL_UNCOMPRESSED) && !CResExtUtil::IsFileOfType(szModelFile, RESEXT_MODEL_COMPRESSED))
		return FALSE;

	CLTALoadOnlyAlloc Allocator(2048);
	CLTAReader reader;
	if(!reader.Open(szModelFile, CLTAUtil::IsFileCompressed(szModelFile)))
		return FALSE;

	CLTANode* root = CLTANodeReader::LoadNode(&reader, "dims", &Allocator);
	CLTANode* node = root->GetElement(1);
	pDims->x = atof(node->GetElement(0)->GetValue());
	pDims->y = atof(node->GetElement(1)->GetValue());
	pDims->z = atof(node->GetElement(2)->GetValue());
	reader.Close();
	Allocator.FreeNode(root);
	Allocator.FreeAllMemory();

	return TRUE;
}

void CProjectBar::OnMakeTextureWritable()
{
	if( VerifyProjectIsOpen() )
	{
		GetTextureDlg()->DoMakeTextureWritable();
	}
}

void CProjectBar::OnHideCurrent()
{
	// Get the currently selected tab
	int nIndex = m_Tabs.GetCurSel(); 

	// Check for no selection
	if (nIndex == -1)  return;

	// Undock and hide tab
	UndockTab(nIndex, CPoint(200,200), true);
}











































































void CProjectBar::OnUnhideAll()
{
	CFrameWnd* pFrameWnd;

	// Properties dialog
	if (!IsTabPresent(CMainFrame::CB_PROPERTIESVIEW) && !GetPropertiesDlg()->IsWindowVisible())
	{		
		pFrameWnd = GetPropertiesDlg()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetPropertiesDlg(), CPoint(0,0));
		DockTab(GetPropertiesDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_PROPERTIESVIEW);
	}

	// Texture dialog
	if (!IsTabPresent(CMainFrame::CB_TEXTUREVIEW) && !GetTextureDlg()->IsWindowVisible())
	{
		pFrameWnd = GetTextureDlg()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetTextureDlg(), CPoint(0,0));
		DockTab(GetTextureDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_TEXTUREVIEW);
	}

	// Worlds dialog
	if (!IsTabPresent(CMainFrame::CB_WORLDSVIEW) && !GetWorldsDlg()->IsWindowVisible())
	{
		pFrameWnd = GetWorldsDlg()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetWorldsDlg(), CPoint(0,0));
		DockTab(GetWorldsDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_WORLDSVIEW);
	}

	// Sound dialog
	if (!IsTabPresent(CMainFrame::CB_SOUNDVIEW) && !GetSoundDlg()->IsWindowVisible())
	{
		pFrameWnd = GetSoundDlg()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetSoundDlg(), CPoint(0,0));
		DockTab(GetSoundDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_SOUNDVIEW);
	}

	// Occlusion dialog
	if (!IsTabPresent(CMainFrame::CB_OCCLUSIONVIEW) && !GetOcclusionDlg()->IsWindowVisible())
	{
		pFrameWnd = GetOcclusionDlg()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetOcclusionDlg(), CPoint(0,0));
		DockTab(GetOcclusionDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_OCCLUSIONVIEW);
	}

	// Sprite dialog
	if (!IsTabPresent(CMainFrame::CB_SPRITEVIEW) && !GetSpriteDlg()->IsWindowVisible())
	{
		pFrameWnd = GetSpriteDlg()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetSpriteDlg(), CPoint(0,0));
		DockTab(GetSpriteDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_SPRITEVIEW);
	}

	// Nodeview dialog
	if (!IsTabPresent(CMainFrame::CB_NODESVIEW) && !GetNodeView()->IsWindowVisible())
	{
		pFrameWnd = GetNodeView()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetNodeView(), CPoint(0,0));
		DockTab(GetNodeView(), (CMainFrame::ProjectControl)CMainFrame::CB_NODESVIEW);
	}

	// Prefab dialog
	if (!IsTabPresent(CMainFrame::CB_PREFABVIEW) && !GetPrefabDlg()->IsWindowVisible())
	{
		pFrameWnd = GetPrefabDlg()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetPrefabDlg(), CPoint(0,0));
		DockTab(GetPrefabDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_PREFABVIEW);
	}

	// Material dialog
	if (!IsTabPresent(CMainFrame::CB_MATERIALVIEW) && !GetMaterialDlg()->IsWindowVisible())
	{
		pFrameWnd = GetMaterialDlg()->GetParentFrame();
		ASSERT(pFrameWnd);
		pFrameWnd->FloatControlBar(GetMaterialDlg(), CPoint(0,0));
		DockTab(GetMaterialDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_MATERIALVIEW);
	}

	// Special effect dialog
	if (!IsTabPresent(CMainFrame::CB_FXVIEW) && !GetMaterialDlg()->IsWindowVisible())
	{
		pFrameWnd = GetSpecialEffectDlg()->GetParentFrame();
		ASSERT(pFrameWnd);

		pFrameWnd->FloatControlBar(GetSpecialEffectDlg(), CPoint(0,0));
		DockTab(GetSpecialEffectDlg(), (CMainFrame::ProjectControl)CMainFrame::CB_FXVIEW);
	}

}


bool CProjectBar::IsTabPresent(CMainFrame::ProjectControl tabType)
{
	for (int32 i=0; i<m_TabInfo; i++)
	{
		if (tabType == m_TabInfo[i]->m_ControlType)  return true;
	}

	return false;
}

/************************************************************************/
// This gets called when the user selects "Dock" from the context menu or clicks 'X'
void CProjectBar::OnReloadPrefab()
{
	GetPrefabDlg()->OnReloadPrefab();
}

void CProjectBar::OnEditPrefabDescription()
{
	GetPrefabDlg()->OnEditPrefabDescription();
}

void CProjectBar::OnCreateNewEffect()
{
	GetSpecialEffectDlg()->OnCreateNewEffect();
}

void CProjectBar::OnAddEffectAtMarker()
{
	GetSpecialEffectDlg()->OnAddEffectAtMarker();
}

void CProjectBar::OnEditEffect()
{
	GetSpecialEffectDlg()->OnEditEffect();
}

void CProjectBar::OnNewMaterialInstance()
{
	GetMaterialDlg()->OnNewMaterialInstance();
}

void CProjectBar::OnCreateMaterialCopy()
{
	GetMaterialDlg()->OnCreateMaterialCopy();
}

void CProjectBar::OnMakeMaterialsWritable()
{
	GetMaterialDlg()->OnMakeMaterialsWritable();
}

void CProjectBar::OnEditSelectedMaterials()
{
	GetMaterialDlg()->OnEditSelectedMaterials();
}

void CProjectBar::OnAddMaterialToPalette()
{
	if( VerifyProjectIsOpen() )
	{
		GetMaterialDlg()->OnAddMaterialToPalette();
	}
}

void CProjectBar::OnRenameMaterial()
{
	if( VerifyProjectIsOpen() )
	{
		GetMaterialDlg()->OnRenameMaterial();
	}
}

void CProjectBar::OnFindMaterialInWorld()
{
	if( VerifyProjectIsOpen() )
	{
		GetMaterialDlg()->OnFindMaterialInWorld();
	}
}

void CProjectBar::OnRefresh()
{
	if(m_pVisibleDlg && m_pVisibleDlg->IsKindOf(RUNTIME_CLASS(CBaseRezDlg)))
	{
		CBaseRezDlg* pDlg = (CBaseRezDlg*)m_pVisibleDlg;
		pDlg->UpdateDirectories();
		pDlg->Invalidate(FALSE);
	}
}
