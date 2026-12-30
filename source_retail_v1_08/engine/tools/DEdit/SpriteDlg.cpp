//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// SpriteDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "spritedlg.h"
#include "editprojectmgr.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "projectbar.h"
#include "resnewdir.h"
#include "texture.h"
#include "spriteeditdlg.h"
#include <time.h>

#define SPRITE_TIMER_ID			1001
#define SPRITE_TIMER_DELAY		100
#define MAX_PLAYBACK_RATE		10

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


/////////////////////////////////////////////////////////////////////////////
// CSpriteDlg dialog


CSpriteDlg::CSpriteDlg() :
	m_SpritePreview(0)
{
	//{{AFX_DATA_INIT(CSpriteDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT

	InitBaseRezDlg("TxAnm00", &m_SpriteTree, &m_SpriteList, RESTYPE_TEXANIM);
	LoadSprite(NULL);
}

CSpriteDlg::~CSpriteDlg()
{
}

void CSpriteDlg::DoDataExchange(CDataExchange* pDX)
{
	//{{AFX_DATA_MAP(CSpriteDlg)
	DDX_Control(pDX, IDC_BASEREZ_TREE, m_SpriteTree);
	DDX_Control(pDX, IDC_BASEREZ_LIST, m_SpriteList);
	DDX_Control(pDX, IDC_WORLD_PREVIEW, m_SpritePreview);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CSpriteDlg, CBaseImgDlg)
	//{{AFX_MSG_MAP(CSpriteDlg)
	ON_WM_CONTEXTMENU()
	ON_WM_SIZE()
	ON_WM_TIMER()
	ON_NOTIFY(TVN_SELCHANGED, IDC_BASEREZ_TREE, OnSelchangedDirectory)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_BASEREZ_LIST, OnListSelChanged)
	ON_NOTIFY( NM_DBLCLK, IDC_BASEREZ_LIST, OnDblClkSprite )
	ON_NOTIFY(TVN_ITEMEXPANDED, IDC_BASEREZ_TREE, OnItemexpandedDirectory)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSpriteDlg message handlers

BOOL CSpriteDlg::OnInitDialogBar() 
{
	CBaseRezDlg::OnInitDialogBar();
	InitBaseImgDlg((CListCtrl*)GetDlgItem(IDC_BASEREZ_LIST), (CTreeCtrl*)GetDlgItem(IDC_BASEREZ_TREE), GetDlgItem(IDC_WORLD_PREVIEW), IDI_SPRITES_TAB_ICON);

	CRect rect;
	m_SpriteList.GetClientRect( &rect );

	m_SpriteList.InsertColumn(0,"Name",LVCFMT_LEFT,(rect.Width()-35)/3,-1);
	m_SpriteList.InsertColumn(1,"Size",LVCFMT_RIGHT,(rect.Width()-35)/3,-1);
	m_SpriteList.InsertColumn(2,"Modified",LVCFMT_LEFT,(rect.Width()-35)/3,-1);

	SetTimer(SPRITE_TIMER_ID, SPRITE_TIMER_DELAY, NULL);

	m_SpritePreview.EnableFlags(CPreviewCtrl::PREVIEW_BUFFERED);

	LoadLayout();

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}


void CSpriteDlg::OnContextMenu(CWnd* pWnd, CPoint point) 
{
	CMenu menu;
	CMenu* pPopup;
	
	if(!GetProjectBar()->IsProjectOpen())
		return;

	if(pWnd->m_hWnd == m_SpriteTree.m_hWnd)
	{
		VERIFY(menu.LoadMenu(CG_IDR_POPUP_WORLDTREE));
		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);
	}
	else if(pWnd->m_hWnd == m_SpriteList.m_hWnd)
	{
		// Nothing active unless a directory is selected.
		if(!IsDirectorySelected())
			return;

		CPoint ClientPoint(point);
		m_SpriteList.ScreenToClient(&ClientPoint);

		VERIFY(menu.LoadMenu(CG_IDR_POPUP_SPRITE_DLG));

		pPopup = menu.GetSubMenu(0);
		ASSERT(pPopup != NULL);

		int nItem = m_SpriteList.HitTest(ClientPoint);
		if((nItem != -1) && (m_SpriteList.GetSelectedCount() == 1))
		{
			DFileIdent* pIdent = (DFileIdent*)m_SpriteList.GetItemData(nItem);
			if(pIdent)
				AppendSourceControlMenu(menu.GetSubMenu(0), pIdent);
		}
	}
	else
		return;

	pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, AfxGetMainWnd());	
}

void CSpriteDlg::OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult) 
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

void CSpriteDlg::OnDblClkSprite( NMHDR * pNMHDR, LRESULT * pResult )
{
	POINT point;
	UINT nFlags;
	DFileIdent *pIdent;
	int nItem;

	GetCursorPos(&point);
	m_SpriteList.ScreenToClient(&point);

	nItem = m_SpriteList.HitTest(point,&nFlags);

	if(nItem >= 0)
	{
		pIdent = (DFileIdent*)m_SpriteList.GetItemData(nItem);
		if(pIdent)
		{
			GetProjectBar()->EditSpriteFile(pIdent);

			// The file could have been changed
			LoadSprite(NULL);
			LoadSprite(pIdent);
		}
	}

	*pResult = 0;
}

void CSpriteDlg::RepositionControls()
{
	if( ::IsWindow(m_hWnd))
	{
		CBaseImgDlg::RepositionControls();

		// Adjust columns
		if (m_SpriteList)
		{
			CRect rect;
			m_SpriteList.GetClientRect( &rect );

			m_SpriteList.SetColumnWidth(0,(rect.Width())/3);
			m_SpriteList.SetColumnWidth(1,(rect.Width())/3);
			m_SpriteList.SetColumnWidth(2,(rect.Width())/3);
		}
	}		
}

//loads the animation to display
bool CSpriteDlg::LoadSprite(DFileIdent* pIdent)
{
	if(pIdent == m_pCurrSprite)
		return true;
	m_nCurrFrame = -1;
	m_pCurrSprite = pIdent;
	if(!pIdent)
	{
		m_nFrameRate = 1;
		m_Frames.clear();
	}
	else if(!LoadTextureAnim(pIdent->m_Filename, m_nFrameRate, m_Frames))
	{
		m_pCurrSprite = NULL;
		m_nFrameRate = 1;
		m_Frames.clear();
		return false;
	}
	return true;
}

//this must be overridden by a derived class to render the icon for the appropriate
//list item
void CSpriteDlg::PopulateList()
{
	CBaseImgDlg::PopulateList();
}

bool CSpriteDlg::RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem)
{
	//the icon is the first frame of the animation
	STextureAnim Anim;
	if(!LoadTextureAnim(((DFileIdent*)m_SpriteList.GetItemData(nItem))->m_Filename, Anim.m_nFlags, Anim.m_Frames))
		return false;

	if(Anim.m_Frames.size() == 0)
		return false;

	DFileIdent* pIdent;
	dfm_GetFileIdentifier(GetFileMgr(), Anim.m_Frames[0].c_str(), &pIdent);

	CTexture* pTexture = dib_GetDibTexture(pIdent);
	if(!pTexture)
		return false;

	CDib* pDib = pTexture->m_pDib;

	// Keep the proportions of the texture
	float fAspect = (float)pDib->GetWidth() / (float)pDib->GetHeight();

	uint32 nWidth = nImgSize;
	uint32 nHeight = nImgSize;
	if(fAspect < 1.0f)
		nWidth = (uint32)((float)nImgSize * fAspect);
	else if(fAspect > 1.0f)
		nHeight = (uint32)((float)nImgSize * (1.0f / fAspect));

	uint32 nX = nXOff + (nImgSize - nWidth) / 2;
	uint32 nY = (nImgSize - nHeight) / 2;
	pDib->Blt(BlitTo, nX, nY, nWidth, nHeight);
	return true;
}

//displays the current frame of the selected animation
void CSpriteDlg::UpdatePreview()
{
	POSITION Pos = m_SpriteList.GetFirstSelectedItemPosition();
	if(!Pos)
		return;

	int nItem = m_SpriteList.GetNextSelectedItem(Pos);

	LoadSprite((DFileIdent*)m_SpriteList.GetItemData(nItem));
	uint32 nNumFrames = m_Frames.size();
	if(nNumFrames == 0)
		return;

	uint32 nFrameTime = CLOCKS_PER_SEC / LTMAX(1, (int)m_nFrameRate);
	uint32 nTime = clock();
	m_nCurrFrame = (nTime / nFrameTime) % m_Frames.size();

	const char* pszFrame = m_Frames[m_nCurrFrame].c_str();
	DFileIdent* pIdent;
	dfm_GetFileIdentifier(GetFileMgr(), pszFrame, &pIdent);
	if(!pIdent)
		return;

	CTexture* pTexture = dib_GetDibTexture(pIdent);
	if(!pTexture)
		return;

	char szTitle[MAX_PATH];
	CHelpers::ExtractNames(((DFileIdent*)m_SpriteList.GetItemData(nItem))->m_Filename, NULL, NULL, szTitle, NULL);

	CString sCaption;
	if(m_nFrameRate > MAX_PLAYBACK_RATE)
		sCaption.Format("%s FPS:%d (PB %d)", szTitle, m_nFrameRate, MAX_PLAYBACK_RATE);
	else
		sCaption.Format("%s FPS:%d", szTitle, m_nFrameRate);

	m_SpritePreview.SetCaption(sCaption);
	m_SpritePreview.SetBitmap(pTexture->m_pDib->GetBitmap());
}

void CSpriteDlg::OnTimer(UINT nIDEvent)
{
	if(nIDEvent != SPRITE_TIMER_ID)
		return;

	if(m_pCurrSprite && (m_Frames.size() != 0))
	{
		uint32 nFrameTime = CLOCKS_PER_SEC / LTMAX(1, (int)m_nFrameRate);
		uint32 nTime = clock();
		uint32 nFrame = (nTime / nFrameTime) % m_Frames.size();
		if(nFrame != m_nCurrFrame)
			UpdatePreview();
	}

	SetTimer(SPRITE_TIMER_ID, SPRITE_TIMER_DELAY, NULL);
}

void CSpriteDlg::OnListSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	UpdatePreview();
}

void CSpriteDlg::OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	NM_TREEVIEW* pTreeView = (NM_TREEVIEW*)pNMHDR;
	switch(pTreeView->action)
	{
	case TVE_COLLAPSE:
		m_SpriteTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 0, 0, 0, 0, 0);
		break;
	case TVE_EXPAND:
		m_SpriteTree.SetItem(pTreeView->itemNew.hItem, TVIF_IMAGE | TVIF_SELECTEDIMAGE, NULL, 1, 1, 0, 0, 0);
		break;
	}
}

void CSpriteDlg::SaveLayout()
{
	m_Layout.SaveSplitterState(AfxGetApp(), "ProjectBars\\Sprites", "Splitters");
}

void CSpriteDlg::LoadLayout()
{
	m_Layout.LoadSplitterState(AfxGetApp(), "ProjectBars\\Sprites", "Splitters");
	RepositionControls();
}
