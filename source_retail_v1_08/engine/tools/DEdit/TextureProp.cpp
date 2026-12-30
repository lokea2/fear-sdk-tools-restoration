// TextureProp.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "textureprop.h"
#include "ddsfile.h"
#include "iltinstream.h"

extern ILTInStream* OpenInFile(const char* pszFilename);

// The preview works with this format
static const CTexPixelFormat s_PreviewFormat = CTexPixelFormat::ARGB8888();

// The largest size of a pixel in the preview
#define MAX_TEXTURE_ZOOM	8

// The smallest size of the window
int s_nMinWidth = 500;
int s_nMinHeight = 442;

// The section of the registry
#define TEXTUREPROP_SECTION	"Dialogs\\TextureProp"

/////////////////////////////////////////////////////////////////////////////
// CTextureProp dialog


CTextureProp::CTextureProp(CWnd* pParent /*=NULL*/)
	: CDialog(CTextureProp::IDD, pParent)
{
	//{{AFX_DATA_INIT(CTextureProp)
	//}}AFX_DATA_INIT

	m_ChangeFlags = 0;
	m_bAllowChange = FALSE;
	m_nMipMap = 0;
	m_nSlice = 0;
	m_nChannel = 0;
	m_nNumMipMaps = 1;
	m_nNumSlices = 1;
	m_nZoom = 1;
}

CTextureProp::~CTextureProp()
{
}


void CTextureProp::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CTextureProp)
	DDX_Radio(pDX, IDC_TEXTURE_CHANNEL_COLOR, m_nChannel);
	DDX_Control(pDX, IDC_TEXTUREPROP_SIZEGRIP, m_SizeGrip);
	DDX_Control(pDX, IDC_TEXTURE_PREVIEW, m_Preview);
	DDX_Control(pDX, IDOK, m_OK);
	DDX_Control(pDX, IDCANCEL, m_Cancel);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CTextureProp, CDialog)
	//{{AFX_MSG_MAP(CTextureProp)
	ON_BN_CLICKED(IDC_FORMAT_32BIT, OnFormat32bit)
	ON_BN_CLICKED(IDC_FORMAT_DXT1, OnFormatDxt1)
	ON_BN_CLICKED(IDC_FORMAT_DXT3, OnFormatDxt3)
	ON_BN_CLICKED(IDC_FORMAT_DXT5, OnFormatDxt5)
	ON_BN_CLICKED(IDC_TEXTURE_CHANNEL_COLOR, OnChannelChange)
	ON_BN_CLICKED(IDC_TEXTURE_CHANNEL_RED, OnChannelChange)
	ON_BN_CLICKED(IDC_TEXTURE_CHANNEL_GREEN, OnChannelChange)
	ON_BN_CLICKED(IDC_TEXTURE_CHANNEL_BLUE, OnChannelChange)
	ON_BN_CLICKED(IDC_TEXTURE_CHANNEL_ALPHA, OnChannelChange)
	ON_NOTIFY(UDN_DELTAPOS, IDC_TEXTURE_MIPMAP_SPIN, OnDeltaposMipMap)
	ON_NOTIFY(UDN_DELTAPOS, IDC_TEXTURE_SLICE_SPIN, OnDeltaposSlice)
	ON_NOTIFY(UDN_DELTAPOS, IDC_TEXTURE_ZOOM_SPIN, OnDeltaposZoom)
	ON_WM_SIZE()
	ON_WM_MOUSEWHEEL()
	ON_WM_SIZING()
	ON_WM_DESTROY()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTextureProp message handlers

void CTextureProp::OnChannelChange()
{
	UpdateData(TRUE);
	m_Preview.SetTexture(&m_Texture, m_nChannel, m_nSlice, m_nMipMap, m_nZoom);
}

void CTextureProp::UpdateMemorySize()
{
	uint32 nMemory = m_Texture.CalcMemorySize(0, &m_Format) / 1024;

	CString sMemory;
	sMemory.Format("%d", nMemory);
	GetDlgItem(IDC_TEXTURE_MEMORY)->SetWindowText(sMemory);
}

void CTextureProp::SetCheckBox(UINT id, BOOL bCheck)
{
	CButton* pButton = (CButton*)GetDlgItem(id);
	if(pButton)
		pButton->SetCheck(bCheck);
}

void CTextureProp::SetupFormat()
{
	ETexPixelType eType = m_Format.m_eType;
	SetCheckBox(IDC_FORMAT_32BIT, eType == eTexPixel_RGB);
	SetCheckBox(IDC_FORMAT_DXT1, m_Format == CTexPixelFormat::DXT1());
	SetCheckBox(IDC_FORMAT_DXT3, m_Format == CTexPixelFormat::DXT3());
	SetCheckBox(IDC_FORMAT_DXT5, m_Format == CTexPixelFormat::DXT5());
}

void CTextureProp::SetChange(DWORD id, DWORD flag)
{
	if(!m_bAllowChange)
		return;

	if(!(m_ChangeFlags & flag))
	{
		m_ChangeFlags |= flag;

		CWnd* pWnd = GetDlgItem(id);
		if(pWnd)
		{
			char szText[256], szNewText[256];
			pWnd->GetWindowText(szText, sizeof(szText));
			LTSNPrintF(szNewText, sizeof(szNewText), "* %s", szText);
			pWnd->SetWindowText(szNewText);
		}
	}
}

void CTextureProp::RepositionControls(int nWidth, int nHeight)
{
	CRect rect;

	if(::IsWindow(m_SizeGrip))
	{
		m_SizeGrip.GetWindowRect(&rect);
		m_SizeGrip.SetWindowPos(NULL, nWidth - rect.Width(), nHeight - rect.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_SizeGrip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}

	if(::IsWindow(m_OK))
	{
		m_OK.GetWindowRect(&rect);
		ScreenToClient(&rect);
		m_OK.SetWindowPos(NULL, nWidth - rect.Width() - 92, nHeight - rect.Height() - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_Cancel))
	{
		m_Cancel.GetWindowRect(&rect);
		ScreenToClient(&rect);
		m_Cancel.SetWindowPos(NULL, nWidth - rect.Width() - 8, nHeight - rect.Height() - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_Preview))
	{
		m_Preview.GetWindowRect(&rect);
		ScreenToClient(&rect);
		m_Preview.SetWindowPos(NULL, 0, 0, nWidth - rect.left - 10, nHeight - rect.top - 46, SWP_NOMOVE | SWP_NOZORDER);
	}
}















































































































































































































































































































void CTextureProp::Load()
{
	CWinApp* pApp = AfxGetApp();
	LTASSERT(pApp, __FUNCTION__);
	if(!pApp)
		return;

	CRect rect;
	GetWindowRect(&rect);
	rect.left	= pApp->GetProfileInt(TEXTUREPROP_SECTION, "Window.Left", rect.left);
	rect.right	= pApp->GetProfileInt(TEXTUREPROP_SECTION, "Window.Right", rect.right);
	rect.top	= pApp->GetProfileInt(TEXTUREPROP_SECTION, "Window.Top", rect.top);
	rect.bottom	= pApp->GetProfileInt(TEXTUREPROP_SECTION, "Window.Bottom", rect.bottom);
	SetWindowPos(NULL, rect.left, rect.top, rect.Width(), rect.Height(), SWP_NOZORDER);

	if(pApp->GetProfileInt(TEXTUREPROP_SECTION, "Zoomed", FALSE))
		ShowWindow(SW_SHOWMAXIMIZED);
}





void CTextureProp::Save()
{
	CWinApp* pApp = AfxGetApp();
	LTASSERT(pApp, __FUNCTION__);
	if(!pApp)
		return;

	CRect rect;
	GetWindowRect(&rect);

	if(!IsZoomed() && !IsIconic())
	{
		pApp->WriteProfileInt(TEXTUREPROP_SECTION, "Window.Left", rect.left);
		pApp->WriteProfileInt(TEXTUREPROP_SECTION, "Window.Right", rect.right);
		pApp->WriteProfileInt(TEXTUREPROP_SECTION, "Window.Top", rect.top);
		pApp->WriteProfileInt(TEXTUREPROP_SECTION, "Window.Bottom", rect.bottom);
	}

	if(!IsIconic())
		pApp->WriteProfileInt(TEXTUREPROP_SECTION, "Zoomed", IsZoomed() == TRUE);
}

void CTextureProp::OnDestroy()
{
	Save();
	CDialog::OnDestroy();
}

BOOL CTextureProp::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Add the name of the file to the title
	char szName[512], szExt[128];
	_splitpath(m_sFileName, NULL, NULL, szName, szExt);

	CString sTitle;
	GetWindowText(sTitle);
	sTitle += " - ";
	sTitle += szName;
	sTitle += szExt;
	SetWindowText(sTitle);

	m_SizeGrip.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_OK.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Cancel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);

	m_bAllowChange = TRUE;

	SetWindowPos(NULL, 0, 0, s_nMinWidth, s_nMinHeight, SWP_NOMOVE | SWP_NOZORDER);
	CenterWindow();

	// Load the texture
	uint32 nWidth = 0;
	uint32 nHeight = 0;
	if(!m_sFileName.IsEmpty())
	{
		ILTInStream* pFile = OpenInFile(m_sFileName);
		if(pFile)
		{
			if(LoadDDS(*pFile, m_Texture))
			{
				m_Format = m_Texture.GetFormat();
				m_Texture.GetDimensions(nWidth, nHeight, m_nNumSlices, m_nNumMipMaps);
				ConvertTexture(m_Texture, s_PreviewFormat);
			}
			pFile->Release();
		}
	}

	SetupFormat();
	UpdateMemorySize();

	m_nChannel = 0;
	((CButton*)GetDlgItem(IDC_TEXTURE_CHANNEL_COLOR))->SetCheck(TRUE);

	CString sText;
	sText.Format("%d", m_nMipMap + 1);
	GetDlgItem(IDC_TEXTURE_MIPMAP)->SetWindowText(sText);
	sText.Format("%d", m_nSlice + 1);
	GetDlgItem(IDC_TEXTURE_SLICE)->SetWindowText(sText);
	sText.Format("%d", m_nZoom);
	GetDlgItem(IDC_TEXTURE_ZOOM)->SetWindowText(sText);
	sText.Format("%d", m_nNumMipMaps);
	GetDlgItem(IDC_TEXTURE_NUM_MIPMAPS)->SetWindowText(sText);
	sText.Format("%d", m_nNumSlices);
	GetDlgItem(IDC_TEXTURE_NUM_SLICES)->SetWindowText(sText);
	sText.Format("%d x %d", nWidth, nHeight);
	GetDlgItem(IDC_TEXTURE_RESOLUTION)->SetWindowText(sText);

	Load();

	CRect rect;
	GetClientRect(&rect);
	RepositionControls(rect.Width(), rect.Height());

	m_Preview.SetTexture(&m_Texture, m_nChannel, m_nSlice, m_nMipMap, m_nZoom);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CTextureProp::OnDeltaposMipMap(NMHDR* pNMHDR, LRESULT* pResult)
{
	int nDelta = ((NM_UPDOWN*)pNMHDR)->iDelta;
	int nNewMipMap = LTMAX(0, LTMIN((int)m_nNumMipMaps - 1, (int)m_nMipMap - nDelta));
	if(nNewMipMap != m_nMipMap)
	{
		*pResult = 0;
		m_nMipMap = nNewMipMap;

		CString sText;
		sText.Format("%d", m_nMipMap + 1);
		GetDlgItem(IDC_TEXTURE_MIPMAP)->SetWindowText(sText);

		m_Preview.SetTexture(&m_Texture, m_nChannel, m_nSlice, m_nMipMap, m_nZoom);
		return;
	}

	*pResult = 1;
}

void CTextureProp::OnDeltaposSlice(NMHDR* pNMHDR, LRESULT* pResult)
{
	int nDelta = ((NM_UPDOWN*)pNMHDR)->iDelta;
	int nNewSlice = LTMAX(0, LTMIN((int)m_nNumSlices - 1, (int)m_nSlice - nDelta));
	if(nNewSlice != m_nSlice)
	{
		*pResult = 0;
		m_nSlice = nNewSlice;

		CString sText;
		sText.Format("%d", m_nSlice + 1);
		GetDlgItem(IDC_TEXTURE_SLICE)->SetWindowText(sText);

		m_Preview.SetTexture(&m_Texture, m_nChannel, m_nSlice, m_nMipMap, m_nZoom);
		return;
	}

	*pResult = 1;
}

void CTextureProp::OnDeltaposZoom(NMHDR* pNMHDR, LRESULT* pResult)
{
	int nDelta = ((NM_UPDOWN*)pNMHDR)->iDelta;
	uint32 nNewZoom = LTMAX((uint32)1, LTMIN(MAX_TEXTURE_ZOOM, m_nZoom - nDelta));
	if(nNewZoom != m_nZoom)
	{
		*pResult = 0;
		m_nZoom = nNewZoom;

		CString sText;
		sText.Format("%d", m_nZoom);
		GetDlgItem(IDC_TEXTURE_ZOOM)->SetWindowText(sText);

		m_Preview.SetTexture(&m_Texture, m_nChannel, m_nSlice, m_nMipMap, m_nZoom);
		return;
	}

	*pResult = 1;
}

void CTextureProp::SetFormat(const CTexPixelFormat& Format)
{
	m_Format = Format;

	SetChange(IDC_DATAFORMAT, TPROP_DATAFORMAT);
	SetupFormat();
	UpdateMemorySize();

	// Show how the texture looks in the new format
	ConvertTexture(m_Texture, m_Format);
	ConvertTexture(m_Texture, s_PreviewFormat);

	// The number of mipmaps can be different now
	uint32 nWidth, nHeight;
	m_Texture.GetDimensions(nWidth, nHeight, m_nNumSlices, m_nNumMipMaps);

	CString sText;
	sText.Format("%d", m_nNumMipMaps);
	GetDlgItem(IDC_TEXTURE_NUM_MIPMAPS)->SetWindowText(sText);
	sText.Format("%d", m_nNumSlices);
	GetDlgItem(IDC_TEXTURE_NUM_SLICES)->SetWindowText(sText);
	sText.Format("%d x %d", nWidth, nHeight);
	GetDlgItem(IDC_TEXTURE_RESOLUTION)->SetWindowText(sText);

	m_nMipMap = LTMIN(m_nMipMap, m_nNumMipMaps - 1);
	m_nSlice = LTMIN(m_nSlice, m_nNumSlices - 1);

	sText.Format("%d", m_nMipMap + 1);
	GetDlgItem(IDC_TEXTURE_MIPMAP)->SetWindowText(sText);
	sText.Format("%d", m_nSlice + 1);
	GetDlgItem(IDC_TEXTURE_SLICE)->SetWindowText(sText);

	m_Preview.SetTexture(&m_Texture, m_nChannel, m_nSlice, m_nMipMap, m_nZoom);
}

void CTextureProp::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

void CTextureProp::OnSizing(UINT nSide, LPRECT lpRect)
{
	CDialog::OnSizing(nSide, lpRect);

	// Keep the minimum size
	switch(nSide)
	{
	case WMSZ_LEFT:
		lpRect->left = LTMIN(lpRect->right - s_nMinWidth, lpRect->left);
		break;
	case WMSZ_RIGHT:
		lpRect->right = LTMAX(lpRect->left + s_nMinWidth, lpRect->right);
		break;
	case WMSZ_TOP:
		lpRect->top = LTMIN(lpRect->bottom - s_nMinHeight, lpRect->top);
		break;
	case WMSZ_TOPLEFT:
		lpRect->top = LTMIN(lpRect->bottom - s_nMinHeight, lpRect->top);
		lpRect->left = LTMIN(lpRect->right - s_nMinWidth, lpRect->left);
		break;
	case WMSZ_TOPRIGHT:
		lpRect->top = LTMIN(lpRect->bottom - s_nMinHeight, lpRect->top);
		lpRect->right = LTMAX(lpRect->left + s_nMinWidth, lpRect->right);
		break;
	case WMSZ_BOTTOM:
		lpRect->bottom = LTMAX(lpRect->top + s_nMinHeight, lpRect->bottom);
		break;
	case WMSZ_BOTTOMLEFT:
		lpRect->left = LTMIN(lpRect->right - s_nMinWidth, lpRect->left);
		lpRect->bottom = LTMAX(lpRect->top + s_nMinHeight, lpRect->bottom);
		break;
	case WMSZ_BOTTOMRIGHT:
		lpRect->right = LTMAX(lpRect->left + s_nMinWidth, lpRect->right);
		lpRect->bottom = LTMAX(lpRect->top + s_nMinHeight, lpRect->bottom);
		break;
	}
}

BOOL CTextureProp::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	int nDelta = (zDelta >= 0) ? 1 : -1;

	uint32 nNewZoom = LTMAX((uint32)1, LTMIN(MAX_TEXTURE_ZOOM, m_nZoom + nDelta));
	if(nNewZoom != m_nZoom)
	{
		m_nZoom = nNewZoom;

		CString sText;
		sText.Format("%d", m_nZoom);
		GetDlgItem(IDC_TEXTURE_ZOOM)->SetWindowText(sText);

		m_Preview.SetTexture(&m_Texture, m_nChannel, m_nSlice, m_nMipMap, m_nZoom);
	}

	return CDialog::OnMouseWheel(nFlags, zDelta, pt);
}

void CTextureProp::OnFormat32bit()
{
	SetFormat(CTexPixelFormat::ARGB8888());
}

void CTextureProp::OnFormatDxt1()
{
	SetFormat(CTexPixelFormat::DXT1());
}

void CTextureProp::OnFormatDxt3()
{
	SetFormat(CTexPixelFormat::DXT3());
}

void CTextureProp::OnFormatDxt5()
{
	SetFormat(CTexPixelFormat::DXT5());
}
