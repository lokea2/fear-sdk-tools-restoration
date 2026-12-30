#include "stdafx.h"
#include "resource.h"
#include "StringEdit.h"
#include "StringEditViewEdit.h"

IMPLEMENT_DYNAMIC(CStringEditViewEdit_MultiDlg, CDialog)

BEGIN_MESSAGE_MAP(CStringEditViewEdit_MultiDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_NCHITTEST()
	ON_WM_NCPAINT()
	ON_WM_CTLCOLOR()
	ON_WM_ACTIVATE()
	ON_WM_SETCURSOR()
	ON_NOTIFY(EN_MSGFILTER, IDC_EDIT_TEXT, OnEditMessage)
END_MESSAGE_MAP()

CStringEditViewEdit_MultiDlg::CStringEditViewEdit_MultiDlg(CWnd* pParent) :
	CDialog(IDD_VIEWEDIT_MULTI, pParent)
{
	AfxInitRichEdit2();
	m_pCallback = NULL;
	m_pContext = NULL;
}

CStringEditViewEdit_MultiDlg::~CStringEditViewEdit_MultiDlg()
{
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
}

void CStringEditViewEdit_MultiDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EDIT_TEXT, m_Edit);
	DDX_Control(pDX, IDC_SPIN_TEXT, m_Grip);
}

bool CStringEditViewEdit_MultiDlg::Create(CWnd* pParent)
{
	if(!pParent)
	{
#line 202
		LTASSERT(pParent, "CStringEditViewEdit_MultiDlg::Create");
		return false;
	}
	CDialog* pDialog = this;
	if(!pDialog->Create(MAKEINTRESOURCE(IDD_VIEWEDIT_MULTI), pParent))
		return false;
	m_hWndOwner = pParent->m_hWnd;
	return true;
}

bool CStringEditViewEdit_MultiDlg::Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext)
{
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
	m_pCallback = pCallback;
	m_pContext = pContext;
	if(m_pContext)
		m_pContext->AddRef();
	m_sOriginal = sText;

	UINT nWidth = theApp.GetProfileInt(L"Dialogs\\MultiEdit", L"Width", 300);
	UINT nHeight = theApp.GetProfileInt(L"Dialogs\\MultiEdit", L"Height", 200);
	nWidth = LTMAX(nWidth, (UINT)(pRect->right - pRect->left + 1));
	nHeight = LTMAX(nHeight, (UINT)(pRect->bottom - pRect->top + 3));
	SetWindowPos(&wndTopMost, pRect->left - 1, pRect->top - 1, nWidth, nHeight, 0);

	SETTEXTEX SetText;
	SetText.codepage = 1200;
	SetText.flags = ST_DEFAULT;
	m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&SetText, (LPARAM)sText.c_str());
	m_Edit.SendMessage(EM_SETSEL, sText.length(), sText.length());
	m_Edit.SendMessage(EM_SCROLLCARET);
	::AnimateWindow(m_hWnd, 150, AW_ACTIVATE | AW_SLIDE | AW_HOR_POSITIVE | AW_VER_POSITIVE);
	m_Edit.SetFocus();
	m_Edit.Invalidate();
	m_EditRect = *pRect;
	return true;
}

bool CStringEditViewEdit_MultiDlg::GetUnicodeText(CString& sText)
{
	GETTEXTLENGTHEX Length;
	Length.codepage = 1200;
	Length.flags = GTL_DEFAULT;
	DWORD nBytes = m_Edit.SendMessage(EM_GETTEXTLENGTHEX, (WPARAM)&Length) * sizeof(wchar_t) + sizeof(wchar_t);
	char* pBuffer = new char[nBytes];
	if(!pBuffer)
	{
#line 337
		LTERROR("Out of memory");
		return false;
	}
	GETTEXTEX Text = {0};
	Text.cb = nBytes;
	Text.codepage = 1200;
	Text.flags = GT_DEFAULT;
	m_Edit.SendMessage(EM_GETTEXTEX, (WPARAM)&Text, (LPARAM)pBuffer);
	sText = (wchar_t*)pBuffer;
	delete [] pBuffer;
	sText.Replace(L"\r\n", L"\n");
	sText.Replace(L'\r', L'\n');
	return true;
}

bool CStringEditViewEdit_MultiDlg::Accept()
{
	CRect Rect;
	GetWindowRect(&Rect);
	theApp.WriteProfileInt(L"Dialogs\\MultiEdit", L"Width", Rect.Width());
	theApp.WriteProfileInt(L"Dialogs\\MultiEdit", L"Height", Rect.Height());
	TEditCallback pCallback = m_pCallback;
	m_pCallback = NULL;
	::AnimateWindow(m_hWnd, 100, AW_HIDE | AW_BLEND | AW_HOR_NEGATIVE | AW_VER_NEGATIVE);
	if(pCallback)
	{
		CString sText;
		GetUnicodeText(sText);
		pCallback(sText, m_pContext);
	}
	return true;
}

bool CStringEditViewEdit_MultiDlg::Cancel()
{
	ShowWindow(SW_HIDE);
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
	m_pCallback = NULL;
	return true;
}

bool CStringEditViewEdit_MultiDlg::Hide()
{
	CRect Rect;
	GetWindowRect(&Rect);
	theApp.WriteProfileInt(L"Dialogs\\MultiEdit", L"Width", Rect.Width());
	theApp.WriteProfileInt(L"Dialogs\\MultiEdit", L"Height", Rect.Height());
	TEditCallback pCallback = m_pCallback;
	m_pCallback = NULL;
	::AnimateWindow(m_hWnd, 100, AW_HIDE | AW_BLEND | AW_HOR_NEGATIVE | AW_VER_NEGATIVE);
	if(pCallback)
		pCallback(m_sOriginal.c_str(), m_pContext);
	return true;
}

void CStringEditViewEdit_MultiDlg::Resize(int nWidth, int nHeight)
{
	if(::IsWindow(m_Grip.GetSafeHwnd()))
	{
		CRect Rect;
		m_Grip.GetWindowRect(&Rect);
		m_Grip.SetWindowPos(NULL, nWidth - Rect.Width(), nHeight - Rect.Height(), 0, 0, SWP_NOZORDER | SWP_NOSIZE);
		m_Grip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}
	if(::IsWindow(m_Edit.GetSafeHwnd()))
		m_Edit.SetWindowPos(NULL, 0, 0, nWidth, nHeight, SWP_NOZORDER);
}

static COLORREF Darken(int amount, COLORREF color)
{
	int r = MulDiv(GetRValue(color), 255 - amount, 255);
	int g = MulDiv(GetGValue(color), 255 - amount, 255);
	int b = MulDiv(GetBValue(color), 255 - amount, 255);
	return RGB(r, g, b);
}

static COLORREF Lighten(int amount, COLORREF color)
{
	int r = GetRValue(color) + MulDiv(255 - GetRValue(color), amount, 255);
	int g = GetGValue(color) + MulDiv(255 - GetGValue(color), amount, 255);
	int b = GetBValue(color) + MulDiv(255 - GetBValue(color), amount, 255);
	return RGB(r, g, b);
}

BOOL CStringEditViewEdit_MultiDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Grip.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_Grip.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE);
	m_Edit.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Edit.SetEventMask(ENM_KEYEVENTS);
	m_Brush.Attach(::CreateSolidBrush(Lighten(200, GetSysColor(COLOR_HIGHLIGHT))));
	CRect Rect;
	GetClientRect(&Rect);
	Resize(Rect.Width(), Rect.Height());
	return TRUE;
}

void CStringEditViewEdit_MultiDlg::OnSize(UINT nType, int nWidth, int nHeight)
{
	CDialog::OnSize(nType, nWidth, nHeight);
	Resize(nWidth, nHeight);
}

void CStringEditViewEdit_MultiDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);
	long nWidth = m_EditRect.right - m_EditRect.left + 1;
	long nHeight = m_EditRect.bottom - m_EditRect.top + 3;
	switch(nSide)
	{
	case WMSZ_LEFT:
		pRect->left = LTMIN(pRect->right - nWidth, pRect->left);
		break;
	case WMSZ_RIGHT:
		pRect->right = LTMAX(pRect->left + nWidth, pRect->right);
		break;
	case WMSZ_TOP:
		pRect->top = LTMIN(pRect->bottom - nHeight, pRect->top);
		break;
	case WMSZ_TOPLEFT:
		pRect->top = LTMIN(pRect->bottom - nHeight, pRect->top);
		pRect->left = LTMIN(pRect->right - nWidth, pRect->left);
		break;
	case WMSZ_TOPRIGHT:
		pRect->top = LTMIN(pRect->bottom - nHeight, pRect->top);
		pRect->right = LTMAX(pRect->left + nWidth, pRect->right);
		break;
	case WMSZ_BOTTOM:
		pRect->bottom = LTMAX(pRect->top + nHeight, pRect->bottom);
		break;
	case WMSZ_BOTTOMLEFT:
		pRect->left = LTMIN(pRect->right - nWidth, pRect->left);
		pRect->bottom = LTMAX(pRect->top + nHeight, pRect->bottom);
		break;
	case WMSZ_BOTTOMRIGHT:
		pRect->right = LTMAX(pRect->left + nWidth, pRect->right);
		pRect->bottom = LTMAX(pRect->top + nHeight, pRect->bottom);
		break;
	}
}

UINT CStringEditViewEdit_MultiDlg::OnNcHitTest(CPoint Point)
{
	return HTCAPTION;
}

void CStringEditViewEdit_MultiDlg::OnNcPaint()
{
	HDC hDC = ::GetWindowDC(GetSafeHwnd());
	CRect Window, Client;
	GetWindowRect(&Window);
	ScreenToClient(&Window);
	GetClientRect(&Client);
	Client.OffsetRect(-Window.left, -Window.top);
	Window.OffsetRect(-Window.left, -Window.top);

	HRGN hWindow = ::CreateRectRgnIndirect(&Window);
	HRGN hClient = ::CreateRectRgnIndirect(&Client);
	HRGN hBorder = ::CreateRectRgnIndirect(&Window);
	::CombineRgn(hBorder, hWindow, hClient, RGN_DIFF);
	::FillRgn(hDC, hBorder, (HBRUSH)m_Brush.GetSafeHandle());
	::DeleteObject(hWindow);
	::DeleteObject(hClient);
	::DeleteObject(hBorder);
	CPen Pen(PS_SOLID, 1, Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
	HGDIOBJ hPen = ::SelectObject(hDC, (HPEN)Pen);
	HGDIOBJ hBrush = ::SelectObject(hDC, ::GetStockObject(NULL_BRUSH));
	::Rectangle(hDC, Window.left, Window.top, Window.right, Window.bottom);
	::SelectObject(hDC, hPen);
	::SelectObject(hDC, hBrush);
	::ReleaseDC(GetSafeHwnd(), hDC);
}

HBRUSH CStringEditViewEdit_MultiDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nType)
{
	return GetSysColorBrush(COLOR_WINDOW);
}

void CStringEditViewEdit_MultiDlg::OnActivate(UINT nState, CWnd* pOther, BOOL bMinimized)
{
	CDialog::OnActivate(nState, pOther, bMinimized);
	if(nState == WA_INACTIVE)
		Accept();
}

BOOL CStringEditViewEdit_MultiDlg::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT nMessage)
{
	if(nHitTest == HTCAPTION)
	{
		::SetCursor(::LoadCursor(NULL, IDC_SIZEALL));
		return TRUE;
	}
	return CDialog::OnSetCursor(pWnd, nHitTest, nMessage);
}

void CStringEditViewEdit_MultiDlg::OnEditMessage(NMHDR* pHeader, LRESULT* pResult)
{
	MSGFILTER* pFilter = (MSGFILTER*)pHeader;
	*pResult = 0;
	if(pFilter->msg == WM_KEYDOWN)
	{
		switch(pFilter->wParam)
		{
		case VK_RETURN:
			if(!(GetAsyncKeyState(VK_CONTROL) & 0x8000))
			{
				Accept();
				*pResult = 1;
			}
			break;
		case VK_ESCAPE:
			Hide();
			*pResult = 1;
			break;
		}
	}
}
