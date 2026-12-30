// PrefabDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "prefabdlg.h"
#include "editprojectmgr.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "projectbar.h"
#include "regionview.h"
#include "RenameResourceDlg.h"
#include "fileutils.h"
#include "resourceextensions.h"
#include "worldfilelist.h"
#include "nodeview.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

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
// CPrefabDlg dialog


CPrefabDlg::CPrefabDlg() : m_PrefabPreview(0)
{
	CString sExtensions;
	sExtensions.Format("%s;%s", RESEXT_WORLD_UNCOMPRESSED, RESEXT_WORLD_COMPRESSED);
	m_hCurrentItem = NULL;
	InitBaseRezDlg(sExtensions, &m_PrefabTree, &m_PrefabList, RESTYPE_PREFAB);
}

CPrefabDlg::~CPrefabDlg()
{
}

void CPrefabDlg::DoDataExchange(CDataExchange* pDX)
{
	//{{AFX_DATA_MAP(CPrefabDlg)
	DDX_Control(pDX, IDC_BASEREZ_TREE, m_PrefabTree);
	DDX_Control(pDX, IDC_BASEREZ_LIST, m_PrefabList);
	DDX_Control(pDX, IDC_WORLD_PREVIEW, m_PrefabPreview);
	DDX_Control(pDX, IDC_WORLD_DESCRIPTION, m_PrefabDescription);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CPrefabDlg, CBasePreviewDlg)
	//{{AFX_MSG_MAP(CPrefabDlg)
	ON_WM_SIZE()
	ON_NOTIFY(TVN_SELCHANGED, IDC_BASEREZ_TREE, OnSelchangedDirectory)
	ON_NOTIFY(NM_DBLCLK, IDC_BASEREZ_LIST, OnDblclkPrefabList)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_BASEREZ_LIST, OnListSelChanged)
	ON_WM_CONTEXTMENU()
	ON_NOTIFY(TVN_ITEMEXPANDED, IDC_BASEREZ_TREE, OnItemexpandedDirectory)
	ON_COMMAND(ID_SELECT_PREFAB_INSTANCES, OnSelectPrefabInstances)
	ON_UPDATE_COMMAND_UI(ID_SELECT_PREFAB_INSTANCES, OnUpdateSelectPrefabInstances)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPrefabDlg message handlers

BOOL CPrefabDlg::OnInitDialogBar() 
{
	CBaseRezDlg::OnInitDialogBar();
	InitPreviewDlg(&m_PrefabList, &m_PrefabTree, &m_PrefabPreview, &m_PrefabDescription, IDI_WORLDS_TAB_ICON);

	CRect rect;
	m_PrefabList.GetClientRect( &rect );

	// Clear the world list
	m_PrefabList.DeleteAllItems();

	while (m_PrefabList.DeleteColumn(0))
	{
	}
	
	m_PrefabList.InsertColumn(0,"Name",LVCFMT_LEFT,rect.Width(),-1);

	m_PrefabPreview.EnableFlags(CPreviewCtrl::PREVIEW_BUFFERED | CPreviewCtrl::PREVIEW_PICTURE_BACKGROUND);
	LoadLayout();

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CPrefabDlg::OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult) 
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
	}

	*pResult = 0;
}














void CPrefabDlg::OnDblclkPrefabList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	int iItem = m_PrefabList.GetNextItem( -1, LVNI_SELECTED );
	DFileIdent *pIdent;
	
	if(iItem != -1)
	{
		pIdent = (DFileIdent*)m_PrefabList.GetItemData(iItem);
		if(pIdent)
		{
			// Get the document
			CRegionDoc *pDoc=GetActiveRegionDoc();
			if (pDoc)
			{
				CRegionDoc *pDoc=GetActiveRegionDoc();
				if (!pDoc)
					return;

				// Get the edit region for convenience
				CEditRegion *pRegion = pDoc->GetRegion();
				// Get the region view
				POSITION pos = pDoc->GetFirstViewPosition();
				CRegionView* pView = (CRegionView *)pDoc->GetNextView( pos );
				if(!pView)
				{
					ASSERT(FALSE);
					return;
				}

				// Set up the name
				CString sName = m_PrefabList.GetItemText(iItem, 0);
				char aNameBuff[256];
				LTSNPrintF(aNameBuff, LTARRAYSIZE(aNameBuff), "%s00", sName);


				// Create the prefab ref
				CPrefabRef *pPrefabRef = pRegion->GetPrefabMgr()->CreateRef(pRegion, pRegion->GetActiveParentNode(), pIdent->m_Filename, aNameBuff);
				if (!pPrefabRef)
				{
					ASSERT(!"Unable to create prefab reference object from filename");
					return;
				}

				// Find a name that isn't already in use
				pRegion->GenerateUniqueNameForNode(pPrefabRef);

				// Select it for convenience
				pDoc->SelectNode(pPrefabRef);

				// Move it to where the crosshairs are
				pPrefabRef->SetPos(pRegion->GetMarker());
				
				// Create an undo list
				PreActionList actionList;
				actionList.push_back(new CPreAction(ACTION_ADDEDNODE, pPrefabRef));
				pDoc->Modify(&actionList, TRUE);

				pDoc->NotifySelectionChange();
			}
		}
	}	

	return;
}












































void CPrefabDlg::OnContextMenu(CWnd* pWnd, CPoint point) 
{
	CMenu menu;
	CMenu* pPopup;
	
	if(!GetProjectBar()->IsProjectOpen())
		return;

	if(pWnd->m_hWnd == m_PrefabTree.m_hWnd)
	{
		VERIFY(menu.LoadMenu(CG_IDR_POPUP_WORLDTREE));
		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);
	}
	else if(pWnd->m_hWnd == m_PrefabList.m_hWnd)
	{
		// Nothing active unless a directory is selected.
		if(!IsDirectorySelected())
			return;

		CPoint ClientPoint(point);
		m_PrefabList.ScreenToClient(&ClientPoint);

		VERIFY(menu.LoadMenu(CG_IDR_POPUP_PREFAB));

		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);

		int nItem = m_PrefabList.HitTest(ClientPoint);
		if((nItem != -1) && (m_PrefabList.GetSelectedCount() == 1))
		{
			DFileIdent* pIdent = (DFileIdent*)m_PrefabList.GetItemData(nItem);
			if(pIdent)
				AppendSourceControlMenu(menu.GetSubMenu(0), pIdent);
		}
	}
	else
		return;

	pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, AfxGetMainWnd());	
}

void CPrefabDlg::OnPrefabOpen() 
{
	int iItem = m_PrefabList.GetNextItem( -1, LVNI_SELECTED );

	if(iItem != -1)
	{
		DFileIdent *pIdent = (DFileIdent*)m_PrefabList.GetItemData(iItem);
		if(pIdent)
		{
			CString fullName = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
			if(GetProjectBar()->OpenRegionDoc(fullName))
				theApp.GetRecentMenuMgr().AddFile(fullName);
		}
	}		
}

void CPrefabDlg::OnReplaceSelectedPrefabs()
{
	int nItem = m_PrefabList.GetNextItem( -1, LVNI_SELECTED );

	if(nItem == -1)
	{
		//no item selected
		return;
	}

	//get the filename of this prefab
	CString sFile = ((DFileIdent*)m_PrefabList.GetItemData(nItem))->m_Filename;

	//also grab just the textual name
	CString sTextName = m_PrefabList.GetItemText(nItem, 0);
	

	//run through the active document and replace any selected prefabs
	CRegionDoc* pDoc = ::GetActiveRegionDoc();

	//safety check
	if(pDoc == NULL)
		return;

	
	uint32 nCurrSel;

	//we need to first create an undo for all the selected prefabs
	PreActionList actionList;
	for(nCurrSel = 0; nCurrSel < pDoc->GetRegion()->m_Selections.GetSize(); nCurrSel++)
	{
		CWorldNode* pNode = pDoc->GetRegion()->m_Selections[nCurrSel];

		//see if this is a prefab
		if(pNode->GetType() != Node_PrefabRef)
			continue;

		actionList.push_back(new CPreAction(ACTION_MODIFYNODE, pNode));
	}
	pDoc->Modify(&actionList, TRUE);


	//now run through the selections
	for(nCurrSel = 0; nCurrSel < pDoc->GetRegion()->m_Selections.GetSize(); nCurrSel++)
	{
		CWorldNode* pNode = pDoc->GetRegion()->m_Selections[nCurrSel];

		//see if this is a prefab
		if(pNode->GetType() != Node_PrefabRef)
			continue;

		//it is a prefab, so lets change its type
		CPrefabRef* pPrefab = (CPrefabRef*)pNode;

		//set the filename
		pPrefab->SetPrefabFilename(sFile);

		//clear out the binding
		pPrefab->SetPrefabTree(NULL);

		//now bind this new prefab
		pDoc->GetRegion()->GetPrefabMgr()->BindRef(pPrefab);

		//need to update the node view as well
		GetNodeView()->UpdateTreeItemLabel(pPrefab);
	}

	//also need to update the selection box in case the size of the prefabs is different
	pDoc->UpdateSelectionBox();

	//redraw
	pDoc->RedrawAllViews();
}

void CPrefabDlg::OnRenamePrefab()
{

	//add all selected prefabs

	int nItem = m_PrefabList.GetNextItem( -1, LVNI_SELECTED );
	uint32 nNumAdded = 0;

	while(nItem != -1)
	{
		nNumAdded++;

		//get the filename of this prefab
		CString sFile = ((DFileIdent*)m_PrefabList.GetItemData(nItem))->m_Filename;


		//setup the initial list
		GetRenameResourceDlg()->AddNewFile(sFile);

		nItem = m_PrefabList.GetNextItem( nItem, LVNI_SELECTED );
	}

	if(nNumAdded > 0)
	{
		//now make sure it is visible
		GetRenameResourceDlg()->UpdateIcons();
		GetRenameResourceDlg()->ShowWindow(SW_SHOW);
	}
}

void CPrefabDlg::OnReloadPrefab()
{
	int nItem = m_PrefabList.GetNextItem( -1, LVNI_SELECTED );
	if(nItem == -1)
		return;

	if(!GetActiveRegionDoc())
		return;

	DFileIdent* pIdent = (DFileIdent*)m_PrefabList.GetItemData(nItem);
	if(!pIdent)
		return;

	for(uint32 nDoc = 0; nDoc < GetProjectBar()->m_RegionDocs.GetSize(); nDoc++)
	{
		CRegionDoc* pDoc = GetProjectBar()->m_RegionDocs[nDoc];
		pDoc->GetRegion()->GetPrefabMgr()->UpdatePrefab(pIdent->m_Filename, pDoc->GetRegion()->GetRootNode());
		pDoc->UpdateSelectionBox();
	}
}

void CPrefabDlg::OnEditPrefabDescription()
{
	CString sFullName;
	CString sPrefabName;

	if(GetSelectedPrefabNames(sFullName, sPrefabName))
	{
		if(EditDescription(sFullName, sPrefabName))
		{
			UpdateDescription();
			UpdateThumbnails();
			UpdatePreview();
		}
	}
}

//selects all references to a prefab at or below a node
void CPrefabDlg::SelectPrefabInstances(CWorldNode* pNode, CEditRegion* pRegion, const char* pszPrefab)
{
	if(!pNode)
		return;

	if(pNode->GetType() == Node_PrefabRef)
	{
		std::string sPrefab(((CPrefabRef*)pNode)->GetPrefabFilename());
		CResExtUtil::StripFileExtension(sPrefab);

		if(LTStrIEquals(sPrefab.c_str(), pszPrefab))
			pRegion->SelectNode(pNode);
	}

	for(GPOS pos = pNode->m_Children; pos; )
	{
		SelectPrefabInstances(pNode->m_Children.GetNext(pos), pRegion, pszPrefab);
	}
}

void CPrefabDlg::OnSelectPrefabInstances()
{
	CRegionDoc* pDoc = GetActiveRegionDoc();
	if(!pDoc)
		return;

	CEditRegion* pRegion = pDoc->GetRegion();
	if(!pRegion)
		return;

	int nItem = m_PrefabList.GetNextItem( -1, LVNI_SELECTED );
	if(nItem == -1)
		return;

	pRegion->ClearSelections();

	while(nItem != -1)
	{
		std::string sPrefab(((DFileIdent*)m_PrefabList.GetItemData(nItem))->m_Filename);
		CResExtUtil::StripFileExtension(sPrefab);
		SelectPrefabInstances(pRegion->GetRootNode(), pRegion, sPrefab.c_str());

		nItem = m_PrefabList.GetNextItem( nItem, LVNI_SELECTED );
	}

	pDoc->UpdateSelectionBox();
}

void CPrefabDlg::OnUpdateSelectPrefabInstances(CCmdUI* pCmdUI)
{
	CRegionDoc* pDoc = GetActiveRegionDoc();
	pCmdUI->Enable(m_PrefabList.GetSelectedCount() && pDoc);
}

bool CPrefabDlg::RecursivelySelectPrefabDir(HTREEITEM hParent, const char* pszNextDir)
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
	if(m_PrefabTree.GetItemText(hParent).CompareNoCase(sFilename) == 0)
	{
		//it is a match
		hMatch = hParent;
	}
	else
	{
		HTREEITEM hCurrSib = hParent;

		//we need to run through all the siblings
		while((hCurrSib = m_PrefabTree.GetNextSiblingItem(hCurrSib)) != NULL)
		{
			//see if this item matches
			if(m_PrefabTree.GetItemText(hCurrSib).CompareNoCase(sFilename) == 0)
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
		m_PrefabTree.SelectItem(hMatch);
		return true;
	}

	HTREEITEM hChild = m_PrefabTree.GetChildItem(hMatch);

	if(hChild)
	{
		return RecursivelySelectPrefabDir(hChild, sPath);
	}
	else
	{
		//no chilren to recurse into, but still have paths left
		return false;
	}
}


bool CPrefabDlg::SelectPrefab(const char* pszPrefabName)
{
	//we must first extract the filename
	CString sPrefabName(pszPrefabName);
	CFileUtils::EnsureValidFileName(sPrefabName);

	CString sPathname = ExtractFilePath(sPrefabName);

	//now run through our directory tree, and select the appropriate directory
	if(!RecursivelySelectPrefabDir(m_PrefabTree.GetRootItem(), sPathname))
	{
		return false;
	}

	std::string sFilename(ExtractFileName(sPrefabName));

	//strip off the file extension
	CResExtUtil::StripFileExtension(sFilename);

	m_PrefabList.SetItemState(-1, 0, LVIS_SELECTED);

	//we now need to run through this list and select the actual prefab
	for(uint32 nCurrItem = 0; nCurrItem < m_PrefabList.GetItemCount(); nCurrItem++)
	{
		if(m_PrefabList.GetItemText(nCurrItem, 0).CompareNoCase(sFilename.c_str()) == 0)
		{
			m_PrefabList.SetSelectionMark(nCurrItem);
			m_PrefabList.SetItemState(nCurrItem, LVIS_SELECTED, LVIS_SELECTED);
			m_PrefabList.EnsureVisible(nCurrItem, FALSE);
			break;
		}
	}

	//success
	return true;
}

//this must be overridden by a derived class to render the icon for the appropriate
//list item
void CPrefabDlg::PopulateList()
{
	CBaseImgDlg::PopulateList();
}

bool CPrefabDlg::RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem)
{
	CString sFullName;
	CString sPrefabName;

	if(!GetPrefabFileNames(nItem, sFullName, sPrefabName))
		return false;

	RenderPreviewIcon(sFullName, BlitTo, nXOff, nImgSize);
	return true;
}

void CPrefabDlg::SaveLayout()
{
	m_Layout.SaveSplitterState(AfxGetApp(), "ProjectBars\\Prefabs", "Splitters");
}

void CPrefabDlg::LoadLayout()
{
	m_Layout.LoadSplitterState(AfxGetApp(), "ProjectBars\\Prefabs", "Splitters");
	RepositionControls();
}

void CPrefabDlg::GetSourceControlFiles(const char* pszFile, CSourceControlMgr::TFileList& Files)
{
	AddWorldFiles(pszFile, Files);
}

void CPrefabDlg::UpdatePreview()
{
	CString sFullName;
	CString sPrefabName;

	if(GetSelectedPrefabNames(sFullName, sPrefabName))
		ShowPreview(sFullName, &m_PrefabPreview);
}

void CPrefabDlg::UpdateDescription()
{
	m_PrefabDescription.SetWindowText("");

	CString sFullName;
	CString sPrefabName;

	if(GetSelectedPrefabNames(sFullName, sPrefabName))
		ShowDescription(sFullName, &m_PrefabDescription);
}

void CPrefabDlg::OnListSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	UpdatePreview();
	UpdateDescription();
}

/************************************************************************/
// This is called to reposition the controls
void CPrefabDlg::RepositionControls()
{
	if( ::IsWindow(m_hWnd))
	{
		CBaseImgDlg::RepositionControls();

		// Adjust columns
		if (m_PrefabList)
		{
			CRect rect;
			m_PrefabList.GetClientRect( &rect );

			m_PrefabList.SetColumnWidth(0, rect.Width());
		}
	}		
}

bool CPrefabDlg::GetPrefabFileNames(int nItem, CString& sFullName, CString& sPrefabName)
{
	if(nItem == -1)
		return false;

	DFileIdent* pIdent = (DFileIdent*)m_PrefabList.GetItemData(nItem);
	if(!pIdent)
		return false;

	sFullName = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
	sPrefabName = m_PrefabList.GetItemText(nItem, 0);
	return true;
}

bool CPrefabDlg::GetSelectedPrefabNames(CString& sFullName, CString& sPrefabName)
{
	POSITION Pos = m_PrefabList.GetFirstSelectedItemPosition();
	if(!Pos)
		return false;

	int nItem = m_PrefabList.GetNextSelectedItem(Pos);
	return GetPrefabFileNames(nItem, sFullName, sPrefabName);
}

void CPrefabDlg::OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	NM_TREEVIEW* pTreeView = (NM_TREEVIEW*)pNMHDR;
	switch(pTreeView->action)
	{
	case TVE_COLLAPSE:
		m_PrefabTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 0, 0, 0, 0, 0);
		break;
	case TVE_EXPAND:
		m_PrefabTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 1, 1, 0, 0, 0);
		break;
	}
}
