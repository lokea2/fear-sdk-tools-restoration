#include "stdafx.h"
#include "GDBEditTypeStringIDValueDropListDlg.h"
#include "GDBEditTypeStringIDValueDlg.h"
#include "GDBEditTypeStringID.h"
#include "GDBEditListViewList.h"
#include "GDBEdit.h"
#include "sys/win/mpstrconv.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeStringIDValueDropListDlg, CDialog)
BEGIN_MESSAGE_MAP(CGDBEditTypeStringIDValueDropListDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_NCHITTEST()
	ON_WM_NCPAINT()
	ON_WM_CTLCOLOR()
	ON_WM_SETCURSOR()
	ON_MESSAGE(WM_STRINGID_ACCEPT, OnAccept)
	ON_MESSAGE(WM_STRINGID_KEY, OnKey)
	ON_MESSAGE(WM_STRINGID_WHEEL, OnWheel)
END_MESSAGE_MAP()

CGDBEditTypeStringIDValueDropListDlg::CGDBEditTypeStringIDValueDropListDlg(CWnd* pParent)
	: CDialog(IDD, pParent)
{
}

CGDBEditTypeStringIDValueDropListDlg::~CGDBEditTypeStringIDValueDropListDlg()
{
}

bool CGDBEditTypeStringIDValueDropListDlg::Create(CWnd* pParent, CGDBEditListViewList* pList, CGDBEditTypeStringIDValueDlg* pValueDlg)
{
	m_pList = pList;
	m_pValueDlg = pValueDlg;
#line 111
	LTASSERT(pParent, "CGDBEditTypeStringIDValueDropListDlg::Create");
	if (!pParent)
		return false;
	CDialog* pDialog = this;
	if (!pDialog->Create(MAKEINTRESOURCE(IDD), pParent))
		return false;
	SetOwner(pParent);
	SetParent(NULL);
	return true;
}

void CGDBEditTypeStringIDValueDropListDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, 1068, m_List);
	DDX_Control(pDX, 1259, m_Grip);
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

BOOL CGDBEditTypeStringIDValueDropListDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Grip.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_Grip.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED);
	m_List.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Brush.Attach(::CreateSolidBrush(Lighten(200, GetSysColor(COLOR_HIGHLIGHT))));
	CRect rc;
	GetClientRect(rc);
	RepositionControls(rc.Width(), rc.Height());
	return TRUE;
}

void CGDBEditTypeStringIDValueDropListDlg::RepositionControls(int cx, int cy)
{
	if (::IsWindow(m_Grip.GetSafeHwnd()))
	{
		CRect rc;
		m_Grip.GetWindowRect(rc);
		m_Grip.SetWindowPos(NULL, cx - rc.Width(), cy - rc.Height(), 0, 0, SWP_NOZORDER | SWP_NOSIZE);
		m_Grip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}
	if (::IsWindow(m_List.GetSafeHwnd()))
		m_List.SetWindowPos(NULL, 0, 0, cx, cy, SWP_NOZORDER);
}

void CGDBEditTypeStringIDValueDropListDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

void CGDBEditTypeStringIDValueDropListDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);
	switch (nSide)
	{
	case WMSZ_LEFT:
		pRect->left = LTMIN(pRect->right - 200, pRect->left);
		break;
	case WMSZ_RIGHT:
		pRect->right = LTMAX(pRect->left + 200, pRect->right);
		break;
	case WMSZ_TOP:
		pRect->top = LTMIN(pRect->bottom - 40, pRect->top);
		break;
	case WMSZ_TOPLEFT:
		pRect->top = LTMIN(pRect->bottom - 40, pRect->top);
		pRect->left = LTMIN(pRect->right - 200, pRect->left);
		break;
	case WMSZ_TOPRIGHT:
		pRect->top = LTMIN(pRect->bottom - 40, pRect->top);
		pRect->right = LTMAX(pRect->left + 200, pRect->right);
		break;
	case WMSZ_BOTTOM:
		pRect->bottom = LTMAX(pRect->top + 40, pRect->bottom);
		break;
	case WMSZ_BOTTOMLEFT:
		pRect->left = LTMIN(pRect->right - 200, pRect->left);
		pRect->bottom = LTMAX(pRect->top + 40, pRect->bottom);
		break;
	case WMSZ_BOTTOMRIGHT:
		pRect->right = LTMAX(pRect->left + 200, pRect->right);
		pRect->bottom = LTMAX(pRect->top + 40, pRect->bottom);
		break;
	}
}

UINT CGDBEditTypeStringIDValueDropListDlg::OnNcHitTest(CPoint pt)
{
	return HTCAPTION;
}

void CGDBEditTypeStringIDValueDropListDlg::OnNcPaint()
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

HBRUSH CGDBEditTypeStringIDValueDropListDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nType)
{
	return ::GetSysColorBrush(COLOR_WINDOW);
}

BOOL CGDBEditTypeStringIDValueDropListDlg::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT nMessage)
{
	if (nHitTest == HTCAPTION)
	{
		::SetCursor(::LoadCursor(NULL, IDC_SIZEALL));
		return TRUE;
	}
	return Default();
}

bool CGDBEditTypeStringIDValueDropListDlg::Hide()
{
	CRect rc;
	GetWindowRect(rc);
	theApp.WriteProfileInt(L"Dialogs\\StringIDValueDropList", L"Height", rc.Height());
	ShowWindow(SW_HIDE);
	return true;
}

bool CGDBEditTypeStringIDValueDropListDlg::ShowAt(const CRect& rc)
{
	if (!::IsWindow(GetSafeHwnd()))
		return false;
	if (!IsWindowVisible())
	{
		uint32 nHeight = theApp.GetProfileInt(L"Dialogs\\StringIDValueDropList", L"Height", 200);
		if (nHeight < (uint32)(rc.Height() + 3))
			nHeight = rc.Height() + 3;
		SetWindowPos(&wndTopMost, rc.left - 1, rc.top - 1, rc.Width() + 1, nHeight, 0);
		ShowWindow(SW_SHOWNOACTIVATE);
		m_List.Invalidate();
	}
	return true;
}

LRESULT CGDBEditTypeStringIDValueDropListDlg::OnAccept(WPARAM wParam, LPARAM lParam)
{
	m_List.GetText(m_List.GetCurSel(), m_sText);
	Hide();
	if (m_pValueDlg)
		m_pValueDlg->SendMessage(WM_STRINGID_ACCEPT);
	return 0;
}

LRESULT CGDBEditTypeStringIDValueDropListDlg::OnKey(WPARAM wParam, LPARAM lParam)
{
	if (wParam == VK_RETURN && ::IsWindow(m_List.GetSafeHwnd()) && m_List.IsWindowVisible() && m_List.GetCurSel() != LB_ERR)
	{
		m_List.GetText(m_List.GetCurSel(), m_sText);
		Hide();
		if (m_pValueDlg)
			m_pValueDlg->SendMessage(WM_STRINGID_ACCEPT);
		return 1;
	}
	return m_List.SendMessage(WM_KEYDOWN, wParam, lParam);
}

LRESULT CGDBEditTypeStringIDValueDropListDlg::OnWheel(WPARAM wParam, LPARAM lParam)
{
	return m_List.SendMessage(WM_MOUSEWHEEL, wParam, lParam);
}

bool CGDBEditTypeStringIDValueDropListDlg::Update(const char* szText)
{
	m_List.ResetContent();
	m_List.InitStorage(1000, 64);
#line 335
	LTASSERT(szText, "CGDBEditTypeStringIDValueDropListDlg::Update");
	if (!szText)
		return false;
	if (!*szText)
		return false;
	IStringEditMgr* pStringMgr = CGDBEditTypeStringID::GetStringEditMgr();
	if (!pStringMgr)
	{
#line 346
		LTERROR("Failed to get IStringEditMgr interface!");
		return false;
	}
	HSTRINGEDIT hDatabase = CGDBEditTypeStringID::GetStringDatabase();
	if (!hDatabase)
	{
#line 353
		LTERROR("Failed to get HSTRINGEDIT database handle");
		return false;
	}
	return pStringMgr->EnumerateStringIDBeginWith(hDatabase, szText, AddStringID, this);
}

void CGDBEditTypeStringIDValueDropListDlg::AddStringID(const char* szID, void* pUser)
{
	CGDBEditTypeStringIDValueDropListDlg* pDlg = static_cast<CGDBEditTypeStringIDValueDropListDlg*>(pUser);
	if (pDlg)
		pDlg->m_List.AddString(MPA2W(szID));
}
