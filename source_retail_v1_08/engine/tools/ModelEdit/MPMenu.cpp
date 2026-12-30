#include "StdAfx.h"
#include "MPMenu.h"
#include <algorithm>

class CMPMenuItem
{
public:
	CMPMenuItem(LPCTSTR lpszText, LPCTSTR lpszAccel, UINT nType, short cx, short cy);
	virtual ~CMPMenuItem();
	virtual void DrawItem(LPDRAWITEMSTRUCT, CMPMenuData*) = 0;
	virtual void MeasureItem(LPMEASUREITEMSTRUCT) = 0;

protected:
	enum { Separator = 1, Grayed = 2, Disabled = 4, Popup = 8 };
	UINT m_nFlags;
	CString m_sText;
	CString m_sAccelerator;
	short m_cx;
	short m_cy;
};

class CMPOwnerDrawMenuItem : public CMPMenuItem
{
public:
	CMPOwnerDrawMenuItem(LPCTSTR lpszText, LPCTSTR lpszAccel, UINT nType, short cx, short cy);
	virtual ~CMPOwnerDrawMenuItem();
	virtual void DrawItem(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu);
	virtual void MeasureItem(LPMEASUREITEMSTRUCT pMeasure);

private:
	void DrawSeparator(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect);
	void DrawAccelerator(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect);
	void DrawCheck(HDC hDC, int x, int y, COLORREF color);
	void DrawNormal(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect);
	void DrawDisabled(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect);
	void DrawSelected(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect);
};

static CMPMenu g_Menu;

CMPKeyName::CMPKeyName(LPCTSTR lpszName, WORD nKey)
{
	m_sName = lpszName;
	m_nKey = nKey;
}

BOOL CMPKeyName::operator==(const WORD& nKey) const
{
	return m_nKey == nKey;
}

BOOL CMPMenuData::operator==(HMENU hOther) const
{
	return hMenu == hOther;
}

class MenuHandleEquals
{
public:
	MenuHandleEquals(HMENU hMenu) : m_hMenu(hMenu) {}
	bool operator()(const CMPMenuData* pMenu) const { return pMenu->hMenu == m_hMenu; }

private:
	HMENU m_hMenu;
};

CMPAccelerator::CMPAccelerator(const ACCEL& accel)
{
	memcpy(this, &accel, sizeof(accel));
}

BOOL CMPAccelerator::operator<(const CMPAccelerator& accel) const
{
	return cmd < accel.cmd;
}

BOOL CMPAccelerator::operator==(const CMPAccelerator& accel) const
{
	return cmd == accel.cmd;
}

BOOL CMPAccelerator::operator==(const WORD& nCommand) const
{
	return cmd == nCommand;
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

CMPMenuItem::CMPMenuItem(LPCTSTR lpszText, LPCTSTR lpszAccel, UINT nType, short cx, short cy)
{
	m_nFlags = 0;
	m_sText = lpszText;
	m_sAccelerator = lpszAccel;
	m_cx = cx;
	m_cy = cy;
	if (nType & MFT_SEPARATOR)
		m_nFlags |= Separator;
	if (nType & MF_GRAYED)
		m_nFlags |= Grayed;
	if (nType & MF_DISABLED)
		m_nFlags |= Disabled;
	if (nType & MF_POPUP)
		m_nFlags |= Popup;
}

CMPMenuItem::~CMPMenuItem()
{
}

CMPOwnerDrawMenuItem::CMPOwnerDrawMenuItem(LPCTSTR lpszText, LPCTSTR lpszAccel,
	UINT nType, short cx, short cy)
	: CMPMenuItem(lpszText, lpszAccel, nType, cx, cy)
{
}

CMPOwnerDrawMenuItem::~CMPOwnerDrawMenuItem()
{
}

void CMPOwnerDrawMenuItem::DrawSeparator(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect)
{
	CRect line = rect;
	line.left += 6;
	CPen pen(PS_SOLID, 1, Darken(50, GetSysColor(COLOR_BTNFACE)));
	HGDIOBJ hOldPen = ::SelectObject(pDraw->hDC, pen);
	int y = line.top + (line.Height() - 1) / 2;
	::MoveToEx(pDraw->hDC, line.left, y, NULL);
	::LineTo(pDraw->hDC, line.right, y);
	::SelectObject(pDraw->hDC, hOldPen);
}

void CMPOwnerDrawMenuItem::DrawAccelerator(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect)
{
	if (pMenu && m_sAccelerator.GetLength() != 0 && m_sAccelerator[0])
	{
		CRect text = rect;
		text.right -= 12;
		::DrawText(pDraw->hDC, m_sAccelerator.GetString(), -1, &text,
			DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_EXPANDTABS | DT_HIDEPREFIX);
	}
}

void CMPOwnerDrawMenuItem::DrawCheck(HDC hDC, int x, int y, COLORREF color)
{
	::SetPixelV(hDC, x, y + 2, color);
	::SetPixelV(hDC, x, y + 3, color);
	::SetPixelV(hDC, x + 1, y + 3, color);
	::SetPixelV(hDC, x + 1, y + 4, color);
	::SetPixelV(hDC, x + 2, y + 4, color);
	::SetPixelV(hDC, x + 2, y + 5, color);
	::SetPixelV(hDC, x + 3, y + 4, color);
	::SetPixelV(hDC, x + 3, y + 3, color);
	::SetPixelV(hDC, x + 4, y + 3, color);
	::SetPixelV(hDC, x + 4, y + 2, color);
	::SetPixelV(hDC, x + 5, y + 2, color);
	::SetPixelV(hDC, x + 5, y + 1, color);
	::SetPixelV(hDC, x + 6, y + 1, color);
	::SetPixelV(hDC, x + 6, y, color);
}

void CMPOwnerDrawMenuItem::MeasureItem(LPMEASUREITEMSTRUCT pMeasure)
{
	if (m_nFlags & Separator)
		pMeasure->itemHeight = m_cy;
	else
	{
		pMeasure->itemHeight = m_cy;
		pMeasure->itemWidth = m_cx;
	}
}

void AppendKey(CString& str, LPCTSTR lpszKey)
{
	if (str.GetLength() != 0)
		str += "+";
	str += lpszKey;
}

bool CMPMenu::GetTextSize(LPCTSTR lpszText, SIZE& size, HDC hDC)
{
	CRect rect(0, 0, 1, 1);
	::DrawText(hDC, lpszText, -1, &rect,
		DT_CALCRECT | DT_SINGLELINE | DT_EXPANDTABS | DT_HIDEPREFIX);
	size.cx = rect.Width();
	size.cy = rect.Height();
	return true;
}

void CMPMenu::OnMeasureItem(int nID, LPMEASUREITEMSTRUCT pMeasure)
{
	if (pMeasure->CtlType == ODT_MENU)
	{
		CMPMenuItem* pItem = (CMPMenuItem*)pMeasure->itemData;
		if (pItem)
			pItem->MeasureItem(pMeasure);
	}
}

bool CMPMenu::GetAcceleratorText(const ACCEL* pAccel, CString& str)
{
	if (!pAccel)
		return false;

	str.Empty();
	if (pAccel->fVirt & FCONTROL)
		AppendKey(str, "Ctrl");
	if (pAccel->fVirt & FSHIFT)
		AppendKey(str, "Shift");
	if (pAccel->fVirt & FALT)
		AppendKey(str, "Alt");

	if (pAccel->fVirt & FVIRTKEY)
	{
		std::vector<CMPKeyName>::iterator it =
			std::find(m_KeyNames.begin(), m_KeyNames.end(), pAccel->key);
		if (it != m_KeyNames.end())
			AppendKey(str, it->m_sName.GetString());
		else
		{
			WORD szKey[16] = {0};
			BYTE keys[256];
			GetKeyboardState(keys);
			int nChars = ToAscii(pAccel->key, MapVirtualKey(pAccel->key, 0), keys, szKey, 0);
			CString sKey;
			for (int i = 0; i < nChars; ++i)
				sKey += ((LPCSTR)szKey)[i];
			sKey.MakeUpper();
			AppendKey(str, sKey.GetString());
		}
	}
	else
	{
		CString sKey;
		sKey += (TCHAR)pAccel->key;
		sKey.MakeUpper();
		AppendKey(str, sKey.GetString());
	}
	return true;
}

void CMPMenu::OnDrawItem(int nID, LPDRAWITEMSTRUCT pDraw)
{
	if (pDraw->CtlType != ODT_MENU)
		return;
	std::vector<CMPMenuData*>::iterator it = std::find_if(m_Menus.begin(), m_Menus.end(),
		MenuHandleEquals((HMENU)pDraw->hwndItem));
	if (it != m_Menus.end())
	{
		CMPMenuItem* pItem = (CMPMenuItem*)pDraw->itemData;
		if (pItem)
			pItem->DrawItem(pDraw, *it);
	}
}

HICON CMPMenu::GetIcon(WORD nCommand, int nImageList, SIZE* pSize)
{
	for (size_t i = 0; i < m_ToolBars.size(); ++i)
	{
		if (m_ToolBars[i]->GetToolBarCtrl().GetState(nCommand) == -1)
			continue;

		int nBitmap = m_ToolBars[i]->GetToolBarCtrl().GetBitmap(nCommand);
		CImageList* pImages;
		switch (nImageList)
		{
		case 0: pImages = m_ToolBars[i]->GetToolBarCtrl().GetImageList(); break;
		case 1: pImages = m_ToolBars[i]->GetToolBarCtrl().GetHotImageList(); break;
		case 2: pImages = m_ToolBars[i]->GetToolBarCtrl().GetDisabledImageList(); break;
		default: continue;
		}

		if (pImages)
		{
			HICON hIcon = pImages->ExtractIcon(nBitmap);
			if (hIcon)
			{
				if (pSize)
					ImageList_GetIconSize(pImages->GetSafeHandle(), (int*)&pSize->cx, (int*)&pSize->cy);
				return hIcon;
			}
		}
	}
	return NULL;
}

bool CMPMenu::AddToolBar(CToolBar* pToolBar)
{
	std::vector<CToolBar*>::iterator it = std::find(m_ToolBars.begin(), m_ToolBars.end(), pToolBar);
	if (it == m_ToolBars.end())
		m_ToolBars.push_back(pToolBar);
	return true;
}

bool CMPMenu::RemoveToolBar(CToolBar* pToolBar)
{
	std::vector<CToolBar*>::iterator it = std::find(m_ToolBars.begin(), m_ToolBars.end(), pToolBar);
	if (it != m_ToolBars.end())
	{
		m_ToolBars.erase(it);
		return true;
	}
	return false;
}

bool CMPMenu::RemoveToolBars(CWnd* pOwner)
{
	if (!pOwner)
		return false;
	for (int i = (int)m_ToolBars.size() - 1; i >= 0; --i)
	{
		CToolBar* pToolBar = m_ToolBars[i];
		if (pToolBar)
		{
			for (CWnd* pParent = pToolBar->GetParent(); pParent; pParent = pParent->GetParent())
			{
				if (pParent == pOwner)
				{
					m_ToolBars.erase(m_ToolBars.begin() + i);
					break;
				}
			}
		}
		else
			m_ToolBars.erase(m_ToolBars.begin() + i);
	}
	return true;
}

bool CMPMenu::GetItemSize(LPCTSTR lpszText, WORD nCommand, int nTextWidth, SIZE& size, HDC hDC)
{
	SIZE textSize = {0, 0};
	GetTextSize(lpszText, textSize, hDC);
	SIZE accelSize = {0, 0};
	int nWidth = 0;
	std::vector<CMPAccelerator>::iterator it =
		std::find(m_Accelerators.begin(), m_Accelerators.end(), nCommand);
	if (it != m_Accelerators.end())
	{
		CString str;
		GetAcceleratorText(&*it, str);
		GetTextSize(str.GetString(), accelSize, hDC);
		nWidth = accelSize.cx + nTextWidth + 20;
	}
	size.cx = max(nWidth, textSize.cx) + 24;
	size.cy = max(textSize.cy, accelSize.cy) + 9;
	return true;
}

CMPMenuData::~CMPMenuData()
{
	for (int i = (int)items.size() - 1; i >= 0; --i)
		delete items[i];
	items.clear();
}

LRESULT CMPMenu::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
	std::vector<CMPMenuData*>::iterator it = std::find_if(m_Menus.begin(), m_Menus.end(), MenuHandleEquals((HMENU)wParam));
	if (it != m_Menus.end())
	{
		CMPMenuData* pMenu = *it;
		m_Menus.erase(it);
		delete pMenu;
	}
	return 0;
}

void CMPMenu::OnInitMenuPopup(CMenu* pMenu, UINT nIndex, BOOL bSystemMenu)
{
	if (!bSystemMenu)
		ConvertMenu(pMenu->GetSafeHmenu());
}

bool CMPMenu::AddKeyName(WORD nKey, LPCTSTR lpszName)
{
	std::vector<CMPKeyName>::iterator it = std::find(m_KeyNames.begin(), m_KeyNames.end(), nKey);
	if (it != m_KeyNames.end())
		return false;
	m_KeyNames.push_back(CMPKeyName(lpszName, nKey));
	return true;
}

bool CMPMenu::AddAccelerators(HACCEL hAccel)
{
	if (!hAccel)
		return false;
	int nCount = CopyAcceleratorTable(hAccel, NULL, 0);
	if (nCount <= 0)
		return false;
	ACCEL* pAccel = new ACCEL[nCount];
	if (!pAccel)
		return false;
	nCount = CopyAcceleratorTable(hAccel, pAccel, nCount);
	for (int i = 0; i < nCount; ++i)
		m_Accelerators.push_back(CMPAccelerator(pAccel[i]));
	std::sort(m_Accelerators.begin(), m_Accelerators.end());
	m_Accelerators.erase(std::unique(m_Accelerators.begin(), m_Accelerators.end()), m_Accelerators.end());
	delete[] pAccel;
	return true;
}

CMPMenu::CMPMenu()
{
	AddKeyName(VK_BACK, "Backspace");
	AddKeyName(VK_TAB, "Tab");
	AddKeyName(VK_CLEAR, "Clear");
	AddKeyName(VK_RETURN, "Enter");
	AddKeyName(VK_ESCAPE, "ESC");
	AddKeyName(VK_SPACE, "Space");
	AddKeyName(VK_PRIOR, "Page Up");
	AddKeyName(VK_NEXT, "Page Down");
	AddKeyName(VK_END, "End");
	AddKeyName(VK_HOME, "Home");
	AddKeyName(VK_LEFT, "Left");
	AddKeyName(VK_RIGHT, "Right");
	AddKeyName(VK_UP, "Up");
	AddKeyName(VK_DOWN, "Down");
	AddKeyName(VK_SELECT, "Select");
	AddKeyName(VK_PRINT, "Print");
	AddKeyName(VK_EXECUTE, "Execute");
	AddKeyName(VK_SNAPSHOT, "PrtScrn");
	AddKeyName(VK_INSERT, "Insert");
	AddKeyName(VK_DELETE, "Delete");
	AddKeyName(VK_HELP, "Help");
	for (int i = 0; i < 24; ++i)
	{
		CString str;
		str.Format("F%d", i + 1);
		AddKeyName(VK_F1 + i, str.GetString());
	}
}

CMPMenu::~CMPMenu()
{
}

void CMPOwnerDrawMenuItem::DrawItem(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu)
{
	CRect rect(pDraw->rcItem);
	CRect gutter = rect;
	CRect text = rect;
	gutter.right = gutter.left + 24;
	text.left += 24;

	CBrush gutterBrush(Lighten(100, GetSysColor(COLOR_BTNFACE)));
	::FillRect(pDraw->hDC, &gutter, gutterBrush);
	CBrush textBrush(GetSysColor(COLOR_MENU));
	::FillRect(pDraw->hDC, &text, textBrush);
	::SetBkMode(pDraw->hDC, TRANSPARENT);

	if (m_nFlags & Separator)
		DrawSeparator(pDraw, pMenu, text);
	else if (pDraw->itemState & ODS_DISABLED)
		DrawDisabled(pDraw, pMenu, text);
	else if (pDraw->itemState & ODS_SELECTED)
		DrawSelected(pDraw, pMenu, text);
	else
		DrawNormal(pDraw, pMenu, text);
}

void CMPOwnerDrawMenuItem::DrawNormal(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect)
{
	CRect text = rect;
	text.left += 6;
	CRect gutter = rect;
	gutter.right = gutter.left;
	gutter.left -= 24;
	if (pDraw->itemState & ODS_CHECKED)
	{
		CRect check = gutter;
		check.InflateRect(-1, -1);
		CPen pen(PS_SOLID, 1, Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
		CBrush brush(Lighten(200, GetSysColor(COLOR_HIGHLIGHT)));
		HGDIOBJ hOldBrush = ::SelectObject(pDraw->hDC, brush);
		HGDIOBJ hOldPen = ::SelectObject(pDraw->hDC, pen);
		::Rectangle(pDraw->hDC, check.left, check.top, check.right, check.bottom);
		::SelectObject(pDraw->hDC, hOldPen);
		::SelectObject(pDraw->hDC, hOldBrush);
	}

	CSize size;
	HICON hIcon = g_Menu.GetIcon((WORD)pDraw->itemID, 0, &size);
	if (hIcon)
	{
		CRect icon = gutter;
		icon.left += (gutter.Width() - size.cx) / 2;
		icon.top += (gutter.Height() - size.cy) / 2;
		icon.right = icon.left + size.cx;
		icon.bottom = icon.top + size.cy;
		icon.OffsetRect(0, 1);
		::DrawIconEx(pDraw->hDC, icon.left, icon.top, hIcon,
			size.cx, size.cy, 0, NULL, DI_NORMAL);
		::DestroyIcon(hIcon);
	}
	else if (pDraw->itemState & ODS_CHECKED)
	{
		size = CSize(7, 6);
		CRect check = gutter;
		check.left += (gutter.Width() - size.cx) / 2;
		check.top += (gutter.Height() - size.cy) / 2;
		check.right = check.left + size.cx;
		check.bottom = check.top + size.cy;
		check.OffsetRect(0, 1);
		DrawCheck(pDraw->hDC, check.left, check.top, RGB(0, 0, 0));
	}

	UINT nFormat = DT_VCENTER | DT_SINGLELINE | DT_EXPANDTABS;
	if (pDraw->itemState & ODS_NOACCEL)
		nFormat |= DT_HIDEPREFIX;
	::DrawText(pDraw->hDC, m_sText.GetString(), -1, &text, nFormat);
	DrawAccelerator(pDraw, pMenu, rect);
}

void CMPOwnerDrawMenuItem::DrawDisabled(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect)
{
	CRect text = rect;
	text.left += 6;
	CRect gutter = rect;
	gutter.right = gutter.left;
	gutter.left -= 24;
	if (pDraw->itemState & ODS_CHECKED)
	{
		CRect check = gutter;
		check.InflateRect(-1, -1);
		CPen pen(PS_SOLID, 1, Darken(40, GetSysColor(COLOR_BTNSHADOW)));
		CBrush brush(Lighten(200, GetSysColor(COLOR_BTNSHADOW)));
		HGDIOBJ hOldBrush = ::SelectObject(pDraw->hDC, brush);
		HGDIOBJ hOldPen = ::SelectObject(pDraw->hDC, pen);
		::Rectangle(pDraw->hDC, check.left, check.top, check.right, check.bottom);
		::SelectObject(pDraw->hDC, hOldPen);
		::SelectObject(pDraw->hDC, hOldBrush);
	}

	CSize size;
	HICON hIcon = g_Menu.GetIcon((WORD)pDraw->itemID, 2, &size);
	if (hIcon)
	{
		CRect icon = gutter;
		icon.left += (gutter.Width() - size.cx) / 2;
		icon.top += (gutter.Height() - size.cy) / 2;
		icon.right = icon.left + size.cx;
		icon.bottom = icon.top + size.cy;
		icon.OffsetRect(0, 1);
		::DrawIconEx(pDraw->hDC, icon.left, icon.top, hIcon,
			size.cx, size.cy, 0, NULL, DI_NORMAL);
		::DestroyIcon(hIcon);
	}
	else if ((hIcon = g_Menu.GetIcon((WORD)pDraw->itemID, 0, &size)) != NULL)
	{
		CRect icon = gutter;
		icon.left += (gutter.Width() - size.cx) / 2;
		icon.top += (gutter.Height() - size.cy) / 2;
		icon.right = icon.left + size.cx;
		icon.bottom = icon.top + size.cy;
		icon.OffsetRect(0, 1);
		CBrush shadow(Darken(50, GetSysColor(COLOR_BTNFACE)));
		::DrawState(pDraw->hDC, shadow, NULL, (LPARAM)hIcon, 0,
			icon.left, icon.top, size.cx, size.cy, DST_ICON | DSS_MONO);
		::DestroyIcon(hIcon);
	}
	else if (pDraw->itemState & ODS_CHECKED)
	{
		size = CSize(7, 6);
		CRect check = gutter;
		check.left += (gutter.Width() - size.cx) / 2;
		check.top += (gutter.Height() - size.cy) / 2;
		check.right = check.left + size.cx;
		check.bottom = check.top + size.cy;
		check.OffsetRect(0, 1);
		DrawCheck(pDraw->hDC, check.left, check.top, RGB(96, 96, 96));
	}

	UINT nFormat = DT_VCENTER | DT_SINGLELINE | DT_EXPANDTABS;
	if (pDraw->itemState & ODS_NOACCEL)
		nFormat |= DT_HIDEPREFIX;
	COLORREF oldColor = ::GetTextColor(pDraw->hDC);
	::SetTextColor(pDraw->hDC, GetSysColor(COLOR_GRAYTEXT));
	::DrawText(pDraw->hDC, m_sText.GetString(), -1, &text, nFormat);
	DrawAccelerator(pDraw, pMenu, rect);
	::SetTextColor(pDraw->hDC, oldColor);
}

void CMPOwnerDrawMenuItem::DrawSelected(LPDRAWITEMSTRUCT pDraw, CMPMenuData* pMenu, CRect rect)
{
	CRect text = rect;
	text.left += 6;
	CRect gutter = rect;
	gutter.right = gutter.left;
	gutter.left -= 24;
	CPen pen(PS_SOLID, 1, Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
	CBrush brush(Lighten(150, GetSysColor(COLOR_HIGHLIGHT)));
	HGDIOBJ hOldPen = ::SelectObject(pDraw->hDC, pen);
	HGDIOBJ hOldBrush = ::SelectObject(pDraw->hDC, brush);
	::Rectangle(pDraw->hDC, pDraw->rcItem.left + 1, pDraw->rcItem.top,
		pDraw->rcItem.right - 1, pDraw->rcItem.bottom);
	::SelectObject(pDraw->hDC, hOldBrush);
	::SelectObject(pDraw->hDC, hOldPen);

	CSize size;
	HICON hIcon = g_Menu.GetIcon((WORD)pDraw->itemID, 1, &size);
	if (hIcon)
	{
		CRect icon = gutter;
		icon.left += (gutter.Width() - size.cx) / 2;
		icon.top += (gutter.Height() - size.cy) / 2;
		icon.right = icon.left + size.cx;
		icon.bottom = icon.top + size.cy;
		icon.OffsetRect(0, 1);
		CBrush shadow(Darken(30, GetSysColor(COLOR_BTNSHADOW)));
		ICONINFO info = {0};
		GetIconInfo(hIcon, &info);
		if (pDraw->itemState & ODS_CHECKED)
		{
			::DrawIconEx(pDraw->hDC, icon.left, icon.top, hIcon,
				size.cx, size.cy, 0, NULL, DI_NORMAL);
		}
		else
		{
			::DrawState(pDraw->hDC, shadow, NULL, (LPARAM)info.hbmMask, 0,
				icon.left + 1, icon.top + 1, size.cx, size.cy, DST_BITMAP | DSS_MONO);
			::DrawIconEx(pDraw->hDC, icon.left - 1, icon.top - 1, hIcon,
				size.cx, size.cy, 0, NULL, DI_NORMAL);
		}
		::DeleteObject(info.hbmColor);
		::DeleteObject(info.hbmMask);
		::DestroyIcon(hIcon);
	}
	else if (pDraw->itemState & ODS_CHECKED)
	{
		size = CSize(7, 6);
		CRect check = gutter;
		check.left += (gutter.Width() - size.cx) / 2;
		check.top += (gutter.Height() - size.cy) / 2;
		check.right = check.left + size.cx;
		check.bottom = check.top + size.cy;
		check.OffsetRect(0, 1);
		DrawCheck(pDraw->hDC, check.left, check.top, RGB(0, 0, 0));
	}

	UINT nFormat = DT_VCENTER | DT_SINGLELINE | DT_EXPANDTABS;
	if (pDraw->itemState & ODS_NOACCEL)
		nFormat |= DT_HIDEPREFIX;
	::DrawText(pDraw->hDC, m_sText.GetString(), -1, &text, nFormat);
	DrawAccelerator(pDraw, pMenu, rect);
}

bool CMPMenu::ConvertMenu(HMENU hMenu)
{
	if (!hMenu)
		return false;

	std::vector<CMPMenuData*>::iterator itMenu =
		std::find_if(m_Menus.begin(), m_Menus.end(), MenuHandleEquals(hMenu));
	if (itMenu != m_Menus.end())
	{
		CMPMenuData* pOldMenu = *itMenu;
		m_Menus.erase(itMenu);
		delete pOldMenu;
	}
	// The retail code constructs this string before allocating the popup data.
	CString sText;
	CMPMenuData* pMenu = new CMPMenuData;
	pMenu->hMenu = hMenu;
	m_Menus.push_back(pMenu);
	CString sAccelerator;

	HDC hScreenDC = ::GetDC(NULL);
	HDC hDC = ::CreateCompatibleDC(hScreenDC);
	NONCLIENTMETRICS metrics = {0};
	metrics.cbSize = sizeof(metrics);
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, 0, &metrics, 0);
	CFont font;
	font.CreateFontIndirect(&metrics.lfMenuFont);
	CFont boldFont;
	metrics.lfMenuFont.lfWeight = FW_BOLD;
	boldFont.CreateFontIndirect(&metrics.lfMenuFont);

	int nCount = ::GetMenuItemCount(hMenu);
	int nTextWidth = 0;
	char szText[256];
	MENUITEMINFO info;
	for (int i = 0; i < nCount; ++i)
	{
		memset(&info, 0, sizeof(info));
		info.cbSize = sizeof(info);
		info.fMask = MIIM_STATE;
		::GetMenuItemInfo(hMenu, i, TRUE, &info);
		::GetMenuString(hMenu, i, szText, sizeof(szText), MF_BYPOSITION);
		szText[sizeof(szText) - 1] = '\0';
		char* pTab = strchr(szText, '\t');
		if (pTab)
			*pTab = '\0';
		char* pNewline = strchr(szText, '\n');
		if (pNewline)
			*pNewline = '\t';

		HGDIOBJ hOldFont;
		if (info.fState & MFS_DEFAULT)
			hOldFont = ::SelectObject(hDC, boldFont);
		else
			hOldFont = ::SelectObject(hDC, font);
		SIZE size;
		GetTextSize(szText, size, hDC);
		::SelectObject(hDC, hOldFont);
		nTextWidth = max(nTextWidth, size.cx);
	}

	pMenu->nTextWidth = nTextWidth + 20;
	for (int i = 0; i < nCount; ++i)
	{
		memset(&info, 0, sizeof(info));
		info.cbSize = sizeof(info);
		info.fMask = MIIM_STATE | MIIM_ID | MIIM_SUBMENU | MIIM_TYPE;
		::GetMenuItemInfo(hMenu, i, TRUE, &info);
		::GetMenuString(hMenu, i, szText, sizeof(szText), MF_BYPOSITION);
		szText[sizeof(szText) - 1] = '\0';
		char* pTab = strchr(szText, '\t');
		if (pTab)
			*pTab = '\0';
		char* pNewline = strchr(szText, '\n');
		if (pNewline)
			*pNewline = '\t';

		std::vector<CMPAccelerator>::iterator it =
			std::find(m_Accelerators.begin(), m_Accelerators.end(), info.wID);
		if (it != m_Accelerators.end())
			GetAcceleratorText(&*it, sAccelerator);
		else
			sAccelerator.Empty();
		HGDIOBJ hOldFont;
		if (info.fState & MFS_DEFAULT)
			hOldFont = ::SelectObject(hDC, boldFont);
		else
			hOldFont = ::SelectObject(hDC, font);
		SIZE size;
		GetItemSize(szText, (WORD)info.wID, nTextWidth, size, hDC);
		::SelectObject(hDC, hOldFont);

		info.fType |= MFT_OWNERDRAW;
		info.fMask |= MIIM_DATA;
		int cx = 0;
		int cy;
		if (info.fType & MFT_SEPARATOR)
			cy = 5;
		else if (info.hSubMenu)
		{
			cy = size.cy;
			cx = size.cx + 15;
		}
		else
		{
			cy = size.cy;
			cx = size.cx;
		}
		CMPMenuItem* pItem = new CMPOwnerDrawMenuItem(szText, sAccelerator.GetString(), info.fType, cx, cy);
		pMenu->items.push_back(pItem);
		info.dwItemData = (ULONG_PTR)pItem;
		::SetMenuItemInfo(hMenu, i, TRUE, &info);
	}

	::DeleteDC(hDC);
	::ReleaseDC(NULL, hScreenDC);
	return true;
}
