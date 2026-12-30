// The drop down list of a CHeaderComboBox: keys and mouse skip the headers. See HeaderListBox.h about the names.
#include "stdafx.h"
#include "HeaderListBox.h"
#include "GDBEditGDIMgr.h"

IMPLEMENT_DYNAMIC(CHeaderListBox, CListBox)
CHeaderListBox::CHeaderListBox()
{
	m_pComboBox = NULL;
}

CHeaderListBox::~CHeaderListBox()
{
}

BEGIN_MESSAGE_MAP(CHeaderListBox, CListBox)
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_KEYDOWN()
	ON_CONTROL_REFLECT_EX(LBN_SELCHANGE, OnSelChange)
END_MESSAGE_MAP()

void CHeaderListBox::OnLButtonDown(UINT nFlags, CPoint point)
{
	CPoint pt;
	::GetCursorPos(&pt);
	ScreenToClient(&pt);
	BOOL bOutside;
	ItemFromPoint(pt, bOutside);
	if (bOutside)
	{
		Default();
		return;
	}
	int nItem = GetCurSel();
	if (nItem == LB_ERR)
		return;
	CHeaderItem* pItem = (CHeaderItem*)GetItemData(nItem);
	if (pItem && !pItem->m_bHeader)
		Default();
}

void CHeaderListBox::DrawItem(LPDRAWITEMSTRUCT pDraw)
{
	CHeaderItem* pItem = (CHeaderItem*)pDraw->itemData;
	if (!pItem || pItem == (CHeaderItem*)-1)
		return;
	CRect rc(pDraw->rcItem);
	HGDIOBJ hOldFont;
	::SetBkMode(pDraw->hDC, TRANSPARENT);
	if (pItem->m_bHeader)
	{
		rc.left += 4;
		hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetBoldFont());
		::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_BTNTEXT));
		::FillRect(pDraw->hDC, &pDraw->rcItem, ::GetSysColorBrush(COLOR_WINDOW));
	}
	else
	{
		rc.left += 18;
		hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetNormalFont());
		if (pDraw->itemState & ODS_SELECTED)
		{
			::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_HIGHLIGHTTEXT));
			::FillRect(pDraw->hDC, &pDraw->rcItem, ::GetSysColorBrush(COLOR_HIGHLIGHT));
		}
		else
		{
			::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_BTNTEXT));
			::FillRect(pDraw->hDC, &pDraw->rcItem, ::GetSysColorBrush(COLOR_WINDOW));
		}
	}
	::DrawText(pDraw->hDC, pItem->m_sText.c_str(), -1, &rc, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	if (hOldFont)
		::SelectObject(pDraw->hDC, hOldFont);
}

void CHeaderListBox::MeasureItem(LPMEASUREITEMSTRUCT pMeasure)
{
	pMeasure->itemHeight = 20;
}

void CHeaderListBox::DeleteItem(LPDELETEITEMSTRUCT pDelete)
{
	CHeaderItem* pItem = (CHeaderItem*)pDelete->itemData;
	if (pItem)
		delete pItem;
	CListBox::DeleteItem(pDelete);
}

void CHeaderListBox::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	switch (nChar)
	{
	case VK_HOME:
		if (m_pComboBox)
			m_pComboBox->SetCurSel(1);
		return;
	case VK_NEXT:
		{
			Default();
			int nItem = GetCurSel();
			if (nItem == LB_ERR)
				return;
			if (nItem < GetCount() - 1)
			{
				CHeaderItem* pItem = (CHeaderItem*)GetItemData(nItem);
				if (pItem && pItem->m_bHeader && m_pComboBox)
					m_pComboBox->SetCurSel(nItem + 1);
			}
			return;
		}
	case VK_PRIOR:
		{
			Default();
			int nItem = GetCurSel();
			if (nItem == LB_ERR)
				return;
			if (nItem >= 0)
			{
				CHeaderItem* pItem = (CHeaderItem*)GetItemData(nItem);
				if (pItem && pItem->m_bHeader && m_pComboBox)
					m_pComboBox->SetCurSel(nItem == 0 ? 1 : nItem - 1);
			}
			return;
		}
	case VK_UP:
		{
			int nItem = GetCurSel();
			if (nItem == LB_ERR)
				break;
			if (nItem > 0)
			{
				int nNewItem = nItem - 1;
				CHeaderItem* pItem = (CHeaderItem*)GetItemData(nNewItem);
				if (pItem && pItem->m_bHeader)
				{
					if (nItem == 1)
						nNewItem = 2;
					SetCurSel(nNewItem);
					Default();
					return;
				}
			}
			break;
		}
	case VK_DOWN:
		{
			int nItem = GetCurSel();
			if (nItem == LB_ERR)
				break;
			if (nItem < GetCount() - 1)
			{
				++nItem;
				CHeaderItem* pItem = (CHeaderItem*)GetItemData(nItem);
				if (pItem && pItem->m_bHeader)
					SetCurSel(nItem);
			}
			break;
		}
	}
	Default();
}

void CHeaderListBox::OnLButtonDblClk(UINT nFlags, CPoint point)
{
}

BOOL CHeaderListBox::OnSelChange()
{
	return FALSE;
}
