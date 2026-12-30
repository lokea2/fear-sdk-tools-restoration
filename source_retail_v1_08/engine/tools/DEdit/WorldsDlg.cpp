//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// WorldsDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "worldsdlg.h"
#include "editprojectmgr.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "projectbar.h"
#include "ltamgr.h"
#include "resourceextensions.h"
#include "worldfilelist.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


/////////////////////////////////////////////////////////////////////////////
// CWorldsDlg dialog


CWorldsDlg::CWorldsDlg() : m_WorldPreview(0)
{
	CString sExtensions;
	sExtensions.Format("%s;%s", RESEXT_WORLD_UNCOMPRESSED, RESEXT_WORLD_COMPRESSED);
	m_hCurrentItem = NULL;
	InitBaseRezDlg(sExtensions, &m_WorldTree, &m_WorldList, RESTYPE_WORLD);
}

CWorldsDlg::~CWorldsDlg()
{
}

void CWorldsDlg::DoDataExchange(CDataExchange* pDX)
{
	//{{AFX_DATA_MAP(CWorldsDlg)
	DDX_Control(pDX, IDC_BASEREZ_TREE, m_WorldTree);
	DDX_Control(pDX, IDC_BASEREZ_LIST, m_WorldList);
	DDX_Control(pDX, IDC_WORLD_PREVIEW, m_WorldPreview);
	DDX_Control(pDX, IDC_WORLD_DESCRIPTION, m_WorldDescription);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CWorldsDlg, CBasePreviewDlg)
	//{{AFX_MSG_MAP(CWorldsDlg)
	ON_NOTIFY(TVN_SELCHANGED, IDC_BASEREZ_TREE, OnSelchangedDirectory)
	ON_NOTIFY(NM_DBLCLK, IDC_BASEREZ_LIST, OnDblclkWorldsList)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_BASEREZ_LIST, OnWorldSelectionChanged)
	ON_WM_CONTEXTMENU()	
	ON_COMMAND(ID_WORLD_OPEN, OnWorldListOpen)
	ON_COMMAND(ID_FILE_NEWWORLD, OnFileNewWorld)
	ON_COMMAND(ID_WORLD_DELETE, OnWorldDelete)
	ON_COMMAND(ID_WORLD_COMPRESS, OnWorldCompress)
	ON_COMMAND(ID_WORLD_DECOMPRESS, OnWorldDecompress)
	ON_COMMAND(ID_WORLDLIST_RUN, OnWorldRun)
	ON_COMMAND(ID_WORLDLIST_VIEW, OnWorldView)
	ON_COMMAND(ID_EDIT_WORLD_DESCRIPTION, OnEditWorldDescription)
	ON_NOTIFY(TVN_ITEMEXPANDED, IDC_BASEREZ_TREE, OnItemexpandedDirectory)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CWorldsDlg message handlers

BOOL CWorldsDlg::OnInitDialogBar()
{
	CBaseRezDlg::OnInitDialogBar();
	InitPreviewDlg(&m_WorldList, &m_WorldTree, &m_WorldPreview, &m_WorldDescription,
		IDI_WORLDS_TAB_ICON);

	CRect rect;
	m_WorldList.GetClientRect(&rect);
	m_WorldList.DeleteAllItems();
	while(m_WorldList.DeleteColumn(0))
	{
	}

	m_WorldList.InsertColumn(0, "Name", LVCFMT_LEFT, (rect.Width() - 35) / 3, -1);
	m_WorldList.InsertColumn(1, "Size", LVCFMT_RIGHT, (rect.Width() - 35) / 3, -1);
	m_WorldList.InsertColumn(2, "Modified", LVCFMT_LEFT, (rect.Width() - 35) / 3, -1);
	m_WorldPreview.EnableFlags(CPreviewCtrl::PREVIEW_BUFFERED);
	LoadLayout();
	return TRUE;
}










void CWorldsDlg::OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here
//	LPPOINT lpPoint=new POINT;
//	UINT* pnFlags=new UINT;
	DDirIdent *pIdent;
//	GetCursorPos(lpPoint);
//	m_WorldTree.ScreenToClient(lpPoint);
//	HTREEITEM hItem=m_WorldTree.HitTest(*lpPoint,pnFlags);
	HTREEITEM hItem=pNMTreeView->itemNew.hItem;
	if(hItem)
	{
		pIdent = (DDirIdent*)m_pTree->GetItemData(hItem);
		if(pIdent)
		{
			m_csCurrentDir = pIdent->m_Filename;
			m_hCurrentItem = hItem;
			PopulateList();
		}
	}
	//cleanup
//	delete lpPoint;
//	delete pnFlags;
	*pResult = 0;
}
bool CWorldsDlg::GetWorldFileNames(int nItem, CString& sFullName, CString& sWorldName)
{
	if(nItem == -1)
		return false;

	DFileIdent* pIdent = (DFileIdent*)m_WorldList.GetItemData(nItem);
	if(!pIdent)
		return false;
	sFullName = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
	sWorldName = m_WorldList.GetItemText(nItem, 0);
	return true;
}
void CWorldsDlg::OnDblclkWorldsList(NMHDR* pNMHDR, LRESULT* pResult)
{
	CString sFullName;
	CString sWorldName;
	POSITION Pos = m_WorldList.GetFirstSelectedItemPosition();
	if(Pos)
	{
		int nItem = m_WorldList.GetNextSelectedItem(Pos);
		if(GetWorldFileNames(nItem, sFullName, sWorldName))
		{
			if(GetProjectBar()->OpenRegionDoc(sFullName))
				theApp.GetRecentMenuMgr().AddFile(sFullName);
		}
	}
}
void CWorldsDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
	CMenu menu;
	if(!GetProjectBar()->IsProjectOpen())
		return;
	CWnd* pWndPopupOwner = AfxGetMainWnd();
	CMenu* pPopup;
	if(pWnd->m_hWnd == m_WorldTree.m_hWnd)
	{
		VERIFY(menu.LoadMenu(CG_IDR_POPUP_WORLDTREE));
		pPopup = menu.GetSubMenu(0);
	}
	else if(pWnd->m_hWnd == m_WorldList.m_hWnd)
	{
		if(!IsDirectorySelected())
			return;











		CPoint ClientPoint(point);
		m_WorldList.ScreenToClient(&ClientPoint);
		int nItem = m_WorldList.HitTest(ClientPoint);
		if(nItem == -1)
		{
			VERIFY(menu.LoadMenu(CG_IDR_POPUP_WORLDLIST_NOITEM));
			pPopup = menu.GetSubMenu(0);

			ASSERT(pPopup != NULL);
		}
		else
		{

			VERIFY(menu.LoadMenu(CG_IDR_POPUP_WORLDLIST));
			DFileIdent* pIdent = (DFileIdent*)m_WorldList.GetItemData(nItem);
			if(CLTAUtil::IsFileCompressed(pIdent->m_Filename))
				menu.RemoveMenu(ID_WORLD_COMPRESS, MF_BYCOMMAND);
			else
				menu.RemoveMenu(ID_WORLD_DECOMPRESS, MF_BYCOMMAND);











			CPoint ClientPoint(point);
			m_WorldList.ScreenToClient(&ClientPoint);
			pPopup = menu.GetSubMenu(0);
			ASSERT(pPopup != NULL);






			int nItem = m_WorldList.HitTest(ClientPoint);
			if(nItem != -1 && m_WorldList.GetSelectedCount() == 1)
			{
				DFileIdent* pIdent = (DFileIdent*)m_WorldList.GetItemData(nItem);
				if(pIdent)
					AppendSourceControlMenu(menu.GetSubMenu(0), pIdent);
			}
		}
	}
	else
		return;

	pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, pWndPopupOwner);
}

void CWorldsDlg::OnWorldListOpen()
{
	OnDblclkWorldsList(NULL,NULL);
	return;
}
//gets the filename of the currently selected list item
CString CWorldsDlg::GetSelectedItemFileName()
{
	//the final name
	CString rv;
	int nSelected = m_WorldList.GetSelectionMark();
	//see if anything is selected
	if(nSelected == -1)
	{
		//this should not be
		ASSERT(false);
		return rv;
	}

	//now we get the file identifier from the selected item
	DFileIdent *pIdent = (DFileIdent*)m_WorldList.GetItemData(nSelected);

	if(pIdent == NULL)
	{
		//this means that the data was not properly associated with the list item
		ASSERT(false);
		return rv;
	}
	//get the final name
	rv = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
	//success
	return rv;
}
//determines if the specified file exists
//determines if the designated file exists
static BOOL DoesFileExist(const char* pszFileName)
{
	CFile InFile;
	if(InFile.Open(pszFileName, CFile::modeRead) == TRUE)
	{
		InFile.Close();
		return TRUE;
	}
	return FALSE;
}
// Replace the current file extension with the requested world extension.
static CString ConvertExtension(const CString& sInFileName, const char* pszOutExt)
{
	char szFilename[MAX_PATH + 1];
	LTStrCpy(szFilename, sInFileName, LTARRAYSIZE(szFilename));
	CResExtUtil::SetFileExtension(szFilename, LTARRAYSIZE(szFilename), pszOutExt);
	return szFilename;
}
void CWorldsDlg::OnWorldCompress()
{
	//first off, we need to get the filename of the selected item
	CString sInFileName = GetSelectedItemFileName();
	//make sure it is compressed
	if(CLTAUtil::IsFileCompressed(sInFileName) == true)
	{
		//this shouldn't ever happen. The wrong menu item managed to come up












		ASSERT(false);
		return;
	}
	//make sure that the region we are compressing is not open for editing
	for(uint32 nCurrRegion = 0; nCurrRegion < GetProjectBar()->m_RegionDocs.GetSize(); nCurrRegion++)
	{
		if(sInFileName.CompareNoCase(GetProjectBar()->m_RegionDocs[nCurrRegion]->m_FileName) == 0)
		{
			//they are trying to compress a file that is open, we can't allow this, otherwise
			//when they save, it will save to the wrong filename. Another approach
			//would be to update the region's filename, but I don't think I'll have enough
			//time to thoroughly test this to my satisfaction, so I'll go with the error
			MessageBox(	sInFileName + " is currently open for editing.\nYou must close this file before you compress it",
						"Cannot Compress Open File", MB_ICONEXCLAMATION | MB_OK);
			return;
		}
	}
	CString sOutFileName = ConvertExtension(sInFileName, RESEXT_WORLD_COMPRESSED);
	//see if the file already exists
	if(DoesFileExist(sOutFileName) == TRUE)
	{
		//prompt the user with an overwrite prompt
		if(MessageBox("The file " + sOutFileName + " already exists.\nWould you like to overwrite this file?",
					"File already exists", MB_ICONQUESTION | MB_YESNO) == IDNO)
		{
			//the user didn't want to overwrite the file
			return;
		}
	}
	//now we open up the input file, and compress it
	BeginWaitCursor();
	CLTAFile InFile(sInFileName, true, false);
	//make sure the files opened okay
	if(InFile.IsValid() == false)
	{
		MessageBox(	"Unable to open " + sInFileName + " for reading\nCompression not performed", 
					"Error", MB_ICONEXCLAMATION | MB_OK);
		return;
	}
	CLTAFile OutFile(sOutFileName, false, true);
	//make sure the files opened okay
	if(OutFile.IsValid() == false)
	{
		MessageBox(	"Unable to open " + sOutFileName + " for writing\nCompression not performed", 
					"Error", MB_ICONEXCLAMATION | MB_OK);
		return;
	}
	//now we just compress
	uint8 nByte;
	while(InFile.ReadByte(nByte))
	{
		if(OutFile.WriteByte(nByte) == false)
		{
			MessageBox(	"Error while saving to " + sOutFileName + "\nCompression not performed",
						"Error", MB_ICONEXCLAMATION | MB_OK);
			return;
		}
	}
	//close out the files
	InFile.Close();
	OutFile.Close();
	//now we need to delete the input file
	// Delete the world
	if (!DeleteFile(sInFileName))
	{
		MessageBox("Error deleting world" + sInFileName, "Error", MB_OK | MB_ICONEXCLAMATION);
		return;
	}
	// Refresh the display list
	PopulateList();
	EndWaitCursor();
}
void CWorldsDlg::OnWorldDecompress()
{
	//first off, we need to get the filename of the selected item
	CString sInFileName = GetSelectedItemFileName();
	//make sure it is compressed
	if(CLTAUtil::IsFileCompressed(sInFileName) == false)
	{
		//this shouldn't ever happen. The wrong menu item managed to come up













		ASSERT(false);
		return;
	}

	//make sure that the region we are compressing is not open for editing
	for(uint32 nCurrRegion = 0; nCurrRegion < GetProjectBar()->m_RegionDocs.GetSize(); nCurrRegion++)
	{
		if(sInFileName.CompareNoCase(GetProjectBar()->m_RegionDocs[nCurrRegion]->m_FileName) == 0)
		{
			//they are trying to compress a file that is open, we can't allow this, otherwise
			//when they save, it will save to the wrong filename. Another approach
			//would be to update the region's filename, but I don't think I'll have enough
			//time to thoroughly test this to my satisfaction, so I'll go with the error
			MessageBox(	sInFileName + " is currently open for editing.\nYou must close this file before you decompress it",
						"Cannot Decompress Open File", MB_ICONEXCLAMATION | MB_OK);
			return;
		}
	}



	CString sOutFileName = ConvertExtension(sInFileName, RESEXT_WORLD_UNCOMPRESSED);

	//see if the file already exists
	if(DoesFileExist(sOutFileName) == TRUE)
	{
		//prompt the user with an overwrite prompt
		if(MessageBox("The file " + sOutFileName + " already exists.\nWould you like to overwrite this file?",
					"File already exists", MB_ICONQUESTION | MB_YESNO) == IDNO)
		{
			//the user didn't want to overwrite the file
			return;
		}
	}

	//now we open up the input file, and compress it
	BeginWaitCursor();

	CLTAFile InFile(sInFileName, true, true);
	//make sure the files opened okay
	if(InFile.IsValid() == false)
	{
		MessageBox(	"Unable to open " + sInFileName + " for reading\nDecompression not performed", 
					"Error", MB_ICONEXCLAMATION | MB_OK);
		return;
	}

	CLTAFile OutFile(sOutFileName, false, false);
	//make sure the files opened okay
	if(OutFile.IsValid() == false)
	{
		MessageBox(	"Unable to open " + sOutFileName + " for writing\nDecompression not performed", 
					"Error", MB_ICONEXCLAMATION | MB_OK);
		return;
	}

	//now we just decompress
	uint8 nByte;
	while(InFile.ReadByte(nByte))
	{
		if(OutFile.WriteByte(nByte) == false)
		{
			MessageBox(	"Error while saving to " + sOutFileName + "\nDecompression not performed",
						"Error", MB_ICONEXCLAMATION | MB_OK);
			return;
		}
	}

	//close out the files
	InFile.Close();
	OutFile.Close();

	//now we need to delete the input file
	// Delete the world
	if (!DeleteFile(sInFileName))
	{
		MessageBox("Error deleting world" + sInFileName, "Error", MB_OK | MB_ICONEXCLAMATION);
		return;
	}

	// Refresh the display list
	PopulateList();

	EndWaitCursor();
}

void CWorldsDlg::OnFileNewWorld()
{
	GetApp()->OnFileNewWorld();
}

void CWorldsDlg::OnWorldRun()
{
	//get the main frame
	GetMainFrame()->RunWorld(GetSelectedItemFileName());
}

void CWorldsDlg::OnWorldView()
{
	GetMainFrame()->ViewWorld(GetSelectedItemFileName());
}

void CWorldsDlg::OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	NM_TREEVIEW* pTreeView = (NM_TREEVIEW*)pNMHDR;
	switch(pTreeView->action)
	{
	case TVE_COLLAPSE:
		m_WorldTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 0, 0, 0, 0, 0);
		break;
	case TVE_EXPAND:
		m_WorldTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 1, 1, 0, 0, 0);
		break;
	}
}

void CWorldsDlg::OnWorldDelete() 
{
	// Figure out which one they want to delete
	int iIndex = m_WorldList.GetSelectionMark();
	if (iIndex < 0)
		return;

	// Display a confirmation dialog
	CString csWorldName = m_WorldList.GetItemText(iIndex, 0);
	CString csMessage = "Are you sure you want to delete the world " + csWorldName + "?";
	if (MessageBox(csMessage, "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDNO)
		return;

	// Get the full name of the world
	DFileIdent *pIdent;
	pIdent = (DFileIdent*)m_WorldList.GetItemData(iIndex);
	if(!pIdent)
	{
		MessageBox("Internal error deleting world!", "Error", MB_OK | MB_ICONEXCLAMATION);
		return;
	}
	csWorldName = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);

	// Delete the world
	if (!DeleteFile(csWorldName))
	{
		MessageBox("Error deleting world", "Error", MB_OK | MB_ICONEXCLAMATION);
		return;
	}

	// Refresh the display list
	PopulateList();
}


void CWorldsDlg::RepositionControls()
{
	CBaseImgDlg::RepositionControls();
}

void CWorldsDlg::PopulateList()
{
	CBaseImgDlg::PopulateList();

	for (int i=0; i < m_WorldList.GetItemCount(); i++)
	{
		UpdateListItemText(i);
	}

	UpdateThumbnails();
}

bool CWorldsDlg::RenderIcon(HDC hDC, uint32 nXOff, uint32 nSize, uint32 nItem)
{
	CString sFullName, sWorldName;
	if(!GetWorldFileNames(nItem, sFullName, sWorldName))
		return false;
	RenderPreviewIcon(sFullName, hDC, nXOff, nSize);
	return true;
}

void CWorldsDlg::SaveLayout()
{
	m_Layout.SaveSplitterState(AfxGetApp(), "ProjectBars\\Worlds", "Splitters");
	if(::IsWindow(m_WorldList.GetSafeHwnd()) && (m_WorldList.GetStyle() & LVS_REPORT))
	{
		CHeaderCtrl* pHeader = m_WorldList.GetHeaderCtrl();
		if(pHeader)
		{
			for(int nColumn = 0; nColumn < pHeader->GetItemCount(); ++nColumn)
			{
				int nWidth = m_WorldList.GetColumnWidth(nColumn);

				CString sColumn;
				sColumn.Format("WorldListColumn%d", nColumn);
				AfxGetApp()->WriteProfileInt("ProjectBars\\Worlds", sColumn, nWidth);
			}
		}
	}
}

void CWorldsDlg::LoadLayout()
{
	m_Layout.LoadSplitterState(AfxGetApp(), "ProjectBars\\Worlds", "Splitters");
	if(::IsWindow(m_WorldList.GetSafeHwnd()) && (m_WorldList.GetStyle() & LVS_REPORT))
	{
		CHeaderCtrl* pHeader = m_WorldList.GetHeaderCtrl();
		if(pHeader)
		{
			for(int nColumn = 0; nColumn < pHeader->GetItemCount(); ++nColumn)
			{
				int nWidth = m_WorldList.GetColumnWidth(nColumn);

				CString sColumn;
				sColumn.Format("WorldListColumn%d", nColumn);
				nWidth = AfxGetApp()->GetProfileInt("ProjectBars\\Worlds", sColumn, nWidth);
				m_WorldList.SetColumnWidth(nColumn, nWidth);
			}
		}
	}
	RepositionControls();
}

void CWorldsDlg::OnWorldSelectionChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	UpdatePreview();
	UpdateDescription();
}

bool CWorldsDlg::GetSelectedWorldNames(CString& sFullName, CString& sWorldName)
{
	POSITION Pos = m_WorldList.GetFirstSelectedItemPosition();
	if(!Pos)
		return false;

	int nItem = m_WorldList.GetNextSelectedItem(Pos);
	return GetWorldFileNames(nItem, sFullName, sWorldName);
}

void CWorldsDlg::UpdatePreview()
{
	CString sFullName;
	CString sWorldName;

	if(GetSelectedWorldNames(sFullName, sWorldName))
		ShowPreview(sFullName, &m_WorldPreview);
}

void CWorldsDlg::UpdateDescription()
{
	m_WorldDescription.SetWindowText("");

	CString sFullName;
	CString sWorldName;

	if(GetSelectedWorldNames(sFullName, sWorldName))
		ShowDescription(sFullName, &m_WorldDescription);
}

void CWorldsDlg::OnEditWorldDescription()
{
	CString sFullName;
	CString sWorldName;

	POSITION Pos = m_WorldList.GetFirstSelectedItemPosition();
	if(Pos)
	{
		int nItem = m_WorldList.GetNextSelectedItem(Pos);
		if(GetWorldFileNames(nItem, sFullName, sWorldName))
		{
			if(EditDescription(sFullName, sWorldName))
			{
				UpdateDescription();
				UpdateThumbnails();
				UpdatePreview();
			}
		}
	}
}

void CWorldsDlg::GetSourceControlFiles(const char* pszFile, CSourceControlMgr::TFileList& Files)
{
	AddWorldFiles(pszFile, Files);
}
