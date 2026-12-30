#include "stdafx.h"
#include "CheckBoxListCtrl.h"

IMPLEMENT_DYNAMIC(CCheckBoxListCtrl, CListCtrl)

CCheckBoxListCtrl::CCheckBoxListCtrl()
{
}

CCheckBoxListCtrl::~CCheckBoxListCtrl()
{
}

BEGIN_MESSAGE_MAP(CCheckBoxListCtrl, CListCtrl)
	ON_MESSAGE(WM_CHECKBOXLIST_CHANGED, OnCheckChanged)
	ON_NOTIFY_REFLECT(NM_CLICK, OnClick)
	ON_NOTIFY_REFLECT(NM_DBLCLK, OnClick)
	ON_NOTIFY_REFLECT(LVN_KEYDOWN, OnKeyDown)
END_MESSAGE_MAP()

static UINT GetKeyFlags()
{
	UINT nFlags = 0;
	if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		nFlags |= CHECKBOXLIST_CONTROL;
	if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
		nFlags |= CHECKBOXLIST_SHIFT;
	if (GetAsyncKeyState(VK_SPACE) & 0x8000)
		nFlags |= CHECKBOXLIST_SPACE;
	return nFlags;
}

void CCheckBoxListCtrl::OnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	CPoint pt;
	GetCursorPos(&pt);
	ScreenToClient(&pt);
	UINT nHitFlags;
	int nItem = HitTest(pt, &nHitFlags);
	if (nHitFlags == LVHT_ONITEMSTATEICON)
	{
		UINT nFlags = GetKeyFlags();
		LockWindowUpdate();
		PostMessage(WM_CHECKBOXLIST_CHANGED, nItem, nFlags);
	}
}

LRESULT CCheckBoxListCtrl::OnCheckChanged(WPARAM wParam, LPARAM lParam)
{
	bool bCheck = GetCheck((int)wParam) != 0;
	uint32 i = 0;
	if (GetItemState((int)wParam, LVIS_SELECTED) & LVIS_SELECTED)
	{
		int nItem = -1;
		for (i = 0; i < GetSelectedCount(); ++i)
		{
			nItem = GetNextItem(nItem, LVNI_SELECTED);
			SetCheck(nItem, bCheck);
		}
	}
	else
	{
		for (int i = 0; i < GetItemCount(); ++i)
			SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		SetItemState((int)wParam, LVIS_SELECTED, LVIS_SELECTED);
	}
	UnlockWindowUpdate();
	return 0;
}

void CCheckBoxListCtrl::OnKeyDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLVKEYDOWN pKeyDown = (LPNMLVKEYDOWN)pNMHDR;
	*pResult = 0;
	switch (pKeyDown->wVKey)
	{
	case VK_SPACE:
		{
			int nItem = GetSelectionMark();
			if (nItem != -1)
			{
				SetCheck(nItem, !GetCheck(nItem));
				UINT nFlags = GetKeyFlags();
				LockWindowUpdate();
				PostMessage(WM_CHECKBOXLIST_CHANGED, nItem, nFlags);
				*pResult = 1;
			}
		}
		break;
	case 'A':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			SetItemState(-1, LVIS_SELECTED, LVIS_SELECTED);
		break;
	}
}
