// colorlbl.cpp : implementation file
// (The file is restored from the editor, the version of MRCEXT it belongs to was not at hand.)
//
// classes in this file
// CMRCColorLabel - a static control with a colored text or a DIB. Can also be used in the resource
//				  editor, as a user control with the class "CMRCColorLabel"

#include "mrcstafx.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

#define COLORLABEL_CLASS	_T("CMRCColorLabel")

#define SPLASH_TIMER_ID		1000

extern "C" LRESULT CALLBACK ColorLabelWndProc(HWND hWnd, UINT nMsg, WPARAM wParam, LPARAM lParam);

// the class is registered as soon as the module is loaded
BOOL CMRCColorLabel::m_bRegistered = CMRCColorLabel::Register();

/////////////////////////////////////////////////////////////////////////////
// CMRCColorLabel

CMRCColorLabel::CMRCColorLabel()
{
	m_foreground = RGB(0, 0, 0);
	m_background = RGB(255, 255, 255);
	m_pFont = NULL;
	m_pDib = NULL;
	m_pDibPal = NULL;
}


CMRCColorLabel::~CMRCColorLabel()
{
	delete m_pDib;
	delete m_pDibPal;
}


BEGIN_MESSAGE_MAP(CMRCColorLabel, CWnd)
	//{{AFX_MSG_MAP(CMRCColorLabel)
	ON_WM_PAINT()
	ON_WM_NCDESTROY()
	ON_WM_ERASEBKGND()
	ON_WM_CREATE()
	ON_WM_TIMER()
	ON_WM_QUERYNEWPALETTE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::Register()
// Register the window class, so that the control can be used in dialogs
//-----------------------------------------------------------------------------
{
	WNDCLASS wc;
	wc.style = CS_GLOBALCLASS | CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = ColorLabelWndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = NULL;
	wc.hIcon = NULL;
	wc.hCursor = ::LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = COLORLABEL_CLASS;

	return (::RegisterClass(&wc) != 0);
}


//-----------------------------------------------------------------------------
LRESULT CALLBACK ColorLabelWndProc(HWND hWnd, UINT nMsg, WPARAM wParam, LPARAM lParam)
// Window procedure of the class. Creates the C++ object for the controls of dialogs.
//-----------------------------------------------------------------------------
{
	if (nMsg != WM_NCCREATE)
		return ::DefWindowProc(hWnd, nMsg, wParam, lParam);

	// it already has an object if it was created with CWnd::Create()
	if (CWnd::FromHandlePermanent(hWnd) != NULL)
		return TRUE;

	CMRCColorLabel * pLabel = new CMRCColorLabel;
	return pLabel->SubclassWindow(hWnd);
}


//-----------------------------------------------------------------------------
WNDPROC* CMRCColorLabel::GetSuperWndProcAddr()
//-----------------------------------------------------------------------------
{
	static WNDPROC NEAR pfnSuper;
	return &pfnSuper;
}


//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::Create(LPCTSTR lpszText, DWORD dwStyle, RECT & rect, CWnd * pParent, UINT nID)
//-----------------------------------------------------------------------------
{
	return CWnd::Create(COLORLABEL_CLASS, lpszText, dwStyle, rect, pParent, nID);
}


//-----------------------------------------------------------------------------
int GetNumberSystemColors()
// returns the number of colors of the screen
//-----------------------------------------------------------------------------
{
	static int nColors = 0;

	if (nColors == 0)
	{
		HDC hDC = ::GetDC(NULL);
		int nBits = ::GetDeviceCaps(hDC, BITSPIXEL);
		if (nBits == 32)
			nBits = 30;					// so that it fits
		nColors = 1 << nBits;
		::ReleaseDC(NULL, hDC);
	}
	return nColors;
}


//-----------------------------------------------------------------------------
void DrawRectBorder(CDC * pDC, LPRECT lpRect, COLORREF TopLeft, COLORREF BottomRight)
//-----------------------------------------------------------------------------
{
	CBrush TopLeftBrush(TopLeft);
	CBrush BottomRightBrush(BottomRight);
	RECT rect;

	// top
	rect.top = lpRect->top;
	rect.bottom = lpRect->top + 1;
	rect.left = lpRect->left;
	rect.right = lpRect->right - 1;
	pDC->FillRect(&rect, &TopLeftBrush);

	// left
	rect.top = lpRect->top + 1;
	rect.bottom = lpRect->bottom - 1;
	rect.left = lpRect->left;
	rect.right = lpRect->left + 1;
	pDC->FillRect(&rect, &TopLeftBrush);

	// right
	rect.top = lpRect->top;
	rect.bottom = lpRect->bottom - 1;
	rect.left = lpRect->right - 1;
	rect.right = lpRect->right;
	pDC->FillRect(&rect, &BottomRightBrush);

	// bottom
	rect.top = lpRect->bottom - 1;
	rect.bottom = lpRect->bottom;
	rect.left = lpRect->left;
	rect.right = lpRect->right;
	pDC->FillRect(&rect, &BottomRightBrush);

	// the space that is left
	lpRect->top++;
	lpRect->bottom--;
	lpRect->left++;
	lpRect->right--;
}


void DrawBorderSunkenInner(CDC * pDC, LPRECT lpRect)
{
	DrawRectBorder(pDC, lpRect, ::GetSysColor(COLOR_WINDOWFRAME), ::GetSysColor(COLOR_BTNFACE));
}

void DrawBorderSunkenOuter(CDC * pDC, LPRECT lpRect)
{
	DrawRectBorder(pDC, lpRect, ::GetSysColor(COLOR_BTNSHADOW), ::GetSysColor(COLOR_BTNHIGHLIGHT));
}

void DrawBorderRaisedInner(CDC * pDC, LPRECT lpRect)
{
	DrawRectBorder(pDC, lpRect, ::GetSysColor(COLOR_BTNHIGHLIGHT), ::GetSysColor(COLOR_BTNSHADOW));
}

void DrawBorderRaisedOuter(CDC * pDC, LPRECT lpRect)
{
	DrawRectBorder(pDC, lpRect, ::GetSysColor(COLOR_BTNFACE), ::GetSysColor(COLOR_WINDOWFRAME));
}


/////////////////////////////////////////////////////////////////////////////
// CMRCColorLabel message handlers

void CMRCColorLabel::OnPaint()
{
	CPaintDC dc(this); // device context for painting
	DoPaint(&dc);
}


//-----------------------------------------------------------------------------
void CMRCColorLabel::DoPaint(CDC * pDC)
//-----------------------------------------------------------------------------
{
	CString strText;
	CRect rect;
	GetClientRect(&rect);
	DWORD dwStyle = GetStyle();

	// the border
	if (dwStyle & CLBS_BORDER_RAISED)
	{
		DrawBorderRaisedOuter(pDC, &rect);
		DrawBorderRaisedInner(pDC, &rect);
	}
	else if (dwStyle & CLBS_BORDER_SUNKEN)
	{
		DrawBorderSunkenOuter(pDC, &rect);
		DrawBorderSunkenInner(pDC, &rect);
	}

	if (dwStyle & CLBS_BITMAP)
	{
		if (m_pDib == NULL)
			return;

		CPalette * pOldPalette = NULL;
		if (m_pDibPal != NULL)
		{
			pOldPalette = pDC->SelectPalette(m_pDibPal, FALSE);
			pDC->RealizePalette();
		}

		int x, y;
		if (dwStyle & CLBS_CENTER)
		{
			x = (rect.right - m_pDib->DibWidth() + rect.left) / 2;
			y = (rect.bottom - m_pDib->DibHeight() + rect.top) / 2;
		}
		else
		{
			x = rect.left;
			y = rect.top;
		}

		if (dwStyle & CLBS_BITMAP_STRETCH)
			m_pDib->Draw(pDC, 0, 0, rect.right, rect.bottom);
		else
			m_pDib->Draw(pDC, x, y);

		if (pOldPalette != NULL)
			pDC->SelectPalette(pOldPalette, FALSE);
	}
	else
	{
		UINT nFormat = DT_WORDBREAK;
		if (dwStyle & CLBS_CENTER)
			nFormat = DT_CENTER | DT_VCENTER | DT_SINGLELINE;

		pDC->SetTextColor(m_foreground);
		if (dwStyle & CLBS_FILLBACKGROUND)
			pDC->SetBkMode(TRANSPARENT);
		else
			pDC->SetBkColor(m_background);

		CFont * pOldFont;
		if (m_pFont != NULL)
			pOldFont = pDC->SelectObject(m_pFont);
		else
			pOldFont = pDC->SelectObject(GetParent()->GetFont());

		GetWindowText(strText);
		pDC->DrawText(strText, &rect, nFormat);

		if (pOldFont != NULL)
			pDC->SelectObject(pOldFont);
	}
}


//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::OnEraseBkgnd(CDC* pDC)
//-----------------------------------------------------------------------------
{
	if (GetStyle() & CLBS_FILLBACKGROUND)
	{
		CRect rect;
		pDC->GetClipBox(&rect);
		CBrush brush(m_background);
		pDC->FillRect(&rect, &brush);
	}
	return TRUE;
}


//-----------------------------------------------------------------------------
void CMRCColorLabel::OnNcDestroy()
//-----------------------------------------------------------------------------
{
	CWnd::OnNcDestroy();
	delete this;
}


//-----------------------------------------------------------------------------
int CMRCColorLabel::OnCreate(LPCREATESTRUCT lpCS)
// The DIB can be given by the text or the ID of a control in a dialog
//-----------------------------------------------------------------------------
{
	if (CWnd::OnCreate(lpCS) == -1)
		return -1;

	if (lpCS->style & CLBS_BITMAP_FROMTITLE)
	{
		int nID = atoi(lpCS->lpszName);
		if (!((nID == 0) ? LoadDIB(lpCS->lpszName) : LoadDIB(nID)))
			return -1;
	}
	else if (lpCS->style & CLBS_BITMAP_FROMID)
	{
		if (!LoadDIB((UINT)lpCS->hMenu))
			return -1;
	}
	return 0;
}


//-----------------------------------------------------------------------------
void CMRCColorLabel::OnTimer(UINT nIDEvent)
// the time of the splash screen is over
//-----------------------------------------------------------------------------
{
	if (nIDEvent == SPLASH_TIMER_ID)
	{
		KillTimer(SPLASH_TIMER_ID);
		DestroyWindow();
	}
}


//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::OnQueryNewPalette()
//-----------------------------------------------------------------------------
{
	InvalidateRect(NULL, FALSE);
	UpdateWindow();
	return CWnd::OnQueryNewPalette();
}


//-----------------------------------------------------------------------------
void CMRCColorLabel::SetColors(COLORREF foreground, COLORREF background)
//-----------------------------------------------------------------------------
{
	m_foreground = foreground;
	m_background = background;
	InvalidateRect(NULL);
}


//-----------------------------------------------------------------------------
void CMRCColorLabel::SetFont(CFont * pFont)
//-----------------------------------------------------------------------------
{
	m_pFont = pFont;
	InvalidateRect(NULL);
}


//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::LoadDIB(LPCTSTR lpszResourceName, DWORD dwStyle)
//-----------------------------------------------------------------------------
{
	delete m_pDib;
	delete m_pDibPal;
	m_pDibPal = NULL;

	m_pDib = new CMRCDib;
	if (!m_pDib->LoadFromResource(lpszResourceName))
	{
		delete m_pDib;
		m_pDib = NULL;
		return FALSE;
	}
	return SetDibInfo(dwStyle);
}


//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::LoadDIBFromFile(LPCTSTR lpszFileName, DWORD dwStyle)
//-----------------------------------------------------------------------------
{
	m_pDib = new CMRCDib;
	if (!m_pDib->LoadFileName(lpszFileName))
	{
		delete m_pDib;
		m_pDib = NULL;
		return FALSE;
	}
	return SetDibInfo(dwStyle);
}


//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::SetDibInfo(DWORD dwStyle)
// Called when there is a new DIB: set the style, and make the palette
//-----------------------------------------------------------------------------
{
	DWORD dwNewStyle = GetStyle();
	if (dwStyle != 0x70000000)
	{
		dwNewStyle &= ~(CLBS_BITMAP_STYLES);
		dwNewStyle |= dwStyle;
	}
	dwNewStyle |= CLBS_BITMAP;
	::SetWindowLong(m_hWnd, GWL_STYLE, dwNewStyle);

	if (dwNewStyle & CLBS_BITMAP_PALETTE)
	{
		m_pDibPal = new CMRCDibPal;
		if (!m_pDibPal->Create(m_pDib))
		{
			delete m_pDibPal;
			m_pDibPal = NULL;
			return FALSE;
		}
	}

	if (dwNewStyle & CLBS_BITMAP_AUTOSIZE)
	{
		CWnd * pParent = GetParent();
		CRect rect;
		int cx = m_pDib->DibWidth();
		int cy = m_pDib->DibHeight();
		UINT nFlags;

		if ((dwNewStyle & CLBS_CENTER) && pParent != NULL)
		{
			pParent->GetClientRect(&rect);
			rect.left = (rect.Width() - cx) / 2;
			rect.top = (rect.Height() - cy) / 2;
			nFlags = SWP_NOZORDER;
		}
		else
			nFlags = SWP_NOZORDER | SWP_NOMOVE;

		SetWindowPos(NULL, rect.left, rect.top, cx, cy, nFlags);
	}
	return TRUE;
}


/////////////////////////////////////////////////////////////////////////////
// Splash screens

//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::CreateSplash(LPCTSTR lpszResourceName, DWORD dwStyle, BOOL bBorder)
//-----------------------------------------------------------------------------
{
	return CreateSplashTimed(lpszResourceName, dwStyle, bBorder, -1);
}


//-----------------------------------------------------------------------------
BOOL CMRCColorLabel::CreateSplashTimed(LPCTSTR lpszResourceName, DWORD dwStyle, BOOL bBorder, int nTime)
//-----------------------------------------------------------------------------
{
	dwStyle |= WS_POPUP | CLBS_CENTER;
	if (bBorder)
		dwStyle |= CLBS_BORDER_RAISED | CLBS_FILLBACKGROUND;

	DWORD dwExStyle = WS_EX_TOOLWINDOW;
	if (nTime != -1)
		dwExStyle |= WS_EX_TOPMOST;

	if (!CreateEx(dwExStyle, COLORLABEL_CLASS, NULL, dwStyle, 0, 0, 0, 0, NULL, NULL))
		return FALSE;

	if (!LoadDIB(lpszResourceName, dwStyle))
	{
		DestroyWindow();
		return FALSE;
	}

	int cx = m_pDib->DibWidth();
	int cy = m_pDib->DibHeight();
	if (bBorder)
	{
		m_background = ::GetSysColor(COLOR_BTNFACE);
		cy += 7;
		cx += 7;
	}

	// center it on the screen
	CRect rect;
	::GetWindowRect(::GetDesktopWindow(), &rect);
	SetWindowPos(NULL, (rect.right - cx) / 2, (rect.bottom - cy) / 2, cx, cy, SWP_SHOWWINDOW);

	InvalidateRect(NULL, FALSE);
	UpdateWindow();

	if (nTime != -1)
		SetTimer(SPLASH_TIMER_ID, nTime, NULL);

	return TRUE;
}
