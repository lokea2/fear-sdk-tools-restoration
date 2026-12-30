#include "stdafx.h"
#include "GDBEditTypeStringIDValueList.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeStringIDValueList, CListBox)
BEGIN_MESSAGE_MAP(CGDBEditTypeStringIDValueList, CListBox)
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()

CGDBEditTypeStringIDValueList::CGDBEditTypeStringIDValueList()
{
}

CGDBEditTypeStringIDValueList::~CGDBEditTypeStringIDValueList()
{
}

void CGDBEditTypeStringIDValueList::OnMouseMove(UINT nFlags, CPoint pt)
{
	BOOL bOutside;
	UINT nItem = ItemFromPoint(pt, bOutside);
	CRect rcItem;
	GetItemRect(nItem, rcItem);
	CRect rc;
	GetClientRect(rc);
	if (rcItem.bottom < rc.bottom)
		SetCurSel(nItem);
	Default();
}

void CGDBEditTypeStringIDValueList::OnLButtonDown(UINT nFlags, CPoint pt)
{
	BOOL bOutside;
	UINT nItem = ItemFromPoint(pt, bOutside);
	CRect rcItem;
	GetItemRect(nItem, rcItem);
	CRect rc;
	GetClientRect(rc);
	if (rcItem.bottom < rc.bottom)
		SetCurSel(nItem);
	GetParent()->SendMessage(WM_STRINGID_ACCEPT);
	Default();
}

BOOL CGDBEditTypeStringIDValueList::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	BOOL bHandled = Default();
	CPoint ptCursor;
	::GetCursorPos(&ptCursor);
	ScreenToClient(&ptCursor);
	BOOL bOutside;
	UINT nItem = ItemFromPoint(ptCursor, bOutside);
	CRect rcItem;
	GetItemRect(nItem, rcItem);
	CRect rc;
	GetClientRect(rc);
	if (rcItem.bottom < rc.bottom)
		SetCurSel(nItem);
	return bHandled;
}
