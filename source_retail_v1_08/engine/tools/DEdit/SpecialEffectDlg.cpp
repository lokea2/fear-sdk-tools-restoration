// SpecialEffectDlg.cpp : the tab with the special effects of the project
//

#include "bdefs.h"
#include "dedit.h"
#include "specialeffectdlg.h"
#include "editprojectmgr.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "projectbar.h"
#include "regionview.h"
#include "resourceinfodlg.h"

/////////////////////////////////////////////////////////////////////////////
// CSpecialEffectDlg dialog

CSpecialEffectDlg::CSpecialEffectDlg() : m_EffectPreview(0)
{
	m_fTreeTop = 0.0f;
	m_fTreeHeight = 0.25f;
	m_fListTop = 0.25f;
	m_fListHeight = 0.25f;
	m_fPreviewTop = 0.5f;
	m_fPreviewHeight = 0.25f;
	m_hCurrentItem = NULL;

	InitBaseRezDlg("txt", &m_EffectTree, &m_EffectList, RESTYPE_SPECIALEFFECT);

	m_EffectPreview.EnableFlags(CPreviewCtrl::PREVIEW_BUFFERED);

}

CSpecialEffectDlg::~CSpecialEffectDlg()
{
}

void CSpecialEffectDlg::DoDataExchange(CDataExchange* pDX)
{
	//{{AFX_DATA_MAP(CSpecialEffectDlg)
	DDX_Control(pDX, IDC_BASEREZ_TREE, m_EffectTree);
	DDX_Control(pDX, IDC_BASEREZ_LIST, m_EffectList);
	DDX_Control(pDX, IDC_WORLD_PREVIEW, m_EffectPreview);
	DDX_Control(pDX, IDC_WORLD_DESCRIPTION, m_EffectDescription);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CSpecialEffectDlg, CBasePreviewDlg)
	//{{AFX_MSG_MAP(CSpecialEffectDlg)
	ON_WM_SIZE()
	ON_NOTIFY(TVN_SELCHANGED, IDC_BASEREZ_TREE, OnSelchangedDirectory)
	ON_NOTIFY(NM_DBLCLK, IDC_BASEREZ_LIST, OnDblclkEffectList)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_BASEREZ_LIST, OnListSelChanged)
	ON_WM_CONTEXTMENU()
	ON_NOTIFY(TVN_ITEMEXPANDED, IDC_BASEREZ_TREE, OnItemexpandedDirectory)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSpecialEffectDlg message handlers

BOOL CSpecialEffectDlg::OnInitDialogBar() 
{
	CBaseRezDlg::OnInitDialogBar();
	InitPreviewDlg(&m_EffectList, &m_EffectTree, &m_EffectPreview, &m_EffectDescription, IDI_WORLDS_TAB_ICON);

	CRect rect;
	m_EffectList.GetClientRect( &rect );

	// Clear the list
	m_EffectList.DeleteAllItems();

	while (m_EffectList.DeleteColumn(0))
	{
	}
	
	m_EffectList.InsertColumn(0,"Name",LVCFMT_LEFT,rect.Width(),-1);

	m_EffectPreview.EnableFlags(CPreviewCtrl::PREVIEW_BUFFERED);

	LoadLayout();

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

bool CSpecialEffectDlg::GetEffectFileNames(int nItem, CString& sFullName, CString& sEffectName)
{
	if(nItem == -1)
		return false;

	DFileIdent* pIdent = (DFileIdent*)m_EffectList.GetItemData(nItem);
	if(!pIdent)
		return false;

	sFullName = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
	sEffectName = m_EffectList.GetItemText(nItem, 0);
	return true;
}

bool CSpecialEffectDlg::GetSelectedEffectNames(CString& sFullName, CString& sEffectName)
{
	POSITION Pos = m_EffectList.GetFirstSelectedItemPosition();
	if(!Pos)
		return false;

	int nItem = m_EffectList.GetNextSelectedItem(Pos);
	return GetEffectFileNames(nItem, sFullName, sEffectName);
}

void CSpecialEffectDlg::OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult) 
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

void CSpecialEffectDlg::OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	NM_TREEVIEW* pTreeView = (NM_TREEVIEW*)pNMHDR;
	switch(pTreeView->action)
	{
	case TVE_COLLAPSE:
		m_EffectTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 0, 0, 0, 0, 0);
		break;
	case TVE_EXPAND:
		m_EffectTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 1, 1, 0, 0, 0);
		break;
	}
}

















































void CSpecialEffectDlg::OnContextMenu(CWnd* pWnd, CPoint point) 
{
	CMenu menu;
	CMenu* pPopup;
	
	if(!GetProjectBar()->IsProjectOpen())
		return;
	if(pWnd->m_hWnd == m_EffectTree.m_hWnd)
	{
		VERIFY(menu.LoadMenu(CG_IDR_POPUP_WORLDTREE));
		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);
	}
	else if(pWnd->m_hWnd == m_EffectList.m_hWnd)
	{
		// Nothing active unless a directory is selected.
		if(!IsDirectorySelected())
			return;

		CPoint ClientPoint(point);
		m_EffectList.ScreenToClient(&ClientPoint);

		VERIFY(menu.LoadMenu(CG_IDR_POPUP_FX));

		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);

		int nItem = m_EffectList.HitTest(ClientPoint);
		if((nItem != -1) && (m_EffectList.GetSelectedCount() == 1))
		{
			DFileIdent* pIdent = (DFileIdent*)m_EffectList.GetItemData(nItem);
			if(pIdent)
				AppendSourceControlMenu(menu.GetSubMenu(0), pIdent);
		}
	}
	else
		return;

	pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, AfxGetMainWnd());	
}

void CSpecialEffectDlg::PopulateList()
{
	CBaseImgDlg::PopulateList();
}

bool CSpecialEffectDlg::RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem)
{
	CString sFullName;
	CString sEffectName;

	if(!GetEffectFileNames(nItem, sFullName, sEffectName))
		return false;

	RenderPreviewIcon(sFullName, BlitTo, nXOff, nImgSize);
	return true;
}

void CSpecialEffectDlg::SaveLayout()
{
	m_Layout.SaveSplitterState(AfxGetApp(), "ProjectBars\\FX", "Splitters");
}

void CSpecialEffectDlg::LoadLayout()
{
	m_Layout.LoadSplitterState(AfxGetApp(), "ProjectBars\\FX", "Splitters");
	RepositionControls();
}

void CSpecialEffectDlg::UpdatePreview()
{
	CString sFullName;
	CString sEffectName;

	if(GetSelectedEffectNames(sFullName, sEffectName))
		ShowPreview(sFullName, &m_EffectPreview);
}

void CSpecialEffectDlg::UpdateDescription()
{
	m_EffectDescription.SetWindowText("");

	CString sFullName;
	CString sEffectName;

	if(GetSelectedEffectNames(sFullName, sEffectName))
		ShowDescription(sFullName, &m_EffectDescription);
}

void CSpecialEffectDlg::OnListSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	UpdatePreview();
	UpdateDescription();
}

void CSpecialEffectDlg::RepositionControls()
{
	if( ::IsWindow(m_hWnd))
	{
		CBaseImgDlg::RepositionControls();

		// Adjust columns
		if (m_EffectList)
		{
			CRect rect;
			m_EffectList.GetClientRect( &rect );

			m_EffectList.SetColumnWidth(0, rect.Width());
		}
	}		
}

void CSpecialEffectDlg::OnDblclkEffectList(NMHDR* pNMHDR, LRESULT* pResult)
{
	OnAddEffectAtMarker();
}

void CSpecialEffectDlg::OnCreateNewEffect()
{
	CResourceInfoDlg Dlg;
	if(Dlg.DoModal() != IDOK)
		return;
	if(Dlg.m_sName.IsEmpty())
		return;

	//the files go to the selected directory
	CString sPath(Dlg.m_sName);
	HTREEITEM hItem = m_EffectTree.GetSelectedItem();
	while(hItem)
	{
		CString sItem = m_EffectTree.GetItemText(hItem);
		sPath = sItem + '\\' + sPath;
		hItem = m_EffectTree.GetParentItem(hItem);
	}
	sPath = GetProject()->m_BaseProjectDir + '\\' + sPath;

	CString sDescription = sPath + ".txt";
	CString sPreview = sPath + ".bmp";
	SaveDescription(sDescription, Dlg.m_sDescription);
	CopyPreview(Dlg.m_sPreview, sPreview);

	PopulateList();
}

void CSpecialEffectDlg::OnAddEffectAtMarker()
{
	int nItem = m_EffectList.GetNextItem( -1, LVNI_SELECTED );
	if(nItem == -1)
		return;

	CRegionDoc* pDoc = GetActiveRegionDoc();
	if(!pDoc)
		return;

	CEditRegion* pRegion = pDoc->GetRegion();
	CBaseEditObj* pObject = pDoc->AddObject("SpecialFX", pRegion->GetMarker());
	pDoc->BindNode(pObject, pRegion->GetActiveParentNode());

	CString sName = m_EffectList.GetItemText(nItem, 0);
	CBaseProp* pProp = pObject->GetPropertyList()->GetProp("FxName", FALSE);
	if(pProp && (pProp->m_Type == LT_PT_STRING))
		((CStringProp*)pProp)->SetString(sName);

	pDoc->SelectNode(pObject);
}

void CSpecialEffectDlg::OnEditEffect()
{
	CString sFullName;
	CString sEffectName;

	if(GetSelectedEffectNames(sFullName, sEffectName))
	{
		if(EditDescription(sFullName, sEffectName))
		{
			UpdateDescription();
			UpdateThumbnails();
			UpdatePreview();
		}
	}
}
