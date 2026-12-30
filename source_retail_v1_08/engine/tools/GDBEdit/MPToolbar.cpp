#include "stdafx.h"
#include "MPToolbar.h"
#include <shlwapi.h>

IMPLEMENT_DYNAMIC(CMPToolbar, CToolBar)

BEGIN_MESSAGE_MAP(CMPToolbar, CToolBar)
	ON_WM_SETCURSOR()
	ON_NOTIFY_REFLECT(NM_CUSTOMDRAW, OnCustomDraw)
	ON_NOTIFY_REFLECT_EX(TBN_DROPDOWN, OnDropDown)
END_MESSAGE_MAP()

static DWORD s_dwComCtlVersion = (DWORD)-1;
static int s_nDropDownWidth = -1;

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

static COLORREF LightenColor(double amount, COLORREF color)
{
	if (amount > 0.0 && amount <= 1.0)
	{
		BYTE r = GetRValue(color);
		BYTE g = GetGValue(color);
		BYTE b = GetBValue(color);
		color = RGB(r + (255 - r) * amount, g + (255 - g) * amount, b + (255 - b) * amount);
	}
	return color;
}

static COLORREF GrayColor(COLORREF color)
{
	float fRed = GetRValue(color) * 0.30f;
	float fGreen = GetGValue(color) * 0.59f;
	float fBlue = GetBValue(color) * 0.11f;
	BYTE gray = (BYTE)(fRed + (fGreen + fBlue));
	return RGB(gray, gray, gray);
}

CMPToolbar::CButtonDrawer::CButtonDrawer(CToolBarCtrl* pToolBar)
	: m_pToolBar(pToolBar)
{
	m_bDroppedDown = false;
}

CMPToolbar::CButtonDrawer::~CButtonDrawer()
{
}

CMPToolbar::CMPToolbar()
	: m_Drawer(&GetToolBarCtrl())
{
}

CMPToolbar::~CMPToolbar()
{
}

BOOL CMPToolbar::IsDockedHorizontally() const
{
	int nID = GetParent()->GetDlgCtrlID();
	return nID == AFX_IDW_DOCKBAR_TOP || nID == AFX_IDW_DOCKBAR_BOTTOM;
}

BOOL CMPToolbar::IsDockedVertically() const
{
	int nID = GetParent()->GetDlgCtrlID();
	return nID == AFX_IDW_DOCKBAR_LEFT || nID == AFX_IDW_DOCKBAR_RIGHT;
}

bool CMPToolbar::CButtonDrawer::LightenImages(CImageList* pImages)
{
	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	CDC dc;
	dc.Attach(::CreateCompatibleDC(NULL));
	for (int i = 0; i < pImages->GetImageCount(); ++i)
	{
		HICON hIcon = pImages->ExtractIcon(i);
		ICONINFO info = {0};
		if (!::GetIconInfo(hIcon, &info))
		{
			::DestroyIcon(hIcon);
			continue;
		}

		CBitmap color;
		color.Attach(info.hbmColor);
		CBitmap mask;
		mask.Attach(info.hbmMask);
		CBitmap* pOld = dc.SelectObject(&color);
		for (int x = 0; x < size.cx; ++x)
		{
			for (int y = 0; y < size.cy; ++y)
			{
				dc.SetPixel(x, y, LightenColor(0.30, dc.GetPixel(x, y)));
			}
		}
		dc.SelectObject(pOld);
		pImages->Replace(i, &color, &mask);
		color.Detach();
		mask.Detach();
		::DeleteObject(info.hbmColor);
		::DeleteObject(info.hbmMask);
		::DestroyIcon(hIcon);
	}
	return true;
}

bool CMPToolbar::CButtonDrawer::GrayImages(CImageList* pImages)
{
	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	CDC dc;
	dc.Attach(::CreateCompatibleDC(NULL));
	for (int i = 0; i < pImages->GetImageCount(); ++i)
	{
		HICON hIcon = pImages->ExtractIcon(i);
		ICONINFO info = {0};
		if (!::GetIconInfo(hIcon, &info))
		{
			::DestroyIcon(hIcon);
			continue;
		}

		CBitmap color;
		color.Attach(info.hbmColor);
		CBitmap mask;
		mask.Attach(info.hbmMask);
		CBitmap* pOld = dc.SelectObject(&color);
		for (int x = 0; x < size.cx; ++x)
		{
			for (int y = 0; y < size.cy; ++y)
			{
				dc.SetPixel(x, y, GrayColor(dc.GetPixel(x, y)));
			}
		}
		dc.SelectObject(pOld);
		pImages->Replace(i, &color, &mask);
		color.Detach();
		mask.Detach();
		::DeleteObject(info.hbmColor);
		::DeleteObject(info.hbmMask);
		::DestroyIcon(hIcon);
	}
	return true;
}

bool CMPToolbar::CButtonDrawer::MakeDisabledImages(CImageList* pImages)
{
	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	CDC dc;
	dc.Attach(::CreateCompatibleDC(NULL));
	for (int i = 0; i < pImages->GetImageCount(); ++i)
	{
		HICON hIcon = pImages->ExtractIcon(i);
		ICONINFO info = {0};
		if (!::GetIconInfo(hIcon, &info))
		{
			::DestroyIcon(hIcon);
			continue;
		}

		CBitmap color;
		color.Attach(info.hbmColor);
		CBitmap mask;
		mask.Attach(info.hbmMask);
		CBitmap* pOld = dc.SelectObject(&color);
		for (int x = 0; x < size.cx; ++x)
		{
			for (int y = 0; y < size.cy; ++y)
			{
				COLORREF gray = GrayColor(dc.GetPixel(x, y));
				dc.SetPixel(x, y, LightenColor(GetRValue(gray) / 255.0, GetSysColor(COLOR_BTNSHADOW)));
			}
		}
		dc.SelectObject(pOld);
		pImages->Replace(i, &color, &mask);
		color.Detach();
		mask.Detach();
		::DeleteObject(info.hbmColor);
		::DeleteObject(info.hbmMask);
		::DestroyIcon(hIcon);
	}
	return true;
}

bool CMPToolbar::CButtonDrawer::BuildImages(int nStyle)
{
	CImageList* pImages = m_pToolBar->GetImageList();
	if (!pImages)
		return false;

	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	// The original constructs this spare list before building the two replacements.
	CImageList images;
	m_Images.Create(size.cx, size.cy, ILC_COLOR24 | ILC_MASK, pImages->GetImageCount(), 0);
	m_DisabledImages.Create(size.cx, size.cy, ILC_COLOR24 | ILC_MASK, pImages->GetImageCount(), 0);
	for (int i = 0; i < pImages->GetImageCount(); ++i)
	{
		HICON hIcon = pImages->ExtractIcon(i);
		if (hIcon)
		{
			m_Images.Add(hIcon);
			m_DisabledImages.Add(hIcon);
			::DestroyIcon(hIcon);
		}
	}

	if (!MakeDisabledImages(&m_DisabledImages))
		return false;

	switch (nStyle)
	{
	case 0:
		if (!LightenImages(&m_Images))
			return false;
		break;
	case 1:
		if (!GrayImages(&m_Images))
			return false;
		break;
	default:
		return false;
	}

	m_pToolBar->SetImageList(&m_Images);
	m_pToolBar->SetDisabledImageList(&m_DisabledImages);
	m_pToolBar->SetHotImageList(pImages);
	return true;
}

void CMPToolbar::DrawGripper(CDC* pDC, const CRect& rect)
{
	HDC hDC = ::GetWindowDC(GetSafeHwnd());
	HGDIOBJ hOldPen = ::SelectObject(hDC, ::CreatePen(PS_SOLID, 1,
		LightenColor(0.20, GetSysColor(COLOR_BTNSHADOW))));
	m_GripperRect = rect;
	pDC->FillSolidRect(rect, Lighten(100, GetSysColor(COLOR_BTNFACE)));
	if (IsDockedHorizontally())
	{
		m_GripperRect.right = m_GripperRect.left + 12;
		m_GripperRect.left += 4;
		m_GripperRect.top += 6;
		m_GripperRect.bottom -= 6;
		m_GripperRect.right -= 4;
		for (int y = m_GripperRect.top; y <= m_GripperRect.bottom; y += 2)
		{
			::MoveToEx(hDC, m_GripperRect.left, y, NULL);
			::LineTo(hDC, m_GripperRect.right, y);
		}
	}
	else if (IsDockedVertically())
	{
		m_GripperRect.bottom = m_GripperRect.top + 12;
		m_GripperRect.top += 4;
		m_GripperRect.left += 6;
		m_GripperRect.right -= 6;
		m_GripperRect.bottom -= 4;
		for (int x = m_GripperRect.left; x <= m_GripperRect.right; x += 2)
		{
			::MoveToEx(hDC, x, m_GripperRect.top, NULL);
			::LineTo(hDC, x, m_GripperRect.bottom);
		}
	}
	else
		m_GripperRect.SetRectEmpty();

	::DeleteObject(::SelectObject(hDC, hOldPen));
	::ReleaseDC(GetSafeHwnd(), hDC);
}

BOOL CMPToolbar::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (!IsFloating())
	{
		CPoint pt;
		::GetCursorPos(&pt);
		ScreenToClient(&pt);
		CRect rectWindow;
		GetWindowRect(&rectWindow);
		ScreenToClient(&rectWindow);
		pt.x -= rectWindow.left;
		pt.y -= rectWindow.top;

		if (!m_GripperRect.IsRectEmpty())
		{
			CRect rect = m_GripperRect;
			rect.InflateRect(4, 6);
			rect.OffsetRect(-3, 0);
			if (rect.PtInRect(pt))
			{
				::SetCursor(::LoadCursor(NULL, IDC_SIZEALL));
				return TRUE;
			}
		}
	}
	return Default();
}

void CMPToolbar::GetButton(int nIndex, TBBUTTON* pButton)
{
	DefWindowProc(TB_GETBUTTON, nIndex, (LPARAM)pButton);
	pButton->fsState ^= TBSTATE_ENABLED;
}

void CMPToolbar::SetButton(int nIndex, TBBUTTON* pButton)
{
	TBBUTTON button;
	DefWindowProc(TB_GETBUTTON, nIndex, (LPARAM)&button);
	pButton->fsState ^= TBSTATE_ENABLED;

	button.bReserved[0] = 0;
	button.bReserved[1] = 0;
	pButton->bReserved[0] = 0;
	pButton->bReserved[1] = 0;
	if (memcmp(pButton, &button, sizeof(button)) == 0)
		return;

	DWORD dwStyle = GetStyle();
	ModifyStyle(WS_VISIBLE, 0);
	DefWindowProc(TB_DELETEBUTTON, nIndex, 0);
	int nRows = (int)::SendMessage(m_hWnd, TB_GETTEXTROWS, 0, 0);
	::SendMessage(m_hWnd, WM_SETREDRAW, FALSE, 0);
	::SendMessage(m_hWnd, TB_SETMAXTEXTROWS, nRows + 1, 0);
	::SendMessage(m_hWnd, TB_SETMAXTEXTROWS, nRows, 0);
	::SendMessage(m_hWnd, WM_SETREDRAW, TRUE, 0);
	DefWindowProc(TB_INSERTBUTTON, nIndex, (LPARAM)pButton);
	ModifyStyle(0, dwStyle & WS_VISIBLE);

	if (((pButton->fsStyle ^ button.fsStyle) & TBSTYLE_SEP) ||
		((pButton->fsStyle & TBSTYLE_SEP) && pButton->iBitmap != button.iBitmap))
		Invalidate();
	else
	{
		CRect rect;
		if (DefWindowProc(TB_GETITEMRECT, nIndex, (LPARAM)&rect))
			InvalidateRect(&rect);
	}
}

static DWORD GetComCtlVersion()
{
	if (s_dwComCtlVersion != (DWORD)-1)
		return s_dwComCtlVersion;

	HMODULE hModule = ::GetModuleHandleA("COMCTL32.DLL");
	DLLGETVERSIONPROC pfn = (DLLGETVERSIONPROC)::GetProcAddress(hModule, "DllGetVersion");
	DWORD dwVersion = MAKELONG(0, 4);
	if (pfn)
	{
		DLLVERSIONINFO info;
		memset(&info, 0, sizeof(info));
		info.cbSize = sizeof(info);
		if (SUCCEEDED(pfn(&info)))
			dwVersion = MAKELONG(info.dwMinorVersion, info.dwMajorVersion);
	}
	s_dwComCtlVersion = dwVersion;
	return dwVersion;
}

static int GetDropDownWidth()
{
	if (s_nDropDownWidth != -1)
		return s_nDropDownWidth;

	HDC hDC = ::GetDC(NULL);
	HGDIOBJ hOldFont = NULL;
	HFONT hFont = ::CreateFont(GetSystemMetrics(SM_CYMENUCHECK), 0, 0, 0,
		FW_NORMAL, FALSE, FALSE, FALSE, SYMBOL_CHARSET, 0, 0, 0, 0, _T("Marlett"));
	if (hFont)
		hOldFont = ::SelectObject(hDC, hFont);
	::GetCharWidth(hDC, '6', '6', &s_nDropDownWidth);
	if (hFont)
	{
		::SelectObject(hDC, hOldFont);
		::DeleteObject(hFont);
	}
	::ReleaseDC(NULL, hDC);
	return s_nDropDownWidth;
}

BOOL CMPToolbar::CreateEx(CWnd* pParentWnd, DWORD dwCtrlStyle, DWORD dwStyle,
	CRect rcBorders, UINT nID)
{
	GetComCtlVersion();
	GetDropDownWidth();
	return CToolBar::CreateEx(pParentWnd, dwCtrlStyle, dwStyle, rcBorders, nID);
}

void CMPToolbar::DrawBorders(CDC* pDC, CRect& rect)
{
}

CSize CMPToolbar::CalcButtonSize(TBBUTTON* pData, int nCount)
{

	CPoint cur(0,0);
	CSize sizeResult(0,0);
	DWORD dwExtendedStyle = DWORD(DefWindowProc(TB_GETEXTENDEDSTYLE, 0, 0));

	for (int i = 0; i < nCount; i++)
	{
		int cySep = pData[i].iBitmap;
		if (!(GetStyle() & TBSTYLE_FLAT) && s_dwComCtlVersion != MAKELONG(71, 4))
			cySep = cySep * 2 / 3;

		if (pData[i].fsState & TBSTATE_HIDDEN)
			continue;

		int cx = m_sizeButton.cx;
		if (pData[i].fsStyle & TBSTYLE_SEP)
		{
			if (pData[i].fsState & TBSTATE_WRAP)
				sizeResult.cy = max(cur.y + m_sizeButton.cy + cySep, sizeResult.cy);
			else
				sizeResult.cx = max(cur.x + pData[i].iBitmap, sizeResult.cx);
		}
		else 
		{
			if ((pData[i].fsStyle & TBSTYLE_DROPDOWN) && 
				(dwExtendedStyle & TBSTYLE_EX_DRAWDDARROWS))
			{
				cx += s_nDropDownWidth;
			}
			else if (pData[i].fsStyle & BTNS_WHOLEDROPDOWN)
			{
				cx += s_nDropDownWidth - 5;
			}
			sizeResult.cx = max(cur.x + cx, sizeResult.cx);
			sizeResult.cy = max(cur.y + m_sizeButton.cy, sizeResult.cy);
		}

		if (pData[i].fsStyle & TBSTYLE_SEP)
			cur.x += pData[i].iBitmap;
		else
			cur.x += cx;

		if (pData[i].fsState & TBSTATE_WRAP)
		{
			cur.x = 0;
			cur.y += m_sizeButton.cy;
			if (pData[i].fsStyle & TBSTYLE_SEP)
				cur.y += cySep;
		}
	}
	return sizeResult;
}

struct CMPControlPosition
{
	int nIndex;
	int nID;
	CRect rectOld;
};

CSize CMPToolbar::CalcLayout(DWORD dwMode, int nLength)
{
	
	int nCount;
	TBBUTTON* pData = NULL;
	CSize sizeResult(0,0);

	//BLOCK: Load Buttons
	{
	  //IA64: Assume max button count < 2G
		nCount = int(DefWindowProc(TB_BUTTONCOUNT, 0, 0));
		if (nCount != 0)
		{
			int i;
			pData = new TBBUTTON[nCount];
			for (i = 0; i < nCount; i++)
				GetButton(i, &pData[i]);
		}
	}

	if (nCount > 0)
	{
		if (!(m_dwStyle & CBRS_SIZE_FIXED))
		{
			BOOL bDynamic = m_dwStyle & CBRS_SIZE_DYNAMIC;

			if (bDynamic && (dwMode & LM_MRUWIDTH))
				SizeToolBar(pData, nCount, m_nMRUWidth);
			else if (bDynamic && (dwMode & LM_HORZDOCK))
				SizeToolBar(pData, nCount, 32767);
			else if (bDynamic && (dwMode & LM_VERTDOCK))
				SizeToolBar(pData, nCount, 0);
			else if (bDynamic && (nLength != -1))
			{
				CRect rect; rect.SetRectEmpty();
				CalcInsideRect(rect, (dwMode & LM_HORZ));
				BOOL bVert = (dwMode & LM_LENGTHY);
				int nLen = nLength + (bVert ? rect.Height() : rect.Width());

				SizeToolBar(pData, nCount, nLen, bVert);
			}
			else if (bDynamic && (m_dwStyle & CBRS_FLOATING))
				SizeToolBar(pData, nCount, m_nMRUWidth);
			else
				SizeToolBar(pData, nCount, (dwMode & LM_HORZ) ? 32767 : 0);
		}

		sizeResult = CalcButtonSize(pData, nCount);

		if (dwMode & LM_COMMIT)
		{
			CMPControlPosition* pControl = NULL;
			int nControlCount = 0;
			BOOL bIsDelayed = m_bDelayedButtonLayout;
			m_bDelayedButtonLayout = FALSE;
			int i;

			for (i = 0; i < nCount; i++)
				if ((pData[i].fsStyle & TBSTYLE_SEP) && (pData[i].idCommand != 0))
					nControlCount++;

			if (nControlCount > 0)
			{
				pControl = new CMPControlPosition[nControlCount];
				nControlCount = 0;

				for(i = 0; i < nCount; i++)
				{
					if ((pData[i].fsStyle & TBSTYLE_SEP) && (pData[i].idCommand != 0))
					{
						pControl[nControlCount].nIndex = i;
						pControl[nControlCount].nID = pData[i].idCommand;

						CRect rect;
						GetItemRect(i, &rect);
						ClientToScreen(&rect);
						pControl[nControlCount].rectOld = rect;

						nControlCount++;
					}
				}
			}

			if ((m_dwStyle & CBRS_FLOATING) && (m_dwStyle & CBRS_SIZE_DYNAMIC))
				m_nMRUWidth = sizeResult.cx;
			for (i = 0; i < nCount; i++)
				SetButton(i, &pData[i]);

			if (nControlCount > 0)
			{
				for (i = 0; i < nControlCount; i++)
				{
					CWnd* pWnd = GetDlgItem(pControl[i].nID);
					if (pWnd != NULL)
					{
						CRect rect;
						pWnd->GetWindowRect(&rect);
						CPoint pt = rect.TopLeft() - pControl[i].rectOld.TopLeft();
						GetItemRect(pControl[i].nIndex, &rect);
						pt = rect.TopLeft() + pt;
						pWnd->SetWindowPos(NULL, pt.x, pt.y, 0, 0, SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER);
					}
				}
				delete[] pControl;
			}
			m_bDelayedButtonLayout = bIsDelayed;
		}
		delete[] pData;
	}

	//BLOCK: Adjust Margins
	{
		CRect rect; rect.SetRectEmpty();
		CalcInsideRect(rect, (dwMode & LM_HORZ));
		sizeResult.cy -= rect.Height();
		sizeResult.cx -= rect.Width();

		CSize size = CControlBar::CalcFixedLayout((dwMode & LM_STRETCH), (dwMode & LM_HORZ));
		sizeResult.cx = max(sizeResult.cx, size.cx);
		sizeResult.cy = max(sizeResult.cy, size.cy);
	}
	return sizeResult;
}

CSize CMPToolbar::CalcFixedLayout(BOOL bStretch, BOOL bHorz)
{
	DWORD nMode = bStretch ? LM_STRETCH : 0;
	nMode |= bHorz ? LM_HORZ : 0;
	return CalcLayout(nMode);
}

CSize CMPToolbar::CalcDynamicLayout(int nLength, DWORD nMode)
{
	if (nLength == -1 && !(nMode & (LM_MRUWIDTH | LM_COMMIT)) &&
		((nMode & LM_HORZDOCK) || (nMode & LM_VERTDOCK)))
		return CalcFixedLayout(nMode & LM_STRETCH, nMode & LM_HORZDOCK);
	return CalcLayout(nMode, nLength);
}

BOOL CMPToolbar::OnDropDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	m_Drawer.SetDroppedDown(true);
	return FALSE;
}

void CMPToolbar::OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = CDRF_DODEFAULT;
	NMTBCUSTOMDRAW* pDraw = (NMTBCUSTOMDRAW*)pNMHDR;
	switch (pDraw->nmcd.dwDrawStage)
	{
	case CDDS_PREPAINT:
	{
		CBrush brush(Lighten(100, GetSysColor(COLOR_BTNFACE)));
		::FillRect(pDraw->nmcd.hdc, &pDraw->nmcd.rc, brush);
		*pResult = CDRF_NOTIFYITEMDRAW;
		break;
	}
	case CDDS_ITEMPREPAINT:
		m_Drawer.Draw(pDraw);
		*pResult = CDRF_SKIPDEFAULT;
		m_Drawer.SetDroppedDown(false);
		break;
	}
}

void CMPToolbar::CButtonDrawer::Draw(NMTBCUSTOMDRAW* pDraw)
{
	UINT nCommand = (UINT)pDraw->nmcd.dwItemSpec;
	TBBUTTONINFO info = {0};
	info.cbSize = sizeof(info);
	info.idCommand = nCommand;
	info.dwMask = TBIF_STYLE | TBIF_IMAGE;
	m_pToolBar->GetButtonInfo(nCommand, &info);
	int nStyle = info.fsStyle;
	CRect rect(pDraw->nmcd.rc);
	if (nStyle & TBSTYLE_DROPDOWN)
		rect.right -= 13;
	else if (nStyle & BTNS_WHOLEDROPDOWN)
		rect.right -= 6;

	if (pDraw->nmcd.uItemState & CDIS_DISABLED)
		DrawDisabled(pDraw, &rect);
	else if (pDraw->nmcd.uItemState & CDIS_CHECKED)
		DrawChecked(pDraw, &rect);
	else if (pDraw->nmcd.uItemState & CDIS_SELECTED)
	{
		if (nStyle & BTNS_WHOLEDROPDOWN)
			DrawHot(pDraw, &rect, true);
		else
			DrawPressed(pDraw, &rect);
	}
	else if (pDraw->nmcd.uItemState & CDIS_HOT)
		DrawHot(pDraw, &rect, false);
	else
		DrawNormal(pDraw, &rect);

	if (nStyle & TBSTYLE_DROPDOWN)
	{
		CRect arrow = rect;
		arrow.left = arrow.right - 1;
		arrow.right += 13;
		DrawDropDown(pDraw, &arrow, false);
	}
	else if (nStyle & BTNS_WHOLEDROPDOWN)
	{
		CRect arrow = rect;
		arrow.left = arrow.right - 1;
		arrow.right += 6;
		DrawDropDown(pDraw, &arrow, true);
	}
}

void CMPToolbar::CButtonDrawer::DrawNormal(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect)
{
	int nBitmap = m_pToolBar->GetBitmap((UINT)pDraw->nmcd.dwItemSpec);
	CImageList* pImages = m_pToolBar->GetImageList();
	if (m_Images.GetSafeHandle())
		pImages = &m_Images;
	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	CRect rect(pRect);
	CRect image = rect;
	image.left += (rect.Width() - size.cx) / 2;
	image.top += (rect.Height() - size.cy) / 2;
	CBrush brush(Lighten(100, GetSysColor(COLOR_BTNFACE)));
	::FillRect(pDraw->nmcd.hdc, &rect, brush);
	HICON hIcon = pImages->ExtractIcon(nBitmap);
	if (!hIcon)
		return;

	::DrawIconEx(pDraw->nmcd.hdc, image.left, image.top, hIcon,
		size.cx, size.cy, 0, NULL, DI_NORMAL);
	::DestroyIcon(hIcon);
}

void CMPToolbar::CButtonDrawer::DrawHot(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect, bool bWholeDropDown)
{
	int nBitmap = m_pToolBar->GetBitmap((UINT)pDraw->nmcd.dwItemSpec);
	CImageList* pImages = m_pToolBar->GetHotImageList();
	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	CRect rect(pRect);
	CRect image = rect;
	image.left += (rect.Width() - size.cx) / 2;
	image.top += (rect.Height() - size.cy) / 2;
	HICON hIcon = pImages->ExtractIcon(nBitmap);
	if (!hIcon)
		return;

	CBrush brush(Lighten(150, GetSysColor(COLOR_HIGHLIGHT)));
	if (!m_bDroppedDown && !bWholeDropDown)
		::FillRect(pDraw->nmcd.hdc, &rect, brush);
	CBrush shadow(Darken(30, GetSysColor(COLOR_BTNSHADOW)));
	COLORREF border = Darken(40, GetSysColor(COLOR_HIGHLIGHT));
	if (m_bDroppedDown || bWholeDropDown)
		border = GetSysColor(COLOR_BTNSHADOW);
	CPen pen(PS_SOLID, 1, border);
	HGDIOBJ hOldBrush = ::SelectObject(pDraw->nmcd.hdc, ::GetStockObject(NULL_BRUSH));
	HGDIOBJ hOldPen = ::SelectObject(pDraw->nmcd.hdc, pen);
	::Rectangle(pDraw->nmcd.hdc, rect.left, rect.top, rect.right, rect.bottom);
	::SelectObject(pDraw->nmcd.hdc, hOldPen);
	::SelectObject(pDraw->nmcd.hdc, hOldBrush);
	ICONINFO info = {0};
	GetIconInfo(hIcon, &info);
	::DrawState(pDraw->nmcd.hdc, shadow, NULL, (LPARAM)info.hbmMask, 0,
		image.left + 1, image.top + 1, size.cx, size.cy, DST_BITMAP | DSS_MONO);
	::DrawIconEx(pDraw->nmcd.hdc, image.left - 1, image.top - 1, hIcon,
		size.cx, size.cy, 0, NULL, DI_NORMAL);
	::DeleteObject(info.hbmColor);
	::DeleteObject(info.hbmMask);
	::DestroyIcon(hIcon);
}

void CMPToolbar::CButtonDrawer::DrawDisabled(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect)
{
	int nBitmap = m_pToolBar->GetBitmap((UINT)pDraw->nmcd.dwItemSpec);
	bool bDisabledList = true;
	CImageList* pImages = m_pToolBar->GetDisabledImageList();
	if (!pImages)
	{
		bDisabledList = false;
		pImages = m_pToolBar->GetImageList();
		if (!pImages)
			return;
	}
	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	CRect rect(pRect);
	CRect image = rect;
	image.left += (rect.Width() - size.cx) / 2;
	image.top += (rect.Height() - size.cy) / 2;
	CBrush brush(Lighten(100, GetSysColor(COLOR_BTNFACE)));
	::FillRect(pDraw->nmcd.hdc, &rect, brush);
	HICON hIcon = pImages->ExtractIcon(nBitmap);
	if (!hIcon)
		return;
	if (bDisabledList)
		::DrawIconEx(pDraw->nmcd.hdc, image.left, image.top, hIcon,
			size.cx, size.cy, 0, NULL, DI_NORMAL);
	else
	{
		CBrush shadow(Darken(50, GetSysColor(COLOR_BTNFACE)));
		::DrawState(pDraw->nmcd.hdc, shadow, NULL, (LPARAM)hIcon, 0,
			image.left, image.top, size.cx, size.cy, DST_ICON | DSS_MONO);
	}
	::DestroyIcon(hIcon);
}

void CMPToolbar::CButtonDrawer::DrawPressed(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect)
{
	int nBitmap = m_pToolBar->GetBitmap((UINT)pDraw->nmcd.dwItemSpec);
	CImageList* pImages = m_pToolBar->GetImageList();
	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	CRect rect(pRect);
	CRect image = rect;
	image.left += (rect.Width() - size.cx) / 2;
	image.top += (rect.Height() - size.cy) / 2;
	HICON hIcon = pImages->ExtractIcon(nBitmap);
	if (hIcon)
	{
		CBrush brush(Lighten(150, GetSysColor(COLOR_HIGHLIGHT)));
		::FillRect(pDraw->nmcd.hdc, &rect, brush);
		CPen pen(PS_SOLID, 1, Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
		HGDIOBJ hOldBrush = ::SelectObject(pDraw->nmcd.hdc, ::GetStockObject(NULL_BRUSH));
		HGDIOBJ hOldPen = ::SelectObject(pDraw->nmcd.hdc, pen);
		::Rectangle(pDraw->nmcd.hdc, rect.left, rect.top, rect.right, rect.bottom);
		::SelectObject(pDraw->nmcd.hdc, hOldPen);
		::SelectObject(pDraw->nmcd.hdc, hOldBrush);
		::DrawIconEx(pDraw->nmcd.hdc, image.left, image.top, hIcon,
			size.cx, size.cy, 0, NULL, DI_NORMAL);
		::DestroyIcon(hIcon);
	}
}

void CMPToolbar::CButtonDrawer::DrawChecked(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect)
{
	int nBitmap = m_pToolBar->GetBitmap((UINT)pDraw->nmcd.dwItemSpec);
	CImageList* pImages = m_pToolBar->GetImageList();
	CSize size;
	ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&size.cx, (int*)&size.cy);
	CRect rect(pRect);
	CRect image = rect;
	image.left += (rect.Width() - size.cx) / 2;
	image.top += (rect.Height() - size.cy) / 2;
	HICON hIcon = pImages->ExtractIcon(nBitmap);
	if (!hIcon)
		return;

	CBrush brush((pDraw->nmcd.uItemState & CDIS_HOT) ?
		Lighten(150, GetSysColor(COLOR_HIGHLIGHT)) : Lighten(200, GetSysColor(COLOR_HIGHLIGHT)));
	if (!m_bDroppedDown)
		::FillRect(pDraw->nmcd.hdc, &rect, brush);
	CPen pen(PS_SOLID, 1, Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
	HGDIOBJ hOldBrush = ::SelectObject(pDraw->nmcd.hdc, ::GetStockObject(NULL_BRUSH));
	HGDIOBJ hOldPen = ::SelectObject(pDraw->nmcd.hdc, pen);
	::Rectangle(pDraw->nmcd.hdc, rect.left, rect.top, rect.right, rect.bottom);
	::SelectObject(pDraw->nmcd.hdc, hOldPen);
	::SelectObject(pDraw->nmcd.hdc, hOldBrush);
	::DrawIconEx(pDraw->nmcd.hdc, image.left, image.top, hIcon,
		size.cx, size.cy, 0, NULL, DI_NORMAL);
	::DestroyIcon(hIcon);
}

void CMPToolbar::CButtonDrawer::DrawArrow(HDC hDC, int x, int y, COLORREF color)
{
	::SetPixelV(hDC, x, y, color);
	::SetPixelV(hDC, x + 1, y, color);
	::SetPixelV(hDC, x + 2, y, color);
	::SetPixelV(hDC, x + 3, y, color);
	::SetPixelV(hDC, x + 4, y, color);
	::SetPixelV(hDC, x + 1, y + 1, color);
	::SetPixelV(hDC, x + 2, y + 1, color);
	::SetPixelV(hDC, x + 3, y + 1, color);
	::SetPixelV(hDC, x + 2, y + 2, color);
}

void CMPToolbar::CButtonDrawer::DrawDropDown(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect,
	bool bWholeDropDown)
{
	CRect arrow(pRect);
	arrow.left += (arrow.Width() - 5) / 2;
	arrow.top += (arrow.Height() - 3) / 2;
	arrow.right = arrow.left + 5;
	arrow.bottom = arrow.top + 3;
	if (bWholeDropDown)
		arrow.OffsetRect(-2, 0);

	CBrush background(Lighten(100, GetSysColor(COLOR_BTNFACE)));
	::FillRect(pDraw->nmcd.hdc, pRect, background);
	if (pDraw->nmcd.uItemState & CDIS_DISABLED)
		DrawArrow(pDraw->nmcd.hdc, arrow.left, arrow.top, Darken(50, GetSysColor(COLOR_BTNFACE)));
	else if (pDraw->nmcd.uItemState & CDIS_SELECTED)
	{
		CBrush brush(Lighten(150, GetSysColor(COLOR_HIGHLIGHT)));
		if (!m_bDroppedDown && !bWholeDropDown)
			::FillRect(pDraw->nmcd.hdc, pRect, brush);
		CPen pen(PS_SOLID, 1, (m_bDroppedDown == true || bWholeDropDown) ?
			GetSysColor(COLOR_BTNSHADOW) : Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
		HGDIOBJ hOldBrush = ::SelectObject(pDraw->nmcd.hdc, ::GetStockObject(NULL_BRUSH));
		HGDIOBJ hOldPen = ::SelectObject(pDraw->nmcd.hdc, pen);
		::Rectangle(pDraw->nmcd.hdc, pRect->left, pRect->top, pRect->right, pRect->bottom);
		::SelectObject(pDraw->nmcd.hdc, hOldPen);
		::SelectObject(pDraw->nmcd.hdc, hOldBrush);
		if (m_bDroppedDown == true || bWholeDropDown)
		{
			CPen seamPen(PS_SOLID, 1, Lighten(100, GetSysColor(COLOR_BTNFACE)));
			HGDIOBJ hOld = ::SelectObject(pDraw->nmcd.hdc, seamPen);
			::MoveToEx(pDraw->nmcd.hdc, pRect->left, pRect->top + 1, NULL);
			::LineTo(pDraw->nmcd.hdc, pRect->left, pRect->bottom - 1);
			::MoveToEx(pDraw->nmcd.hdc, pDraw->nmcd.rc.left + 1, pDraw->nmcd.rc.bottom - 1, NULL);
			::LineTo(pDraw->nmcd.hdc, pDraw->nmcd.rc.right - 1, pDraw->nmcd.rc.bottom - 1);
			::SelectObject(pDraw->nmcd.hdc, hOld);
		}
		DrawArrow(pDraw->nmcd.hdc, arrow.left, arrow.top, RGB(0, 0, 0));
	}
	else if (pDraw->nmcd.uItemState & CDIS_HOT)
	{
		CBrush brush(Lighten(150, GetSysColor(COLOR_HIGHLIGHT)));
		if (!m_bDroppedDown)
			::FillRect(pDraw->nmcd.hdc, pRect, brush);
		CPen pen(PS_SOLID, 1, m_bDroppedDown == true ?
			GetSysColor(COLOR_BTNSHADOW) : Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
		HGDIOBJ hOldBrush = ::SelectObject(pDraw->nmcd.hdc, ::GetStockObject(NULL_BRUSH));
		HGDIOBJ hOldPen = ::SelectObject(pDraw->nmcd.hdc, pen);
		::Rectangle(pDraw->nmcd.hdc, pRect->left, pRect->top, pRect->right, pRect->bottom);
		::SelectObject(pDraw->nmcd.hdc, hOldPen);
		::SelectObject(pDraw->nmcd.hdc, hOldBrush);
		if (m_bDroppedDown == true)
		{
			CPen seamPen(PS_SOLID, 1, Lighten(100, GetSysColor(COLOR_BTNFACE)));
			HGDIOBJ hOld = ::SelectObject(pDraw->nmcd.hdc, seamPen);
			::MoveToEx(pDraw->nmcd.hdc, pRect->left, pRect->top + 1, NULL);
			::LineTo(pDraw->nmcd.hdc, pRect->left, pRect->bottom - 1);
			::MoveToEx(pDraw->nmcd.hdc, pDraw->nmcd.rc.left + 1, pDraw->nmcd.rc.bottom - 1, NULL);
			::LineTo(pDraw->nmcd.hdc, pDraw->nmcd.rc.right - 1, pDraw->nmcd.rc.bottom - 1);
			::SelectObject(pDraw->nmcd.hdc, hOld);
		}
		else if (bWholeDropDown)
		{
			CPen seamPen(PS_SOLID, 1, Lighten(150, GetSysColor(COLOR_HIGHLIGHT)));
			HGDIOBJ hOld = ::SelectObject(pDraw->nmcd.hdc, seamPen);
			::MoveToEx(pDraw->nmcd.hdc, pRect->left, pRect->top + 1, NULL);
			::LineTo(pDraw->nmcd.hdc, pRect->left, pRect->bottom - 1);
			::SelectObject(pDraw->nmcd.hdc, hOld);
		}
		DrawArrow(pDraw->nmcd.hdc, arrow.left, arrow.top, RGB(0, 0, 0));
	}
	else
		DrawArrow(pDraw->nmcd.hdc, arrow.left, arrow.top, RGB(0, 0, 0));
}

IMPLEMENT_DYNAMIC(CMPToolbarCtrl, CToolBarCtrl)

BEGIN_MESSAGE_MAP(CMPToolbarCtrl, CToolBarCtrl)
	ON_NOTIFY_REFLECT(NM_CUSTOMDRAW, OnCustomDraw)
	ON_NOTIFY_REFLECT_EX(TBN_DROPDOWN, OnDropDown)
END_MESSAGE_MAP()

CMPToolbarCtrl::CMPToolbarCtrl()
	: m_Drawer(this)
{
}

CMPToolbarCtrl::~CMPToolbarCtrl()
{
}

BOOL CMPToolbarCtrl::OnDropDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	m_Drawer.SetDroppedDown(true);
	return FALSE;
}

void CMPToolbarCtrl::OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = CDRF_DODEFAULT;
	NMTBCUSTOMDRAW* pDraw = (NMTBCUSTOMDRAW*)pNMHDR;
	switch (pDraw->nmcd.dwDrawStage)
	{
	case CDDS_PREPAINT:
	{
		CBrush brush(Lighten(100, GetSysColor(COLOR_BTNFACE)));
		::FillRect(pDraw->nmcd.hdc, &pDraw->nmcd.rc, brush);
		*pResult = CDRF_NOTIFYITEMDRAW;
		break;
	}
	case CDDS_ITEMPREPAINT:
		m_Drawer.Draw(pDraw);
		*pResult = CDRF_SKIPDEFAULT;
		m_Drawer.SetDroppedDown(false);
		break;
	}
}
