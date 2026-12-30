// MaterialInstanceDlg.cpp : the tab with the materials of the project
//

#include "bdefs.h"
#include "dedit.h"
#include "materialinstancedlg.h"
#include "editprojectmgr.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "projectbar.h"
#include "regionview.h"
#include "renameresourcedlg.h"
#include "materialpropertiesdlg.h"
#include "deditmaterialinstancemgr.h"
#include "fileutils.h"
#include "helpers.h"
#include "stringdlg.h"
#include "texture.h"
#include "streamsim_fear.h"

//////////////////////////////////////////////////////////////////////////////
// File utilities
//given a full file name it will return the file name without the path
static CString ExtractFileName(const CString& sFile)
{
	int nPos = sFile.ReverseFind('\\');
	
	//no path
	if(nPos == -1)
		return sFile;

	return sFile.Mid(nPos + 1);
}

//given a full filename it will return the path portion
static CString ExtractFilePath(const CString& sFile)
{
	int nPos = sFile.ReverseFind('\\');
	
	//no path
	if(nPos == -1)
		return sFile;

	return sFile.Left(nPos + 1);
}


/////////////////////////////////////////////////////////////////////////////
// CMaterialInstanceDlg dialog

CMaterialInstanceDlg::CMaterialInstanceDlg() : m_MaterialPreview(0)
{
	m_hCurrentItem = NULL;
	InitBaseRezDlg("Mat00", &m_MaterialTree, &m_MaterialList, RESTYPE_MATERIAL);
}

CMaterialInstanceDlg::~CMaterialInstanceDlg()
{
}

void CMaterialInstanceDlg::DoDataExchange(CDataExchange* pDX)
{
	//{{AFX_DATA_MAP(CMaterialInstanceDlg)
	DDX_Control(pDX, IDC_BASEREZ_TREE, m_MaterialTree);
	DDX_Control(pDX, IDC_BASEREZ_LIST, m_MaterialList);
	DDX_Control(pDX, IDC_WORLD_PREVIEW, m_MaterialPreview);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CMaterialInstanceDlg, CBaseImgDlg)
	//{{AFX_MSG_MAP(CMaterialInstanceDlg)
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_NOTIFY(TVN_SELCHANGED, IDC_BASEREZ_TREE, OnSelchangedDirectory)
	ON_NOTIFY(NM_DBLCLK, IDC_BASEREZ_LIST, OnDblclkMaterialList)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_BASEREZ_LIST, OnListSelChanged)
	ON_WM_CONTEXTMENU()
	ON_NOTIFY(TVN_ITEMEXPANDED, IDC_BASEREZ_TREE, OnItemexpandedDirectory)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CMaterialInstanceDlg message handlers

void CMaterialInstanceDlg::OnSize(UINT nType, int cx, int cy) 
{
	CMRCSizeDialogBar::OnSize(nType, cx, cy);
	
	// Reposition the controls
	RepositionControls();
}

BOOL CMaterialInstanceDlg::OnInitDialogBar() 
{
	CBaseRezDlg::OnInitDialogBar();
	InitBaseImgDlg((CListCtrl*)GetDlgItem(IDC_BASEREZ_LIST), (CTreeCtrl*)GetDlgItem(IDC_BASEREZ_TREE), GetDlgItem(IDC_WORLD_PREVIEW), IDI_WORLDS_TAB_ICON);

	CRect rect;
	m_MaterialList.GetClientRect( &rect );

	// Clear the list
	m_MaterialList.DeleteAllItems();

	while (m_MaterialList.DeleteColumn(0))
	{
	}
	
	m_MaterialList.InsertColumn(0,"Name",LVCFMT_LEFT,rect.Width(),-1);

	m_MaterialPreview.EnableFlags(CPreviewCtrl::PREVIEW_BUFFERED);
	LoadLayout();

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CMaterialInstanceDlg::OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	NM_TREEVIEW* pTreeView = (NM_TREEVIEW*)pNMHDR;
	switch(pTreeView->action)
	{
	case TVE_COLLAPSE:
		m_MaterialTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 0, 0, 0, 0, 0);
		break;
	case TVE_EXPAND:
		m_MaterialTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 1, 1, 0, 0, 0);
		break;
	}
}

//asks for the name of a new material until there is no file with that name
bool CMaterialInstanceDlg::GetNewMaterialName(CString& sFullName, CString& sName)
{
	char szFilename[MAX_PATH];

	while(1)
	{
		CStringDlg Dlg;
		Dlg.m_bAllowLetters = TRUE;
		Dlg.m_bAllowNumbers = TRUE;
		Dlg.m_bAllowFile = TRUE;
		Dlg.m_bAllowOthers = FALSE;
		Dlg.m_bBeeping = FALSE;
		Dlg.m_MaxStringLen = MAX_PATH;

		if(Dlg.DoModal(IDS_NEWMATERIAL, IDS_ENTERMATERIALNAME) != IDOK)
			return false;

		sFullName = m_csCurrentDir + "\\" + Dlg.m_EnteredText;
		sFullName += ".Mat00";

		if(dfm_DoesFileExist(GetFileMgr(), sFullName))
		{
			CString sMessage;
			sMessage.Format("The file %s already exists", sFullName);
			MessageBox(sMessage, "Error creating material", MB_ICONWARNING);
			continue;
		}

		sName = Dlg.m_EnteredText;
		sFullName = dfm_GetFullFilename(GetFileMgr(), sFullName);
		return true;
	}
}

void CMaterialInstanceDlg::OnMakeMaterialsWritable()
{
	for(int nItem = m_MaterialList.GetNextItem( -1, LVNI_SELECTED ); nItem != -1; nItem = m_MaterialList.GetNextItem( nItem, LVNI_SELECTED ))
	{
		DFileIdent* pIdent = (DFileIdent*)m_MaterialList.GetItemData(nItem);
		CString sFilename = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);

		CFileStatus Status;
		if(CFile::GetStatus(sFilename, Status))
		{
			if(Status.m_attribute & CFile::readOnly)
			{
				Status.m_attribute = Status.m_attribute & ~CFile::readOnly;
				CFile::SetStatus(sFilename, Status);
			}
		}
	}
}






























































































































































void CMaterialInstanceDlg::OnContextMenu(CWnd* pWnd, CPoint point) 
{
	CMenu menu;
	CMenu* pPopup;
	if(!GetProjectBar()->IsProjectOpen())
		return;
	if(pWnd->m_hWnd == m_MaterialTree.m_hWnd)
	{
		VERIFY(menu.LoadMenu(CG_IDR_POPUP_WORLDTREE));
		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);
	}
	else if(pWnd->m_hWnd == m_MaterialList.m_hWnd)
	{
		// Nothing active unless a directory is selected.
		if(!IsDirectorySelected())
			return;

		CPoint ClientPoint(point);
		m_MaterialList.ScreenToClient(&ClientPoint);

		VERIFY(menu.LoadMenu(CG_IDR_POPUP_MATERIAL));

		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);

		int nItem = m_MaterialList.HitTest(ClientPoint);
		if((nItem != -1) && (m_MaterialList.GetSelectedCount() == 1))
		{
			DFileIdent* pIdent = (DFileIdent*)m_MaterialList.GetItemData(nItem);
			if(pIdent)
				AppendSourceControlMenu(menu.GetSubMenu(0), pIdent);
		}
	}
	else
		return;

	pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, AfxGetMainWnd());	
}

bool CMaterialInstanceDlg::RecursivelySelectMaterialDir(HTREEITEM hParent, const char* pszNextDir)
{
	//determine what our string is
	CString sPath(pszNextDir);

	//skip the leading slashes
	sPath.TrimLeft('\\');

	//try and get the trailing slash
	int nSlashPos = sPath.Find('\\');

	CString sFilename;

	if(nSlashPos == -1)
	{
		//couldn't find the slash, see if we have any text at all
		if(sPath.GetLength() == 0)
			return true;

		sFilename = sPath;
		sPath = "";
	}
	else
	{
		sFilename = sPath.Left(nSlashPos);
		sPath = sPath.Mid(nSlashPos + 1);
	}

	//alright, now we can run through the list of items and try and find our child node
	HTREEITEM hMatch = NULL;

	//see if this item is a match
	if(m_MaterialTree.GetItemText(hParent).CompareNoCase(sFilename) == 0)
	{
		//it is a match
		hMatch = hParent;
	}
	else
	{
		HTREEITEM hCurrSib = hParent;

		//we need to run through all the siblings
		while((hCurrSib = m_MaterialTree.GetNextSiblingItem(hCurrSib)) != NULL)
		{
			//see if this item matches
			if(m_MaterialTree.GetItemText(hCurrSib).CompareNoCase(sFilename) == 0)
			{
				//it does
				hMatch = hCurrSib;
				break;
			}
		}
	}

	//see if we found a match
	if(!hMatch)
	{
		//we failed
		return false;
	}

	//select the item if we have no more to possibly select
	if(sPath.IsEmpty())
	{
		m_MaterialTree.SelectItem(hMatch);
		return true;
	}

	HTREEITEM hChild = m_MaterialTree.GetChildItem(hMatch);

	if(hChild)
	{
		return RecursivelySelectMaterialDir(hChild, sPath);
	}
	else
	{
		//no chilren to recurse into, but still have paths left
		return false;
	}
}

//selects the items with the given name and no others
bool CMaterialInstanceDlg::SelectMaterialInList(const char* pszName)
{
	bool bFound = false;

	for(uint32 nCurrItem = 0; nCurrItem < m_MaterialList.GetItemCount(); nCurrItem++)
	{
		if(m_MaterialList.GetItemText(nCurrItem, 0).CompareNoCase(pszName) == 0)
		{
			m_MaterialList.SetSelectionMark(nCurrItem);
			m_MaterialList.SetItemState(nCurrItem, LVIS_SELECTED, LVIS_SELECTED);
			m_MaterialList.EnsureVisible(nCurrItem, FALSE);
			bFound = true;
		}
		else
		{
			m_MaterialList.SetItemState(nCurrItem, 0, LVIS_SELECTED);
		}
	}

	return bFound;
}

bool CMaterialInstanceDlg::SelectMaterial(const char* pszMaterial)
{
	//we must first extract the filename
	CString sMaterial(pszMaterial);
	CFileUtils::EnsureValidFileName(sMaterial);

	CString sPathname = ExtractFilePath(sMaterial);

	//now run through our directory tree, and select the appropriate directory
	if(!RecursivelySelectMaterialDir(m_MaterialTree.GetRootItem(), sPathname))
	{
		return false;
	}

	CString sFilename = ExtractFileName(sMaterial);

	//strip off the file extension
	int nDotPos = sFilename.ReverseFind('.');
	if(nDotPos != -1)
		sFilename = sFilename.Left(nDotPos);

	SelectMaterialInList(sFilename);
	return true;
}

void CMaterialInstanceDlg::OnAddMaterialToPalette()
{
	if(!::IsWindow(m_AllTextureDlg.m_hWnd))
		return;

	int nItem = m_MaterialList.GetNextItem( -1, LVNI_SELECTED );
	while(nItem != -1)
	{
		DFileIdent* pIdent = (DFileIdent*)m_MaterialList.GetItemData(nItem);
		m_AllTextureDlg.AddTextureToPalette(pIdent->m_Filename);

		nItem = m_MaterialList.GetNextItem( nItem, LVNI_SELECTED );
	}
}

void CMaterialInstanceDlg::OnListSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	POSITION Pos = m_MaterialList.GetFirstSelectedItemPosition();
	DFileIdent* pIdent = NULL;
	if(Pos)
	{
		int nItem = m_MaterialList.GetNextSelectedItem(Pos);
		pIdent = (DFileIdent*)m_MaterialList.GetItemData(nItem);
	}

	GetProjectBar()->SetCurMaterialSel(pIdent);
	UpdatePreview();
}

void CMaterialInstanceDlg::RepositionControls()
{
	if( ::IsWindow(m_hWnd))
	{
		CBaseImgDlg::RepositionControls();

		// Adjust columns
		if (m_MaterialList)
		{
			CRect rect;
			m_MaterialList.GetClientRect( &rect );

			m_MaterialList.SetColumnWidth(0, rect.Width());
		}
	}		
}

void CMaterialInstanceDlg::OnRenameMaterial()
{
	int nItem = m_MaterialList.GetNextItem( -1, LVNI_SELECTED );
	while(nItem != -1)
	{
		DFileIdent* pIdent = (DFileIdent*)m_MaterialList.GetItemData(nItem);
		GetRenameResourceDlg()->AddNewFile(pIdent->m_Filename);

		nItem = m_MaterialList.GetNextItem( nItem, LVNI_SELECTED );
	}

	//now make sure it is visible
	GetRenameResourceDlg()->UpdateIcons();
	GetRenameResourceDlg()->ShowWindow(SW_SHOW);
}

void CMaterialInstanceDlg::OnFindMaterialInWorld()
{
	CRegionDoc* pDoc = GetActiveRegionDoc();
	if(!pDoc)
		return;

	int nItem = m_MaterialList.GetNextItem( -1, LVNI_SELECTED );
	while(nItem != -1)
	{
		DFileIdent* pIdent = (DFileIdent*)m_MaterialList.GetItemData(nItem);
		if(pIdent)
			pDoc->SelectBrushesByTexture(pIdent->m_Filename);

		nItem = m_MaterialList.GetNextItem( nItem, LVNI_SELECTED );
	}
}

void CMaterialInstanceDlg::OnNewMaterialInstance()
{
	CString sFullName;
	CString sName;
	if(!GetNewMaterialName(sFullName, sName))
		return;

	ILTOutStream* pFile = OpenOutFile(sFullName);
	if(!pFile)
	{
		MessageBox("Unable to open the selected file for writing.", "Error opening file", MB_ICONWARNING);
		return;
	}

	CMaterialFile Material;
	Material.Save(*pFile);
	pFile->Release();

	PopulateList();
	SelectMaterialInList(sName);
}

void CMaterialInstanceDlg::OnCreateMaterialCopy()
{
	int nItem = m_MaterialList.GetNextItem( -1, LVNI_SELECTED );
	if(nItem == -1)
	{
		MessageBox("In order to copy a material, a material must first be selected", "Error", MB_ICONWARNING);
		return;
	}

	CString sFullName;
	CString sName;
	if(!GetNewMaterialName(sFullName, sName))
		return;

	DFileIdent* pIdent = (DFileIdent*)m_MaterialList.GetItemData(nItem);
	if(!pIdent)
	{
		MessageBox("Error: Found a null file associated with this material", "Error", MB_ICONWARNING);
		return;
	}

	CString sSource = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
	if(!CopyFile(sSource, sFullName, TRUE))
	{
		MessageBox("Error: Failed to copy the specified material", "Error", MB_ICONWARNING);
		return;
	}

	//the original can be read only
	DWORD nAttributes = GetFileAttributes(sFullName);
	if(nAttributes != INVALID_FILE_ATTRIBUTES)
		SetFileAttributes(sFullName, nAttributes & ~FILE_ATTRIBUTE_READONLY);

	PopulateList();
	SelectMaterialInList(sName);
}

//updates everything that shows a material after the materials changed
void CMaterialInstanceDlg::RefreshMaterials()
{
	if(::IsWindow(m_AllTextureDlg.m_hWnd))
		m_AllTextureDlg.FillTextureList();

	UpdateThumbnails();
	UpdatePreview();
}

void CMaterialInstanceDlg::OnEditSelectedMaterials()
{
	CMaterialPropertiesDlg Dlg;

	int nItem = m_MaterialList.GetNextItem( -1, LVNI_SELECTED );
	while(nItem != -1)
	{
		DFileIdent* pIdent = (DFileIdent*)m_MaterialList.GetItemData(nItem);
		Dlg.m_Materials.Append(pIdent);

		nItem = m_MaterialList.GetNextItem( nItem, LVNI_SELECTED );
	}

	if(Dlg.DoModal() == IDOK)
		RefreshMaterials();
}

void CMaterialInstanceDlg::OnDblclkMaterialList(NMHDR* pNMHDR, LRESULT* pResult)
{
	OnEditSelectedMaterials();
}

void CMaterialInstanceDlg::SaveLayout()
{
	m_Layout.SaveSplitterState(AfxGetApp(), "ProjectBars\\Materials", "Splitters");
}

void CMaterialInstanceDlg::LoadLayout()
{
	m_Layout.LoadSplitterState(AfxGetApp(), "ProjectBars\\Materials", "Splitters");
	RepositionControls();
}

//this must be overridden by a derived class to render the icon for the appropriate
//list item
void CMaterialInstanceDlg::PopulateList()
{
	CBaseImgDlg::PopulateList();
}

bool CMaterialInstanceDlg::RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem)
{
	CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance((DFileIdent*)m_MaterialList.GetItemData(nItem));
	if(!pInstance)
		return false;

	CTexture* pTexture = dib_GetDibTexture(pInstance->GetPreviewTexture());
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

void CMaterialInstanceDlg::UpdatePreview()
{
	if(!GetProjectBar()->IsProjectOpen())
		return;

	DFileIdent* pIdent = GetProjectBar()->m_pCurMaterialSel;
	if(!pIdent)
		return;

	char szTitle[MAX_PATH];
	CHelpers::ExtractNames(pIdent->m_Filename, NULL, NULL, szTitle, NULL);
	m_MaterialPreview.SetCaption(szTitle);

	CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pIdent);
	if(!pInstance)
		return;

	DFileIdent* pTextureIdent = pInstance->GetPreviewTexture();
	CTexture* pTexture = pTextureIdent ? dib_GetDibTexture(pTextureIdent) : NULL;
	if(!pTexture)
		m_MaterialPreview.SetBitmap(NULL);
	else
		m_MaterialPreview.SetBitmap(pTexture->m_pDib->GetBitmap());
}

void CMaterialInstanceDlg::OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	DDirIdent *pIdent;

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

		//the palette can show the materials of the directory
		m_AllTextureDlg.NotifyDirChange();
	}

	*pResult = 0;
}

void CMaterialInstanceDlg::OnDestroy()
{
	SaveLayout();
	CBaseRezDlg::OnDestroy();
	m_AllTextureDlg.DestroyWindow();
}
