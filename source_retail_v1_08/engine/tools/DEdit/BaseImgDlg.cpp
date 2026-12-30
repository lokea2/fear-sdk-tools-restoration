// BaseImgDlg.cpp : implementation file
//

#include "bdefs.h"
#include "baseimgdlg.h"
#include "ltstrutils.h"
#include "ThumbnailListCtrl.h"
#include <algorithm>
#include <vector>


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define IMAGE_SIZE		32

/////////////////////////////////////////////////////////////////////////////
// CBaseImgDlg dialog


static const float kDefaultPaneHeight = 1.0f / 3.0f;
static std::vector<CBaseImgDlg*> g_ImageDialogs;
static uint32 g_nNextDialog;

CBaseImgDlg::CBaseImgDlg()
{
	m_pListCtrl = NULL;
	m_pTreeIcons = NULL;
	m_pListIcons = NULL;
	m_pStateIcons = NULL;
	m_hFont = NULL;
	m_nNextThumbnail = 0;
	m_pTreeSplitter = NULL;
	m_pPreviewSplitter = NULL;
	m_nDefaultIcon = 0;
	m_bShowThumbnails = true;

	m_fTreeTop = 0.0f;
	m_fTreeHeight = kDefaultPaneHeight;
	m_fListTop = m_fTreeTop + m_fTreeHeight;
	m_fListHeight = kDefaultPaneHeight;
	m_fPreviewTop = m_fListTop + m_fListHeight;
	m_fPreviewHeight = kDefaultPaneHeight;
	g_ImageDialogs.push_back(this);
}

CBaseImgDlg::~CBaseImgDlg()
{
	std::vector<CBaseImgDlg*>::iterator it = std::find(g_ImageDialogs.begin(), g_ImageDialogs.end(), this);
	if(it != g_ImageDialogs.end())
		g_ImageDialogs.erase(it);

	delete m_pTreeIcons;
	delete m_pListIcons;
	delete m_pStateIcons;
	if(m_pTreeSplitter)
	{
		delete m_pTreeSplitter;
		m_pTreeSplitter = NULL;
	}
	if(m_pPreviewSplitter)
	{
		delete m_pPreviewSplitter;
		m_pPreviewSplitter = NULL;
	}
	DeleteObject(m_hFont);
}

BEGIN_MESSAGE_MAP(CBaseImgDlg, CBaseRezDlg)
	//{{AFX_MSG_MAP(CBaseImgDlg)
	ON_WM_SIZE()
	ON_WM_PAINT()
	ON_WM_DESTROY()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTextureDlg message handlers

void CBaseImgDlg::InitBaseImgDlg(CListCtrl* pItemList, CTreeCtrl* pTree, CWnd* pPreview,
	uint32 nDefaultIcon)
{
	// Both controls are required, even when there is no separate preview window.
#line 117
	ASSERT(pItemList);
	ASSERT(pTree);

	m_pListCtrl = pItemList;
	m_nDefaultIcon = nDefaultIcon;
	CBaseRezDlg::OnInitDialogBar();

	char szSysPath[MAX_PATH];
	char szIconDLL[MAX_PATH];
	GetSystemDirectory(szSysPath, MAX_PATH);
	LTSNPrintF(szIconDLL, sizeof(szIconDLL), "%s\\shell32.dll", szSysPath);

	delete m_pTreeIcons;
	delete m_pListIcons;
	m_pTreeIcons = new CImageList;
	m_pListIcons = new CImageList;

	m_pTreeIcons->Create(16, 16, ILC_COLOR24 | ILC_MASK, 10, 5);
	m_pTreeIcons->SetBkColor(GetSysColor(COLOR_WINDOW));

	SHFILEINFO Info = {NULL};
	SHGetFileInfo("C:\\Windows", FILE_ATTRIBUTE_DIRECTORY, &Info, sizeof(Info),
		SHGFI_ICON | SHGFI_USEFILEATTRIBUTES | SHGFI_SMALLICON);
	m_pTreeIcons->Add(Info.hIcon);
	SHGetFileInfo("C:\\Windows", FILE_ATTRIBUTE_DIRECTORY, &Info, sizeof(Info),
		SHGFI_ICON | SHGFI_USEFILEATTRIBUTES | SHGFI_SMALLICON | SHGFI_OPENICON);
	m_pTreeIcons->Add(Info.hIcon);
	pTree->SetImageList(m_pTreeIcons, TVSIL_NORMAL);

	m_pListIcons->Create(IMAGE_SIZE, IMAGE_SIZE, ILC_COLOR24, 1, 1);
	m_pListIcons->SetBkColor(RGB(0, 128, 128));
	m_pListIcons->Add(AfxGetApp()->LoadIcon(m_nDefaultIcon));
	m_pListCtrl->SetImageList(m_pListIcons, LVSIL_SMALL);

	m_pStateIcons = new CImageList;
	m_pStateIcons->Create(3029, 7, 0, RGB(255, 0, 255));
	m_pStateIcons->SetBkColor(GetSysColor(COLOR_WINDOW));
	m_pListCtrl->SetImageList(m_pStateIcons, LVSIL_STATE);
	m_hList = m_pListCtrl->GetSafeHwnd();
	m_hListIcons = m_pListIcons->GetSafeHandle();

	CDC* pDC = GetDC();
	int nHeight = -MulDiv(10, pDC->GetDeviceCaps(LOGPIXELSY), 72);
	ReleaseDC(pDC);
	m_hFont = CreateFont(nHeight, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
		OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, "Ariel");

	m_pTreeSplitter = CreateSimpleSplitter(pTree, pItemList, 0x24);
	m_pTreeSplitter->SetSize(4);
	m_pTreeSplitter->SetRatio(0.5f);
	m_Layout.Insert(m_pTreeSplitter);

	if(pPreview && ::IsWindow(pPreview->GetSafeHwnd()))
	{
		m_pPreviewSplitter = CreateSimpleSplitter(pItemList, pPreview, 0x24);
		m_pPreviewSplitter->SetSize(4);
		m_pPreviewSplitter->SetRatio(0.5f);
		m_Layout.Insert(m_pPreviewSplitter);
	}

	m_Thumbnail.Create(IMAGE_SIZE, IMAGE_SIZE, 32);
	::SetStretchBltMode(m_Thumbnail.GetDC(), COLORONCOLOR);
}

void CBaseImgDlg::OnSize(UINT nType, int cx, int cy) 
{
	CMRCSizeDialogBar::OnSize(nType, cx, cy);
	
	// Reposition the controls
	RepositionControls();
}

/************************************************************************/
// This is called to reposition the controls
void CBaseImgDlg::RepositionControls()
{
	CRect Rect;
	GetClientRect(&Rect);
	if(::IsWindow(m_hWnd))
	{
		CRect ClientRect;
		GetClientRect(&ClientRect);
		m_Layout.RecalcLayout(&ClientRect);
	}
	m_ImageRect = Rect;
}

void CBaseImgDlg::OnPaint() 
{
	CPaintDC dc(this);
}

void CBaseImgDlg::OnDestroy()
{
	SaveLayout();
	if(m_pTreeIcons)
	{
		delete m_pTreeIcons;
		m_pTreeIcons = NULL;
	}
	if(m_pListIcons)
	{
		delete m_pListIcons;
		m_pListIcons = NULL;
	}
	CBaseRezDlg::OnDestroy();
}

void CBaseImgDlg::PopulateList()
{
	m_nNextThumbnail = 0;
	ImageList_SetImageCount(m_hListIcons, 0);
	ImageList_AddIcon(m_hListIcons, AfxGetApp()->LoadIcon(m_nDefaultIcon));
	CBaseRezDlg::PopulateList();
}

void CBaseImgDlg::DoShowThumbnails(bool bShow)
{
	m_bShowThumbnails = bShow;
	PopulateList();
}

bool CBaseImgDlg::UpdateThumbnails()
{
	if(m_pListCtrl)
		m_nNextThumbnail = 0;
	return true;
}

bool CBaseImgDlg::UpdateNextThumbnail()
{
	if(g_nNextDialog >= g_ImageDialogs.size())
		g_nNextDialog = 0;

	bool bUpdated = false;
	for(uint32 nDialogs = g_ImageDialogs.size(); nDialogs; --nDialogs)
	{
		if(g_ImageDialogs[g_nNextDialog]->UpdateThumbnail())
		{
			bUpdated = true;
			break;
		}
		if(++g_nNextDialog >= g_ImageDialogs.size())
			g_nNextDialog = 0;
	}
	++g_nNextDialog;
	return bUpdated;
}

bool CBaseImgDlg::UpdateThumbnail()
{
	if(!m_pListCtrl)
		return false;

	int nItemCount = ListView_GetItemCount(m_hList);
	if(m_nNextThumbnail >= nItemCount)
		return false;

	int nIcon = 0;
	LVITEM Item = {0};
	Item.mask = LVIF_IMAGE;
	Item.iItem = m_nNextThumbnail;
	m_pListCtrl->GetItem(&Item);
	if(m_bShowThumbnails)
	{
		CRect Rect(0, 0, m_Thumbnail.GetBitmap().bmWidth, m_Thumbnail.GetBitmap().bmHeight);
		::FillRect(m_Thumbnail.GetDC(), &Rect, (HBRUSH)GetStockObject(BLACK_BRUSH));
		if(RenderIcon(m_Thumbnail.GetDC(), 0, IMAGE_SIZE, m_nNextThumbnail))
		{
			HBITMAP hBitmap = m_Thumbnail.DetachBitmap();
			if(Item.iImage > 0)
			{
				ImageList_Replace(m_hListIcons, Item.iImage, hBitmap, NULL);
				nIcon = Item.iImage;
			}
			else
				nIcon = ImageList_Add(m_hListIcons, hBitmap, NULL);
			m_Thumbnail.AttachBitmap();
		}
	}

	m_pListCtrl->SetItem(m_nNextThumbnail, 0, LVIF_IMAGE, NULL, nIcon, 0, 0, 0);
	UpdateListItemText(m_nNextThumbnail);
	m_pListCtrl->RedrawItems(m_nNextThumbnail, m_nNextThumbnail);
	++m_nNextThumbnail;
	return true;
}
