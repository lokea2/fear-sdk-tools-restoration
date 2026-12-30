//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// OcclusionDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "occlusiondlg.h"
#include "editprojectmgr.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "projectbar.h"
#include "resnewdir.h"
#include "simplesplitter.h"
#include "filefilter.h"
#include "classbind.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


/////////////////////////////////////////////////////////////////////////////
// COcclusionDlg dialog


COcclusionDlg::COcclusionDlg()
{
	//{{AFX_DATA_INIT(COcclusionDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT

	m_pIconList=NULL;
	m_pIconList2=NULL;
	m_pSplitter=NULL;

	InitBaseRezDlg("wav", NULL, &m_OcclusionList, RESTYPE_SOUND);

	m_nNumRecords = 0;
}

COcclusionDlg::~COcclusionDlg()
{
	if (m_pIconList)
	{
		delete m_pIconList;
	}
	if (m_pIconList2)
	{
		delete m_pIconList2;
	}
	if (m_pSplitter)
	{
		delete m_pSplitter;
		m_pSplitter=NULL;
	}
}

void COcclusionDlg::DoDataExchange(CDataExchange* pDX)
{
	//{{AFX_DATA_MAP(COcclusionDlg)
	DDX_Control(pDX, IDC_BASEREZ_TREE, m_OcclusionTree);
	DDX_Control(pDX, IDC_BASEREZ_LIST, m_OcclusionList);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(COcclusionDlg, CMRCSizeDialogBar)
	//{{AFX_MSG_MAP(COcclusionDlg)
	ON_WM_CONTEXTMENU()
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_NOTIFY(TVN_SELCHANGED, IDC_BASEREZ_TREE, OnSelchangedDirectory)
	ON_NOTIFY( NM_DBLCLK, IDC_BASEREZ_LIST, OnDblClickOcclusion )
	ON_NOTIFY(TVN_ITEMEXPANDED, IDC_BASEREZ_TREE, OnItemexpandedDirectory)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_BASEREZ_LIST, OnItemChanged)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// COcclusionDlg message handlers

BOOL COcclusionDlg::OnInitDialogBar() 
{
	CBaseRezDlg::OnInitDialogBar();
	
	// TODO: Add extra initialization here
	char szSysPath[MAX_PATH];
	char szIconDLL[MAX_PATH];

	GetSystemDirectory(szSysPath,MAX_PATH);
	LTSNPrintF(szIconDLL,LTARRAYSIZE(szIconDLL),"%s\\shell32.dll",szSysPath);

	if (m_pIconList)
	{
		delete m_pIconList;
	}
	if (m_pIconList2)
	{
		delete m_pIconList2;
	}
	m_pIconList = new CImageList;
	m_pIconList2 = new CImageList;

	//tree control image list
	m_pIconList->Create(16,16,ILC_COLOR24|ILC_MASK,10,5);
	m_pIconList->SetBkColor(GetSysColor(COLOR_WINDOW));

	SHFILEINFO info = { 0 };
	SHGetFileInfo("C:\\Windows",FILE_ATTRIBUTE_DIRECTORY,&info,sizeof(info),SHGFI_ICON|SHGFI_SMALLICON|SHGFI_USEFILEATTRIBUTES);
	m_pIconList->Add(info.hIcon);	//closed folder
	SHGetFileInfo("C:\\Windows",FILE_ATTRIBUTE_DIRECTORY,&info,sizeof(info),SHGFI_ICON|SHGFI_SMALLICON|SHGFI_OPENICON|SHGFI_USEFILEATTRIBUTES);
	m_pIconList->Add(info.hIcon);	//open folder
	m_OcclusionTree.SetImageList(m_pIconList,TVSIL_NORMAL);

	//list control image list
	m_pIconList2->Create(16,16,ILC_COLOR24|ILC_MASK,10,5);
	m_pIconList2->SetBkColor(GetSysColor(COLOR_WINDOW));
	m_pIconList2->Add(AfxGetApp()->LoadIcon(IDI_SOUNDS_TAB_ICON));
	m_OcclusionList.SetImageList(m_pIconList2,LVSIL_SMALL);
	
	CRect rect;
	m_OcclusionList.GetClientRect( &rect );

	m_OcclusionList.InsertColumn(0,"Name",LVCFMT_LEFT,(rect.Width()-35)/3,-1);
	m_OcclusionList.InsertColumn(1,"Description",LVCFMT_RIGHT,(rect.Width()-35)/3,-1);
	m_OcclusionList.InsertColumn(2,"Color",LVCFMT_LEFT,(rect.Width()-35)/3,-1);

	m_pSplitter = CreateSimpleSplitter(&m_OcclusionTree,&m_OcclusionList,SSS_NOEDGE|SSS_CLIPCHILDREN);
	m_pSplitter->SetSize(4);
	m_pSplitter->SetRatio(0.0f);
	LoadLayout();

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void COcclusionDlg::OnContextMenu(CWnd* pWnd, CPoint point) 
{
}

void COcclusionDlg::OnDestroy() 
{
	SaveLayout();
	CBaseRezDlg::OnDestroy();
}

void COcclusionDlg::SaveLayout()
{
	if (m_pSplitter)
	{
		float fRatio = m_pSplitter->GetRatio();
		AfxGetApp()->WriteProfileBinary("ProjectBars\\Sound", "Splitters", (LPBYTE)&fRatio, sizeof(fRatio));
	}
}

void COcclusionDlg::LoadLayout()
{
	if (m_pSplitter)
	{
		BYTE* pData = NULL;
		UINT nSize = 0;
		if (AfxGetApp()->GetProfileBinary("ProjectBars\\Sound", "Splitters", &pData, &nSize) && nSize >= sizeof(float))
			m_pSplitter->SetRatio(*(float*)pData);
		if (pData)
			delete [] pData;
	}

	RepositionControls();
}

void COcclusionDlg::OnSize(UINT nType, int cx, int cy)
{
	CBaseRezDlg::OnSize(nType, cx, cy);

	RepositionControls();
}

void COcclusionDlg::RepositionControls()
{
	CBaseRezDlg::RepositionControls();

	if (::IsWindow(m_OcclusionTree.GetSafeHwnd()))
	{
		CRect rect;
		GetClientRect(&rect);
		m_pSplitter->RecalcLayout(&rect, NULL);
	}
}

void COcclusionDlg::PopulateList()
{
	if( m_OcclusionList.GetItemCount() == 0 )
	{
		for( uint32 nCurrRecord = 0; nCurrRecord < m_nNumRecords; nCurrRecord++ )
		{
			m_OcclusionList.InsertItem( nCurrRecord, m_Records[nCurrRecord].pcName );
			m_OcclusionList.SetItemText( nCurrRecord, 1, m_Records[nCurrRecord].pcDescription );
		}
	}

	m_OcclusionList.GetItemCount();
}

// Shows an open folder for the expanded directories
void COcclusionDlg::OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	*pResult = 0;

	switch(pNMTreeView->action)
	{
	case TVE_COLLAPSE:
		m_OcclusionTree.SetItem(pNMTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 0, 0, 0, 0, 0);
		break;

	case TVE_EXPAND:
		m_OcclusionTree.SetItem(pNMTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 1, 1, 0, 0, 0);
		break;
	}
}

void COcclusionDlg::OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here
//	LPPOINT lpPoint=new POINT;
//	UINT* pnFlags=new UINT;
	DDirIdent *pIdent;

//	GetCursorPos(lpPoint);
//	m_OcclusionTree.ScreenToClient(lpPoint);
//	HTREEITEM hItem=m_OcclusionTree.HitTest(*lpPoint,pnFlags);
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

void COcclusionDlg::OnDblClickOcclusion( NMHDR * pNMHDR, LRESULT * pResult )
{
	*pResult = 0;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	COcclusionDlg::DoImportOperation
//
//	PURPOSE:
//
// ----------------------------------------------------------------------- //

BOOL COcclusionDlg::DoImportOperation()
{
	CString			importExt, sFileName;
	CString			pathName, targetFilename, tempStr, relativeTargetFilename;

	POSITION		pos;
	char			fileTitle[256];
	char			fileName[256], fileExt[256];
	
	int				status;

	char szTemp[MAX_PATH];
	CAbstractIO* pFile = NULL;
	WORD width, height,nMipMaps; 
	int dummy[4]; 


	// If no directory is selected, then we can't import anything.
	if(!IsDirectorySelected())
		return FALSE;

	// The import is switched off. (The program only shows that there was such a block, not what was in it.)
	if(FALSE)
	{
		importExt.LoadString( IDS_TEXTURE_EXTENSION );
	}

	return FALSE;
}

// Asks the game code for the records and fills the list
BOOL COcclusionDlg::UpdateListing()
{
	DEditGetOcclusionInfoFunc* pfnGetInfo = (DEditGetOcclusionInfoFunc*)cb_GetFunctionPointer( GetProject()->m_hModule, "DEditGetOcclusionInfo" );
	if( pfnGetInfo )
	{
		m_nNumRecords = 0;
		pfnGetInfo( m_Records, &m_nNumRecords, OCCLUSION_MAX_OCCLUSION_TYPES, OCCLUSION_STRING_MAXLENGTH );

		PopulateList();
		return TRUE;
	}

	return FALSE;
}

// Finds an occlusion record and selects it. Returns false if there is none with the name
bool COcclusionDlg::SelectOcclusion(const char* pszName)
{
	bool bFound = false;

	for( uint32 nCurrItem = 0; nCurrItem < (uint32)m_OcclusionList.GetItemCount(); nCurrItem++ )
	{
		if( m_OcclusionList.GetItemText( nCurrItem, 0 ).CompareNoCase( pszName ) == 0 )
		{
			m_OcclusionList.SetSelectionMark( nCurrItem );
			m_OcclusionList.SetItemState( nCurrItem, LVIS_SELECTED, LVIS_SELECTED );
			m_OcclusionList.EnsureVisible( nCurrItem, FALSE );
			bFound = true;
		}
		else
		{
			m_OcclusionList.SetItemState( nCurrItem, 0, LVIS_SELECTED );
		}
	}

	return bFound;
}

// The selected record is the one that is applied to polygons
void COcclusionDlg::OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	POSITION Pos = m_OcclusionList.GetFirstSelectedItemPosition();

	char szName[OCCLUSION_STRING_MAXLENGTH];
	szName[0] = '\0';

	if( Pos )
	{
		int nItem = m_OcclusionList.GetNextSelectedItem( Pos );
		m_OcclusionList.GetItemText( nItem, 0, szName, OCCLUSION_STRING_MAXLENGTH );
	}

	GetProjectBar()->SetCurOcclusion( szName );
}
