// TextureDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "texturedlg.h"
#include "editprojectmgr.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "projectbar.h"
#include "texture.h"
#include "textureprop.h"
#include "stringdlg.h"
#include "ImportCubeMapDlg.h"
#include "RenameResourceDlg.h"
#include "ImportBumpMapDlg.h"
#include "dtxmgr.h"
#include "ddsfile.h"
#include "filefilter.h"
#include "fileutils.h"
#include "sourcecontrolmgr.h"
#include "iltinstream.h"
#include "iltoutstream.h"
#include "ltoutconverter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern ILTInStream* OpenInFile(const char* pszFilename);
extern ILTOutStream* OpenOutFile(const char* pszFilename);

#define TEXTURE_EXTENSION	".dds"

/////////////////////////////////////////////////////////////////////////////
// CTextureDlg dialog

BOOL GetTextureDimensions(DFileIdent *pIdent, uint32 *pWidth, uint32 *pHeight)
{
	*pWidth = *pHeight = 0;

	if(!pIdent)
		return FALSE;

	CString sExtension = CFileUtils::GetExtension(pIdent->m_Filename);

	ILTInStream* pFile = dfm_OpenFileRelative(GetFileMgr(), pIdent->m_Filename);
	if(!pFile)
	{
		CString sFullName = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
		AddDebugMessage("Unable to open texture file: %s.", sFullName);
		return FALSE;
	}

	if(!ReadDDSInfo(pFile, pWidth, pHeight, NULL, NULL, NULL, NULL))
	{
		*pWidth = 0;
		*pHeight = 0;
	}

	pFile->Release();
	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// CTextureDlg dialog


CTextureDlg::CTextureDlg() :
	m_TexturePreview(0)
{
	//{{AFX_DATA_INIT(CTextureDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT

	m_hCurrentItem		= NULL;
	m_hCurrentTextureDir	= 0;
	m_nCurrentTextureIndex	= -1;
	InitBaseRezDlg("dds", &m_TextureTree, &m_TextureList, RESTYPE_TEXTURE);
}

CTextureDlg::~CTextureDlg()
{
}

void CTextureDlg::DoDataExchange(CDataExchange* pDX)
{
	//{{AFX_DATA_MAP(CTextureDlg)
	DDX_Control(pDX, IDC_BASEREZ_TREE, m_TextureTree);
	DDX_Control(pDX, IDC_BASEREZ_LIST, m_TextureList);
	DDX_Control(pDX, IDC_WORLD_PREVIEW, m_TexturePreview);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CTextureDlg, CBaseImgDlg)
	//{{AFX_MSG_MAP(CTextureDlg)
	ON_WM_CONTEXTMENU()
	ON_WM_SIZE()
	ON_NOTIFY( NM_CLICK, IDC_BASEREZ_LIST, OnSelTexture )
	ON_NOTIFY( NM_DBLCLK, IDC_BASEREZ_LIST, OnOpenTexture )
	ON_NOTIFY(LVN_KEYDOWN, IDC_BASEREZ_LIST, OnKeySelTexture)
	ON_NOTIFY(TVN_SELCHANGED, IDC_BASEREZ_TREE, OnSelchangedDirectory)
	ON_WM_DESTROY()
	ON_NOTIFY(TVN_ITEMEXPANDING, IDC_BASEREZ_TREE, OnItemexpandingBaserezTree)
	ON_NOTIFY(TVN_ITEMEXPANDED, IDC_BASEREZ_TREE, OnItemexpandedDirectory)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTextureDlg message handlers

BOOL CTextureDlg::OnInitDialogBar() 
{
	CBaseRezDlg::OnInitDialogBar();
	InitBaseImgDlg((CListCtrl*)GetDlgItem(IDC_BASEREZ_LIST), (CTreeCtrl*)GetDlgItem(IDC_BASEREZ_TREE), GetDlgItem(IDC_WORLD_PREVIEW), IDI_TEXTURE_TAB_ICON);
	
	CRect rect;
	m_TextureList.GetClientRect( &rect );

	m_TextureList.InsertColumn(0,"Name",LVCFMT_LEFT,rect.Width()/2,-1);
	m_TextureList.InsertColumn(1,"Size",LVCFMT_RIGHT,rect.Width()/2,-1);

	m_TexturePreview.EnableFlags(CPreviewCtrl::PREVIEW_BUFFERED);
	LoadLayout();

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}











void CTextureDlg::OnContextMenu(CWnd* pWnd, CPoint point) 
{
	CMenu menu;
	CMenu* pPopup;
	
	if(!GetProjectBar()->IsProjectOpen())
		return;

	//also don't allow the menu to come up if no directory is selected
	if(m_TextureTree.GetSelectedItem() == NULL)
	{
		MessageBox("You must select a directory above to perform texture operations in", "Please select a texture directory", MB_ICONEXCLAMATION | MB_OK);
		return;
	}

	if(pWnd->m_hWnd == m_TextureTree.m_hWnd)
	{
		VERIFY(menu.LoadMenu(CG_IDR_POPUP_TEXTURETREE));
		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);
	}
	else if(pWnd->m_hWnd == m_TextureList.m_hWnd)
	{
		VERIFY(menu.LoadMenu(CG_IDR_POPUP_TEXTURELIST));
		menu.CheckMenuItem(ID_POPUP_SHOWTHUMBNAILS, GetProjectBar()->m_bShowThumbnails ? MF_CHECKED : MF_UNCHECKED );

		CPoint ClientPoint(point);
		m_TextureList.ScreenToClient(&ClientPoint);

		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);

		int nItem = m_TextureList.HitTest(ClientPoint);
		if((nItem != -1) && (m_TextureList.GetSelectedCount() == 1))
		{
			DFileIdent* pIdent = (DFileIdent*)m_TextureList.GetItemData(nItem);
			if(pIdent)
				AppendSourceControlMenu(menu.GetSubMenu(0), pIdent);
		}
	}
	else
		return;

	pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, AfxGetMainWnd());	
}

/************************************************************************/
// This is called to reposition the controls
void CTextureDlg::RepositionControls()
{
	if( ::IsWindow(m_hWnd))
	{
		CBaseImgDlg::RepositionControls();

		// Adjust columns
		if (m_TextureList)
		{
			CRect rect;
			m_TextureList.GetClientRect( &rect );

			m_TextureList.SetColumnWidth(0, rect.Width()/2);
			m_TextureList.SetColumnWidth(1, rect.Width()/2);
		}
	}		
}

void CTextureDlg::OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here
//	LPPOINT lpPoint=new POINT;
//	UINT* pnFlags=new UINT;
	DDirIdent *pIdent;

//	GetCursorPos(lpPoint);
//	m_TextureTree.ScreenToClient(lpPoint);
//	HTREEITEM hItem=m_TextureTree.HitTest(*lpPoint,pnFlags);
	HTREEITEM hItem=pNMTreeView->itemNew.hItem;

	if(hItem)
	{
		pIdent = (DDirIdent*)m_TextureTree.GetItemData(hItem);
		if(pIdent)
		{
			m_csCurrentDir = pIdent->m_Filename;
			m_hCurrentItem = hItem;

			PopulateList();

			// Make sure only the current directory has the selected list item set
			if (m_hCurrentItem == m_hCurrentTextureDir)
				m_TextureList.SetItemState(m_nCurrentTextureIndex, LVIS_SELECTED, LVIS_SELECTED);
		}
	}

	RepositionControls(); // Update sizes of things, such as columns in the texture list

	//cleanup
//	delete lpPoint;
//	delete pnFlags;

	*pResult = 0;
}

void CTextureDlg::OnSelTexture( NMHDR * pNMHDR, LRESULT * pResult )
{
	POINT point;
	UINT nFlags;

	GetCursorPos(&point);
	m_TextureList.ScreenToClient(&point);

	int nItem=m_TextureList.HitTest(point,&nFlags);

	if(nItem >= 0)
	{
		ChangeSelection(nItem, FALSE);
	}

	*pResult = 0;
}

void CTextureDlg::OnOpenTexture( NMHDR * pNMHDR, LRESULT * pResult )
{
	POINT point;
	UINT nFlags;
	DFileIdent *pIdent;

	GetCursorPos(&point);
	m_TextureList.ScreenToClient(&point);

	int nItem=m_TextureList.HitTest(point,&nFlags);

	if(nItem >= 0)
	{
		pIdent = (DFileIdent*)m_TextureList.GetItemData(nItem);
		GetProjectBar()->SetCurTextureSel(pIdent);
		UpdatePreview();

		DoTextureProperties();
	}

	*pResult = 0;
}

void CTextureDlg::OnKeySelTexture( NMHDR * pnkd, LRESULT * pResult )
{
	int nIndex = m_TextureList.GetNextItem(-1,LVNI_SELECTED);
	int nOldIndex = nIndex;
	*pResult = 0;
	
	LV_KEYDOWN *pPnkd = reinterpret_cast<LV_KEYDOWN FAR*>(pnkd);

	switch(pPnkd->wVKey)
	{
		// Up arrow
		case VK_UP:	
			nIndex--; break;
		// Down Arrow
		case VK_DOWN: 
			nIndex++; break;
		// Page up
		case VK_PRIOR: 
			nIndex -= m_TextureList.GetCountPerPage(); break;
		// Page down
		case VK_NEXT: 
			nIndex += m_TextureList.GetCountPerPage(); break;
		// Anything else
		default:	return;
	}

	// Keep the index inside the bounds of the list
	if (nIndex < 0)
		nIndex = 0;
	else if (nIndex >= m_TextureList.GetItemCount())
		nIndex = m_TextureList.GetItemCount() - 1;

	// Re-display the texture if it's changed
	if (nOldIndex != nIndex)
		ChangeSelection(nIndex);

	return;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CTextureDlg::ChangeSelection
//
//	PURPOSE:
//
// ----------------------------------------------------------------------- //

void CTextureDlg::ChangeSelection(int nIndex, BOOL bClearSelect)
{
	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();

	//make sure that no other textures are selected
	if (bClearSelect)
	{
		for (int iLoop = 0; iLoop < m_TextureList.GetItemCount(); iLoop++)
			m_TextureList.SetItemState(iLoop, 0, LVIS_SELECTED);
	}

	//set up information about the texture
	m_hCurrentTextureDir = m_hCurrentItem;
	m_nCurrentTextureIndex = nIndex;
	m_TextureList.SetItemState(nIndex, LVIS_SELECTED, LVIS_SELECTED);
	m_TextureList.SetSelectionMark(nIndex);
	m_TextureList.EnsureVisible(nIndex, FALSE);

	GetProjectBar()->SetCurTextureSel((DFileIdent*)m_TextureList.GetItemData(nIndex));
	UpdatePreview();	
}

void CTextureDlg::SetListItemText(int nItem, CString &relativeFilename)
{
	DFileIdent *pIdent;
	char szTemp[100];
	uint32 width, height;

	// insert the texture dimensions
	pIdent = (DFileIdent*)m_TextureList.GetItemData(nItem);
	if(pIdent)
	{
		GetTextureDimensions(pIdent, &width, &height);

		LTSNPrintF(szTemp, sizeof(szTemp), "%d x %d", width, height);
		m_TextureList.SetItemText(nItem, 1, szTemp);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CTextureDlg::DoImportOperation
//
//	PURPOSE:
//
// ----------------------------------------------------------------------- //

BOOL CTextureDlg::DoImportOperation(DWORD flags)
{
	CString			importExt, fileMask, newExtension, sFileName;
	CString			pathName, targetFilename, tempStr, relativeTargetFilename;

	POSITION		pos;
	char			fileTitle[256];
	char			fileName[256], fileExt[256];
	
	int				status, item;
	bool			success;
	CStringDlg		stringDlg;

	
	// If no directory is selected, then we can't import anything.
	if(!IsDirectorySelected())
		return FALSE;


	if(flags == TGA_TO_TEXTURE)
	{
		importExt.LoadString( IDS_TGA_EXTENSION );
		fileMask.LoadString( IDS_TGA_FILEMASK );
	}
	else if(flags == DTX_TO_TEXTURE)
	{
		importExt.LoadString( IDS_TEXTURE_EXTENSION );
		fileMask.LoadString( IDS_TEXTURE_FILEMASK );
	}
	else
	{
		std::string sFilter;
		BuildFileFilter(sFilter, 2, eFileFilter_TextureSource, eFileFilter_All);

		importExt = TEXTURE_EXTENSION;
		fileMask = sFilter.c_str();
	}
	
	newExtension = TEXTURE_EXTENSION;
	sFileName = GetProject()->m_BaseProjectDir + "\\Tex\\*" + importExt;

	CHelperFileDlg	dlg( TRUE, importExt, (LPCTSTR)sFileName, OFN_ALLOWMULTISELECT, fileMask, this );
	if( dlg.DoModal() == IDOK )
	{
		BeginWaitCursor( );

		// Note: pPos is NOT used as the filename here!!!
		for( pos=dlg.GetStartPosition(); pos != NULL; )
		{		
			pathName = dlg.GetNextPathName( pos );
			
			GetFileTitle( (LPCTSTR)pathName, fileTitle, 256 );
			CHelpers::ExtractFileNameAndExtension( fileTitle, fileName, fileExt );
		
			relativeTargetFilename = dfm_BuildName(m_csCurrentDir, CString(fileName) + newExtension);
			targetFilename = dfm_GetFullFilename(GetFileMgr(), relativeTargetFilename);
			
			// Does the file already exist?
			if( dfm_DoesFileExist(GetFileMgr(), relativeTargetFilename) )
			{
				tempStr.FormatMessage( IDS_TEXTURE_ALREADY_EXISTS, fileName );
				status = MessageBox( tempStr, AfxGetAppName(), MB_YESNOCANCEL );
			
				if( status == IDCANCEL )
					break;
			}

			// Copy the file.
			if( flags == TGA_TO_TEXTURE )
			{
				success = CopyImageToTexture( pathName, targetFilename );
			}
			else if( flags == DTX_TO_TEXTURE )
			{
				success = CopyDTXToTexture( pathName, targetFilename );
			}
			else
			{
				success = CopyFile( pathName, targetFilename, FALSE ) != FALSE;
			}

			if(success) 
			{
				// Update the listbox and select the new texture.
				if( GetProjectBar()->m_pCurTextureSel )
					SelectFileInList( GetProjectBar()->m_pCurTextureSel, FALSE );
				item = AddFileToList(relativeTargetFilename);
				GetProjectBar()->SetCurTextureSel((DFileIdent*)m_TextureList.GetItemData(item));
				SelectFileInList( GetProjectBar()->m_pCurTextureSel, TRUE );
				DoShowThumbnails(GetProjectBar()->m_bShowThumbnails);
			}
		}

		EndWaitCursor( );
		return TRUE;
	}

	return FALSE;
}

// opens the dialog to allow the user to enter data for the normal map
bool CTextureDlg::DoImportNormalMapOperation()
{
	CImportBumpMapDlg Dlg(this);
	Dlg.m_sLuminanceText = "Alpha Channel";

	if(Dlg.DoModal() != IDOK)
	{
		//the user cancelled
		return false;
	}

	//make sure that we can open up the file
	BeginWaitCursor();

	//break the list on the semicolon boundaries and process each file
	CString sFilesLeft = Dlg.m_sImageFile;
	
	while(1)
	{
		CString sCurrFile = sFilesLeft;
		int nSemiColonPos = sFilesLeft.Find(';');

		if(nSemiColonPos != -1)
		{
			sCurrFile = sFilesLeft.Left(nSemiColonPos);
			sFilesLeft = sFilesLeft.Mid(nSemiColonPos + 1);
		}
		else
			sFilesLeft = "";

		//cleanup
		sFilesLeft.TrimLeft();
		sFilesLeft.TrimRight();
		sCurrFile.TrimLeft();
		sCurrFile.TrimRight();

		//see if we are done
		if(sCurrFile.IsEmpty())
		{
			//see if this was just two semicolons in a row, creating an empty file
			if(sFilesLeft.IsEmpty())
			{
				//nope, end of list
				break;
			}			
			continue;
		}

		//determines if the file already existed
		bool bFileExisted = false;

		// build the full path of the output dtx file
		char fileName[MAX_PATH], fileExt[MAX_PATH], fileTitle[MAX_PATH];
		GetFileTitle( (LPCTSTR)sCurrFile, fileTitle, MAX_PATH );
		CHelpers::ExtractFileNameAndExtension( fileTitle, fileName, fileExt );

		CString newExtension( TEXTURE_EXTENSION );
		CString relativeTargetFilename = dfm_BuildName( m_csCurrentDir, CString(fileName) + newExtension );
		CString targetFilename = dfm_GetFullFilename( GetFileMgr(), relativeTargetFilename );

		// check if the file exists already
		if( dfm_DoesFileExist( GetFileMgr(), relativeTargetFilename ) )
		{
			CString msg;
			msg.FormatMessage( IDS_TEXTURE_ALREADY_EXISTS, fileName );
			int status = MessageBox( msg, AfxGetAppName(), MB_YESNO );
			if( status == IDNO )
			{
				continue;
			}

			//the file existed
			bFileExisted = true;
		}

		// load the source tga
		LoadedBitmap bitmap;
		ILTInStream* sourceFile;
		bool success = true;
		CString msg;

		if( sourceFile = OpenInFile( sCurrFile ) )
		{
			if( tga_Create2( sourceFile, &bitmap ) )
			{
				if(!dtx_IsTextureSizeValid( bitmap.m_Width ) || !dtx_IsTextureSizeValid( bitmap.m_Height ))
				{
					// failed due to bad texture dimensions
					msg.FormatMessage( IDS_INVALIDTEXTURESIZE, sCurrFile, bitmap.m_Width, bitmap.m_Height );
					AppMessageBox( msg, MB_OK );
					success = false;
				}
			}
			else
			{
				// failed due to bad tga file
				msg.FormatMessage( IDS_CANTLOADTGA, sCurrFile );
				AppMessageBox( msg, MB_OK );
				success = false;
			}

			sourceFile->Release();
		}
		else
		{
			// failed due to nonexistent file
			msg.FormatMessage( IDS_CANTLOADTGA, sCurrFile );
			AppMessageBox( msg, MB_OK );
			success = false;
		}

		// create the normal map file
		if( success )
		{
			ILTOutStream* pOutStream = OpenOutFile( targetFilename );
			if( pOutStream )
			{
				LTOutConverter* destFile = new LTOutConverter( *pOutStream );
				if( destFile )
				{
					bool bAlpha = (Dlg.m_nLuminanceChannel != CImportBumpMapDlg::NONE);

					SaveNormalMap( &bitmap, destFile, Dlg.m_nHeightChannel, bAlpha, Dlg.m_nLuminanceChannel, Dlg.m_fHeight );
					destFile->Release();
				}
			}
			else
			{
				msg.FormatMessage( IDS_ERRORSAVEDTX, targetFilename );
				AppMessageBox( msg, MB_OK );
			}
		}

		if( success )
		{
			// update the listbox and select the new texture if it didn't exist already
			if(!bFileExisted)
			{
				if( GetProjectBar()->m_pCurTextureSel )
					SelectFileInList( GetProjectBar()->m_pCurTextureSel, FALSE );
				int item = AddFileToList( relativeTargetFilename );
				GetProjectBar()->SetCurTextureSel( (DFileIdent*)m_TextureList.GetItemData( item ) );
				SelectFileInList( GetProjectBar()->m_pCurTextureSel, TRUE );
			}
			
		}
	}

	DoShowThumbnails(GetProjectBar()->m_bShowThumbnails);
	EndWaitCursor();

	return true;
}

// brings up a dialog requesting 6 tga files and a resulting filename for a cube map
bool CTextureDlg::DoImportCubeMapOperation( void )
{
	// can't import if no directory selected
	if( !IsDirectorySelected() )
		return false;

	bool bFileExisted = false;

	CImportCubeMapDlg dlg( this );

	if( dlg.DoModal() == IDOK )
	{
		BeginWaitCursor();

		// build the full path of the output dtx file
		char fileName[MAX_PATH], fileExt[MAX_PATH], fileTitle[MAX_PATH];
		GetFileTitle( (LPCTSTR)dlg.m_OutputName, fileTitle, MAX_PATH );
		CHelpers::ExtractFileNameAndExtension( fileTitle, fileName, fileExt );
		CString newExtension( TEXTURE_EXTENSION );
		CString relativeTargetFilename = dfm_BuildName( m_csCurrentDir, CString(fileName) + newExtension );
		CString targetFilename = dfm_GetFullFilename( GetFileMgr(), relativeTargetFilename );

		// check if the file exists already
		if( dfm_DoesFileExist( GetFileMgr(), relativeTargetFilename ) )
		{
			CString msg;
			msg.FormatMessage( IDS_TEXTURE_ALREADY_EXISTS, fileName );
			int status = MessageBox( msg, AfxGetAppName(), MB_YESNO );
			if( status == IDNO )
			{
				EndWaitCursor();
				return false;
			}
			bFileExisted = true;
		}

		// load the source tga files
		LoadedBitmap* bitmaps = new LoadedBitmap[6];
		ILTInStream* sourceFile;
		bool success = true;
		int mapWidth;
		CString msg;

		for( int i = 0; i < 6; i++ )
		{
			if( sourceFile = OpenInFile( dlg.m_InputName[i] ) )
			{
				if( tga_Create2( sourceFile, &bitmaps[i] ) )
				{
					if( dtx_IsTextureSizeValid( bitmaps[i].m_Width ) && (bitmaps[i].m_Width == bitmaps[i].m_Height) )
					{
						// remember the dimensions of the PosX texture so we can test the rest
						if( i == 0 )
						{
							mapWidth = bitmaps[i].m_Width;
						}
						else if( mapWidth != bitmaps[i].m_Width )
						{
							// failed due to a cube face being a different size
							msg.FormatMessage( IDS_INVALIDTEXTURESIZE, dlg.m_InputName[i], bitmaps[i].m_Width, bitmaps[i].m_Height );
							AppMessageBox( msg, MB_OK );
							success = false;
							break;
						}
					}
					else
					{
						// failed due to bad texture dimensions
						msg.FormatMessage( IDS_INVALIDTEXTURESIZE, dlg.m_InputName[i], bitmaps[i].m_Width, bitmaps[i].m_Height );
						AppMessageBox( msg, MB_OK );
						success = false;
						break;
					}
				}
				else
				{
					// failed due to bad tga file
					msg.FormatMessage( IDS_CANTLOADTGA, dlg.m_InputName[i] );
					AppMessageBox( msg, MB_OK );
					success = false;
					break;
				}

				sourceFile->Release();
			}
			else
			{
				// failed due to nonexistent file
				msg.FormatMessage( IDS_CANTLOADTGA, dlg.m_InputName[i] );
				AppMessageBox( msg, MB_OK );
				success = false;
				break;
			}
		}

		// create the cube map file
		if( success )
		{
			ILTOutStream* pOutStream = OpenOutFile( targetFilename );
			if( pOutStream )
			{
				LTOutConverter* destFile = new LTOutConverter( *pOutStream );
				if( destFile )
				{
					SaveCubeMap( bitmaps, destFile );
					destFile->Release();
				}
			}
			else
			{
				msg.FormatMessage( IDS_ERRORSAVEDTX, targetFilename );
				AppMessageBox( msg, MB_OK );
			}
		}

		delete [] bitmaps;

		if( success )
		{
			// update the listbox and select the new texture if it didn't already exist
			if(!bFileExisted)
			{
				if( GetProjectBar()->m_pCurTextureSel )
					SelectFileInList( GetProjectBar()->m_pCurTextureSel, FALSE );
				int item = AddFileToList( relativeTargetFilename );
				GetProjectBar()->SetCurTextureSel( (DFileIdent*)m_TextureList.GetItemData( item ) );
				SelectFileInList( GetProjectBar()->m_pCurTextureSel, TRUE );
			}
			DoShowThumbnails(GetProjectBar()->m_bShowThumbnails);
		}

		EndWaitCursor();
		return true;
	}

	return false;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CTextureDlg::DoRenameTexture
//
//	PURPOSE:	Brings up the rename resource dialog with this the currently
//				selected texture filled in the dialog
//
// ----------------------------------------------------------------------- //

void CTextureDlg::DoRenameTexture( )
{
	int iItem = -1;
	while((iItem = m_TextureList.GetNextItem(iItem, LVNI_ALL|LVNI_SELECTED)) != -1)
	{
		DFileIdent *pItemData = (DFileIdent *)m_TextureList.GetItemData(iItem);
		GetRenameResourceDlg()->AddNewFile(pItemData->m_Filename);
	}

	GetRenameResourceDlg()->UpdateIcons();
	GetRenameResourceDlg()->ShowWindow(SW_SHOW);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CTextureDlg::DoMakeTextureWritable
//
//	PURPOSE:	Makes the currently selected textures writable
//
// ----------------------------------------------------------------------- //

BOOL CTextureDlg::DoMakeTextureWritable( )
{
	int iItem = -1;
	while((iItem = m_TextureList.GetNextItem(iItem, LVNI_ALL|LVNI_SELECTED)) != -1)
	{
		DFileIdent *pItemData = (DFileIdent *)m_TextureList.GetItemData(iItem);

		CString sFilename = dfm_GetFullFilename(GetFileMgr(), pItemData->m_Filename);

		CFileStatus Status;
		if(CFile::GetStatus(sFilename, Status))
		{
			if(Status.m_attribute & CFile::readOnly)
			{
				//ok, make the file writable
				Status.m_attribute &= ~CFile::readOnly;
				CFile::SetStatus(sFilename, Status);
			}
		}
	}

	return TRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CTextureDlg::DoExportPcxOperation
//
//	PURPOSE:
//
// ----------------------------------------------------------------------- //

BOOL CTextureDlg::DoExportPcxOperation( )
{

	CString pcxExt, fileMask, pcxFilename, pcxName, str;
	char dtxName[_MAX_FNAME], dtxTitle[_MAX_FNAME], dtxExt[_MAX_EXT];
	CString dtxFilename;
	DFileIdent *pRez;
	CMoArray<DFileIdent*> files;
	int iItem;
	DWORD i;

	
	if(!GetProjectBar()->IsProjectOpen())
		return FALSE;

	iItem = -1;
	while((iItem = m_TextureList.GetNextItem(iItem, LVNI_ALL|LVNI_SELECTED)) != -1)
	{
		files.Append((DFileIdent*)m_TextureList.GetItemData(iItem));
	}

	pcxExt.LoadString( IDS_TGA_EXTENSION );
	fileMask.LoadString( IDS_TGA_FILEMASK );

	if(files > 1)
	{
		if(AppMessageBox(IDS_MULTIPLETEXTURESSELECTED, MB_YESNO) == IDNO)
			return FALSE;

		BeginWaitCursor( );
		
		for(i=0; i < files; i++)
		{
			dtxFilename = dfm_GetFullFilename(GetFileMgr(), files[i]->m_Filename);
			if(dtxFilename.GetLength() > 4)
			{
				pcxFilename = dtxFilename.Left(dtxFilename.GetLength()-4) + pcxExt;

				ILTOutStream *pOutFile = OpenOutFile(pcxFilename);
				if(!pOutFile)
				{
					str.FormatMessage( IDS_ERRORSAVEPCX, pcxFilename );
					AppMessageBox( str, MB_OK );
					continue;
				}

				ILTInStream *pStream = OpenInFile(dtxFilename);
				if(!pStream)
				{
					pOutFile->Release();
					str.LoadString( IDS_ERR_OPENFILE );
					AppMessageBox( str, MB_OK );
					continue;
				}

				if(!SaveTextureAsTga(*pStream, *pOutFile))
				{
					LTSafeRelease(pStream);
					LTSafeRelease(pOutFile);
					EndWaitCursor( );
					str.FormatMessage( IDS_ERRORSAVEPCX, pcxFilename );
					AppMessageBox( str, MB_OK );
					continue;
				}

				LTSafeRelease(pStream);
				LTSafeRelease(pOutFile);
			}
		}

		EndWaitCursor( );
		return TRUE;
	}
	else
	{
		pRez = GetProjectBar()->m_pCurTextureSel;
		if(!pRez)
			return FALSE;

		dtxFilename = dfm_GetFullFilename(GetFileMgr(), pRez->m_Filename);

		GetFileTitle( (LPCTSTR)dtxFilename, dtxTitle, _MAX_PATH );
		CHelpers::ExtractFileNameAndExtension( dtxTitle, dtxName, dtxExt );

		pcxFilename = dfm_BuildName(m_csCurrentDir, CString(dtxName) + pcxExt);
		pcxName = dtxName + pcxExt;
		CHelperFileDlg dlgSave( FALSE, pcxExt, LPCTSTR( pcxName ), OFN_OVERWRITEPROMPT, fileMask, this );
		dlgSave.m_ofn.lpstrInitialDir = GetCurDirPath( );
		if( dlgSave.DoModal( ) == IDOK )
		{
			pcxFilename = dlgSave.GetPathName( );
		}
		else
		{
			return FALSE;
		}

		ILTOutStream *pOutFile = OpenOutFile(pcxFilename);
		if(!pOutFile)
		{
			str.FormatMessage( IDS_ERRORSAVEPCX, pcxFilename );
			AppMessageBox( str, MB_OK );
			return FALSE;
		}

		ILTInStream *pStream = OpenInFile(dtxFilename);
		if(!pStream)
		{
			LTSafeRelease(pOutFile);
			str.LoadString( IDS_ERR_OPENFILE );
			AppMessageBox( str, MB_OK );
			return FALSE;
		}

		BeginWaitCursor( );

		if(!SaveTextureAsTga(*pStream, *pOutFile))
		{
			LTSafeRelease(pStream);
			LTSafeRelease(pOutFile);
			EndWaitCursor( );
			str.FormatMessage( IDS_ERRORSAVEPCX, pcxFilename );
			AppMessageBox( str, MB_OK );
			return FALSE;
		}

		LTSafeRelease(pStream);
		LTSafeRelease(pOutFile);
		EndWaitCursor( );
		return TRUE;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CTextureDlg::DoTextureProperties
//
//	PURPOSE:
//
// ----------------------------------------------------------------------- //

BOOL CTextureDlg::DoTextureProperties( )
{
	if(!GetProjectBar()->IsProjectOpen())
		return FALSE;

	CMoArray<DFileIdent*> selections;

	// Get the selections into an array.
	int nIndex = -1;
	while((nIndex = m_TextureList.GetNextItem(nIndex, LVNI_SELECTED)) != -1)
	{
		DFileIdent *pRez = (DFileIdent*)m_TextureList.GetItemData(nIndex);
		if(pRez)
			selections.Append(pRez);
	}

	return DoTextureProperties( selections );
}


BOOL CTextureDlg::DoTextureProperties( CMoArray<DFileIdent*>& selections )
{
	CString fullName, str;
	CTextureProp dlgProp;

	if(!GetProjectBar()->IsProjectOpen())
		return FALSE;

	if(selections.GetSize() == 0)
		return FALSE;

	// The dialog displays the first texture.
	BeginWaitCursor();
		fullName = dfm_GetFullFilename(GetFileMgr(), selections[0]->m_Filename);
		dlgProp.m_sFileName = fullName;
	EndWaitCursor( );

	DO_DIALOG_AGAIN:;

	if((dlgProp.DoModal() == IDOK) && dlgProp.m_ChangeFlags)
	{
		for(uint32 i=0; i < selections.GetSize(); i++)
		{
			fullName = dfm_GetFullFilename(GetFileMgr(), selections[i]->m_Filename);

			if(!CSourceControlMgr::GetSingleton().EditFile(fullName, false))
			{
				str.FormatMessage(IDS_ERRORSAVEDTX, fullName);
				AppMessageBox(str, MB_OK);
				if(selections.GetSize() == 1)
					goto DO_DIALOG_AGAIN;
				else
					continue;
			}

			ILTInStream* pInFile = OpenInFile(fullName);
			if(!pInFile)
			{
				str.FormatMessage(IDS_ERRORLOADINGDTX, fullName);
				AppMessageBox(str, MB_OK);
				continue;
			}

			CTextureData Texture;
			if(!LoadDDS(*pInFile, Texture))
			{
				pInFile->Release();
				str.FormatMessage(IDS_ERRORLOADINGDTX, fullName);
				AppMessageBox(str, MB_OK);
				continue;
			}
			pInFile->Release();

			if(dlgProp.m_ChangeFlags & TPROP_DATAFORMAT)
			{
				ConvertTexture(Texture, dlgProp.m_Format);
			}

			// Save it out.
			ILTOutStream* pOutFile = OpenOutFile(fullName);
			if(!pOutFile)
			{
				str.FormatMessage(IDS_ERRORSAVEDTX, fullName);
				AppMessageBox(str, MB_OK);
				if(selections.GetSize() == 1)
					goto DO_DIALOG_AGAIN;
				else
					continue;
			}

			LTOutConverter* pConverter = new LTOutConverter(*pOutFile);
			if(!pConverter)
			{
				str.FormatMessage(IDS_ERRORSAVEDTX, fullName);
				AppMessageBox(str, MB_OK);
				if(selections.GetSize() == 1)
					goto DO_DIALOG_AGAIN;
				else
					continue;
			}

			if(!SaveDDS(Texture, *pConverter))
			{
				pConverter->Release();
				str.FormatMessage(IDS_ERRORSAVEDTX, fullName);
				AppMessageBox(str, MB_OK);
				if(selections.GetSize() == 1)
					goto DO_DIALOG_AGAIN;
				else
					continue;
			}

			pConverter->Release();
		}
	}

	return TRUE;
}


// ----------------------------------------------------------------------- //
//	ROUTINE:	CTextureDlg::CopyImageToTexture
//	PURPOSE:	Creates a texture from an image file
// ----------------------------------------------------------------------- //

bool CTextureDlg::CopyImageToTexture( const char *pImageFilename, const char *pTextureFilename )
{
	LoadedBitmap bitmap;
	CString str;
	bool rval = false;

	ILTInStream* pInFile = OpenInFile(pImageFilename);
	if( pInFile )
	{
		if( tga_Create2(pInFile, &bitmap) )
		{
			if( dtx_IsTextureSizeValid(bitmap.m_Width) && dtx_IsTextureSizeValid(bitmap.m_Height) )
			{
				ILTOutStream* pStream = OpenOutFile(pTextureFilename);
				if(pStream)
				{
					LTOutConverter* pConverter = new LTOutConverter(*pStream);
					if(pConverter)
					{
						SavePcxAsTexture(&bitmap, pConverter);
						LTSafeRelease(pStream);
						rval = true;
					}
				}
			}
			else
			{
				str.FormatMessage( IDS_INVALIDTEXTURESIZE, pImageFilename, bitmap.m_Width, bitmap.m_Height );
				AppMessageBox( str, MB_OK );
			}
		}
		else
		{
			str.FormatMessage( IDS_CANTLOADTGA, pImageFilename );
			AppMessageBox( str, MB_OK );
		}
	
		pInFile->Release();
	}

	return rval;
}


// ----------------------------------------------------------------------- //
//	ROUTINE:	CTextureDlg::CopyDTXToTexture
//	PURPOSE:	Creates a texture from a texture file of the older games
// ----------------------------------------------------------------------- //

bool CTextureDlg::CopyDTXToTexture( const char *pDTXFilename, const char *pTextureFilename )
{
	ILTInStream* pInFile = OpenInFile(pDTXFilename);
	if(!pInFile)
		return false;

	TextureData* pDTX;
	if(dtx_Create(pInFile, &pDTX, TRUE) != LT_OK)
	{
		pInFile->Release();
		return false;
	}
	pInFile->Release();

	// Determine the format
	CTexPixelFormat Format;
	switch(pDTX->m_Header.GetBPPIdent())
	{
	case BPP_16:
		Format = CTexPixelFormat::RGB565();
		break;
	case BPP_32:
		Format = CTexPixelFormat::ARGB8888();
		break;
	case BPP_S3TC_DXT1:
		Format = CTexPixelFormat::DXT1();
		break;
	case BPP_S3TC_DXT3:
		Format = CTexPixelFormat::DXT3();
		break;
	case BPP_S3TC_DXT5:
		Format = CTexPixelFormat::DXT5();
		break;
	default:
		dtx_Destroy(pDTX);
		return false;
	}

	uint32 nNumMipMaps = pDTX->m_Header.m_nMipmaps;
	if(nNumMipMaps == 0)
	{
		dtx_Destroy(pDTX);
		return false;
	}

	CTextureData Texture;
	if(!Texture.Create2D(Format, pDTX->m_Mips[0].m_Width, pDTX->m_Mips[0].m_Height, nNumMipMaps))
	{
		dtx_Destroy(pDTX);
		return false;
	}

	for(uint32 nMipMap = 0; nMipMap < nNumMipMaps; nMipMap++)
	{
		uint32 nWidth, nHeight, nPitch;
		void* pData;
		if(!Texture.LockSurface(0, nMipMap, nWidth, nHeight, nPitch, pData))
		{
			dtx_Destroy(pDTX);
			return false;
		}

		const TextureMipData& Mip = pDTX->m_Mips[nMipMap];
		if((Mip.m_Width != nWidth) || (Mip.m_Height != nHeight))
		{
			dtx_Destroy(pDTX);
			return false;
		}

		ConvertPixels(nWidth, nHeight, Format, Mip.m_Data, Mip.m_Pitch, Format, pData, nPitch);
		Texture.UnlockSurface(0, nMipMap);
	}

	dtx_Destroy(pDTX);
	pDTX = NULL;

	ILTOutStream* pOutFile = OpenOutFile(pTextureFilename);
	if(!pOutFile)
		return false;

	// Note: the test is the wrong way round, the program never gets to write the file.
	ILTOutConverter* pConverter = new LTOutConverter(*pOutFile);
	if(pConverter)
	{
		LTSafeRelease(pOutFile);
		return false;
	}

	bool bResult = SaveDDS(Texture, *pConverter);
	LTSafeRelease(pConverter);
	return bResult;
}


//----------------------------
// DoBatchReload stuff
//----------------------------

// dialog options for DoBatchReload
struct BatchReloadOptions
{
	bool adjustMappings;		// should we adjust mappings in all the worlds in the project
	bool noCompression;			// should new textures be compressed the same as the originals
	char basePath[_MAX_PATH];	// base path for the new texture tree
	int resourceBaseLen;		// length of the base path of the resources directory

	BatchReloadOptions()
	{
		adjustMappings = true;
		noCompression = false;
		basePath[0] = 0;
		resourceBaseLen = 0;
	}
};

// process options from the dialog box for DoBatchReload
void BatchReloadDialogAccepted( HWND hWnd, BatchReloadOptions* options )
{
	options->adjustMappings = SendDlgItemMessage( hWnd, IDC_ADJUSTMAPPINGS, BM_GETSTATE, 0, 0 ) > 0;
	options->noCompression = SendDlgItemMessage( hWnd, IDC_NOCOMPRESSION, BM_GETSTATE, 0, 0 ) > 0;
	GetWindowText( GetDlgItem( hWnd, IDC_BASEPATH ), options->basePath, _MAX_PATH );
	int basePathLen = strlen( options->basePath );

	// make sure path ends in a backslash
	if( basePathLen && options->basePath[basePathLen-1] != '\\' )
	{
		options->basePath[basePathLen] = '\\';
		options->basePath[basePathLen+1] = 0;
		basePathLen++;
	}

	// make path lowercase
	for( int i = 0; i < basePathLen; i++ )
	{
		if( isupper( options->basePath[i] ) )
			options->basePath[i] = tolower( options->basePath[i] );
	}
}

void CTextureDlg::OnDestroy() 
{
	SaveLayout();
	CMRCSizeDialogBar::OnDestroy();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CTextureDlg::FindTexture
//
//	PURPOSE:	Finds a texture in the tree & selects it
//
// ----------------------------------------------------------------------- //

BOOL CTextureDlg::FindTexture(DFileIdent *pTexture, BOOL bRecurse, HTREEITEM hBaseTree)
{
	if (!pTexture || !pTexture->m_Filename)
		return FALSE;

	// Handle the entry point
	if (!hBaseTree)
	{
		// Try to find it the fast way...
		if (FastFindTexture(pTexture))
			return TRUE;
		if (!bRecurse)
			return FALSE;
		// Otherwise, use the root item and try to find it by recursing through the directories
		hBaseTree = m_TextureTree.GetRootItem();
	}

	// Check the list at this level
	DDirIdent *pIdent = (DDirIdent*)m_TextureTree.GetItemData(hBaseTree);
	if(pIdent)
	{
		m_csCurrentDir = pIdent->m_Filename;
		m_hCurrentItem = hBaseTree;

		// Note : I hate visibly populating the list like this, but it's the only clean way to get
		//		  the list of files at this level that I'm aware of
		PopulateList();
		
		int iListIndex = FindFileInList(pTexture);
		if (iListIndex >= 0)
		{
			// If we found it, select this item
			m_TextureTree.Select(hBaseTree, TVGN_CARET);
			ChangeSelection(iListIndex);
			// And return that we found it
			return TRUE;
		}
	}

	// Check the first child
	HTREEITEM hChild = m_TextureTree.GetChildItem(hBaseTree);
	if (hChild)
	{
		if (FindTexture(pTexture, bRecurse, hChild))
			return TRUE;
	}

	// Check the first sibling
	hBaseTree = m_TextureTree.GetNextSiblingItem(hBaseTree);
	if (hBaseTree)
	{
		if (FindTexture(pTexture, bRecurse, hBaseTree))
			return TRUE;
	}

	// It wasn't in this branch, so return false
	return FALSE;
}

BOOL CTextureDlg::FastFindTexture(DFileIdent *pTexture)
{
	if (!pTexture || !pTexture->m_Filename)
		return FALSE;

	// Make a copy of the name
	CString csName(pTexture->m_Filename);
	// Find the last slash
	int iFinger = csName.ReverseFind('\\');
	if (iFinger < 0)
		return FALSE;

	// Cut off the string at the last slash
	csName = csName.Left(iFinger);

	// Structure for searching the tree
	char cBuffer[256];
	TVITEM sTreeItem;
	memset(&sTreeItem, 0, sizeof(sTreeItem));
	sTreeItem.pszText = cBuffer;
	sTreeItem.cchTextMax = 256;
	sTreeItem.mask = TVIF_TEXT | TVIF_HANDLE;

	// Find the path in the tree
	HTREEITEM hTreeFinger = m_TextureTree.GetRootItem();
	while ((hTreeFinger) && (!csName.IsEmpty()))
	{
		CString csNodeName;

		iFinger = csName.Find('\\');
		// Strip off leading slashes..
		if (!iFinger)
		{
			csName.Delete(0);
			continue;
		}
		// Handle a mid-level node
		else if (iFinger > 0)
		{
			csNodeName = csName.Left(iFinger);
			csName.Delete(0, iFinger + 1);
		}
		// handle the final node
		else
		{
			csNodeName = csName;
			csName.Empty();
		}
		// Find the node at this level of the tree
		while (hTreeFinger) 
		{
			sTreeItem.hItem = hTreeFinger;
			m_TextureTree.GetItem(&sTreeItem);
			// If we found a tree item with the right name, go back through the main loop
			if (!stricmp(cBuffer, (LPCTSTR)csNodeName))
				break;
			// Move to the next sibling
			hTreeFinger = m_TextureTree.GetNextSiblingItem(hTreeFinger);
		}
		// Go down a level if we found a match for this name
		if ((hTreeFinger) && (!csName.IsEmpty()))
			hTreeFinger = m_TextureTree.GetChildItem(hTreeFinger);
	}

	// If we found the folder, try to find it in that directory..
	if (hTreeFinger)
		return FindTexture(pTexture, FALSE, hTreeFinger);

	// Otherwise, it wasn't found...
	return FALSE;
}

// Function to distribute an expansion action to a tree item's children because MFC is too lame
//		to provide this functionality on its own.
static void ExpandTreeChildren(CTreeCtrl &cTree, HTREEITEM hItem, UINT action)
{
	HTREEITEM hFinger = cTree.GetChildItem(hItem);
	while (hFinger)
	{
		// If this node has children, recurse into them..
		if (cTree.GetChildItem(hFinger))
			ExpandTreeChildren(cTree, hFinger, action);
		// Move to the next sibling
		hFinger = cTree.GetNextSiblingItem(hFinger);
	}
	// Visit this node
	if (cTree.GetChildItem(hItem))
		cTree.Expand(hItem, action);
}

void CTextureDlg::OnItemexpandingBaserezTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;

	if (pNMTreeView->action == TVE_COLLAPSE)
		ExpandTreeChildren(m_TextureTree, pNMTreeView->itemNew.hItem, TVE_COLLAPSE);
	
	*pResult = 0;
}

void CTextureDlg::OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	NM_TREEVIEW* pTreeView = (NM_TREEVIEW*)pNMHDR;
	switch(pTreeView->action)
	{
	case TVE_COLLAPSE:
		m_TextureTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 0, 0, 0, 0, 0);
		break;
	case TVE_EXPAND:
		m_TextureTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 1, 1, 0, 0, 0);
		break;
	}
}

//this must be overridden by a derived class to render the icon for the appropriate
//list item
bool CTextureDlg::RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem)
{
	CTexture* pTexture = dib_GetDibTexture((DFileIdent*)m_TextureList.GetItemData(nItem));
	if(!pTexture)
		return false;

	CDib* pDib = pTexture->m_pDib;

	// Keep the proportions of the texture
	float fWidth = (float)pDib->GetWidth();
	float fHeight = (float)pDib->GetHeight();
	float fAspect = fWidth / fHeight;

	uint32 nWidth = nImgSize;
	uint32 nHeight = nImgSize;
	if(fAspect < 1.0f)
		nWidth = (uint32)((float)nImgSize * fAspect);
	else if(fAspect > 1.0f)
		nHeight = (uint32)((float)nImgSize * (1.0f / fAspect));

	pDib->Blt(BlitTo, nXOff + (nImgSize - nWidth) / 2, (nImgSize - nHeight) / 2, nWidth, nHeight);
	return true;
}

//shows the selected texture
void CTextureDlg::UpdatePreview()
{
	if(!GetProjectBar()->IsProjectOpen())
		return;

	DFileIdent* pIdent = GetProjectBar()->m_pCurTextureSel;
	if(!pIdent)
		return;

	CTexture* pTexture = dib_GetDibTexture(pIdent);
	if(!pTexture)
		return;

	char szTitle[MAX_PATH];
	CHelpers::ExtractNames(pIdent->m_Filename, NULL, NULL, szTitle, NULL);
	m_TexturePreview.SetCaption(szTitle);
	m_TexturePreview.SetBitmap(pTexture->m_pDib->GetBitmap());
}

void CTextureDlg::SaveLayout()
{
	m_Layout.SaveSplitterState(AfxGetApp(), "ProjectBars\\Textures", "Splitters");
}

void CTextureDlg::LoadLayout()
{
	m_Layout.LoadSplitterState(AfxGetApp(), "ProjectBars\\Textures", "Splitters");
	RepositionControls();
}
