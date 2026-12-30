// A combo box whose list has headers that cannot be selected. See HeaderComboBox.h about the names.
#include "stdafx.h"
#include "HeaderComboBox.h"
#include "GDBEditGDIMgr.h"

IMPLEMENT_DYNAMIC(CHeaderComboBox, CComboBox)
CHeaderComboBox::CHeaderComboBox()
{
}

CHeaderComboBox::~CHeaderComboBox()
{
}

BEGIN_MESSAGE_MAP(CHeaderComboBox, CComboBox)
	ON_CONTROL_REFLECT(CBN_SELENDOK, OnSelChange)
END_MESSAGE_MAP()

// Shows the text of the first line from the selection on that is not a header
void CHeaderComboBox::OnSelChange()
{
	int nItem = GetCurSel();
	if (nItem == CB_ERR)
		return;
	for (; nItem < GetCount(); ++nItem)
	{
		CHeaderItem* pItem = (CHeaderItem*)GetItemData(nItem);
		if (!pItem)
			break;
		if (!pItem->m_bHeader)
		{
			SetWindowText(pItem->m_sText.c_str());
			break;
		}
	}
}

void CHeaderComboBox::DrawItem(LPDRAWITEMSTRUCT pDraw)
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

void CHeaderComboBox::MeasureItem(LPMEASUREITEMSTRUCT pMeasure)
{
	pMeasure->itemHeight = 20;
}
