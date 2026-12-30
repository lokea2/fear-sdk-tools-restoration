// The list of all Flags attributes in the find dialog. See GDBEditTypeFlagsFindComboBox.h about the names.
#include "stdafx.h"
#include "GDBEditTypeFlagsFindComboBox.h"
#include "GDBEditSchema.h"
#include "GDBEditGDIMgr.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFlagsFindComboBox, CHeaderComboBox)
CGDBEditTypeFlagsFindComboBox::CGDBEditTypeFlagsFindComboBox()
{
}

CGDBEditTypeFlagsFindComboBox::~CGDBEditTypeFlagsFindComboBox()
{
}

BEGIN_MESSAGE_MAP(CGDBEditTypeFlagsFindComboBox, CHeaderComboBox)
	ON_CONTROL_REFLECT(CBN_SELENDOK, OnSelChange)
END_MESSAGE_MAP()

// "schema - attribute", the schema in bold
void CGDBEditTypeFlagsFindComboBox::DrawItem(LPDRAWITEMSTRUCT pDraw)
{
	CGDBEditTypeFlagsFindItem* pItem = (CGDBEditTypeFlagsFindItem*)pDraw->itemData;
	if (!pItem || pItem == (CGDBEditTypeFlagsFindItem*)-1)
		return;
	if (!pItem->m_pAttribData)
		return;
	CRect rc(&pDraw->rcItem);
	::SetBkMode(pDraw->hDC, TRANSPARENT);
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
	rc.left += 4;
	::SelectObject(pDraw->hDC, g_GDIMgr.GetBoldFont());
	::DrawText(pDraw->hDC, pItem->m_pAttribData->m_pSchema->GetName(), -1, &rc, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	::DrawText(pDraw->hDC, pItem->m_pAttribData->m_pSchema->GetName(), -1, &rc, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_CALCRECT);
	rc.left = rc.right;
	rc.right = pDraw->rcItem.right;
	rc.top = pDraw->rcItem.top;
	rc.bottom = pDraw->rcItem.bottom;
	HGDIOBJ hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetNormalFont());
	::DrawText(pDraw->hDC, L" - ", -1, &rc, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	::DrawText(pDraw->hDC, L" - ", -1, &rc, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_CALCRECT);
	rc.left = rc.right;
	rc.right = pDraw->rcItem.right;
	rc.top = pDraw->rcItem.top;
	rc.bottom = pDraw->rcItem.bottom;
	::DrawText(pDraw->hDC, pItem->m_pAttribData->GetName(), -1, &rc, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	if (hOldFont)
		::SelectObject(pDraw->hDC, hOldFont);
	::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_BTNTEXT));
}
