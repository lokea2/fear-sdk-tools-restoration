#include "stdafx.h"
#include "MPListCtrl.h"

IMPLEMENT_DYNAMIC(CMPListCtrl, CListCtrl)

CMPListCtrl::CMPListCtrl()
{
}

CMPListCtrl::~CMPListCtrl()
{
}

BEGIN_MESSAGE_MAP(CMPListCtrl, CListCtrl)
	ON_MESSAGE(LCM_CHECK_CHANGED, OnCheckChanged)
	ON_NOTIFY_REFLECT(NM_CLICK, OnClick)
	ON_NOTIFY_REFLECT(NM_DBLCLK, OnClick)
	ON_NOTIFY_REFLECT(LVN_KEYDOWN, OnKeyDown)
END_MESSAGE_MAP()

inline uint32 CMPListCtrl::GetKeyFlags()
{
	uint32 nFlags = 0;
	if(GetAsyncKeyState(VK_CONTROL) & 0x8000)
		nFlags |= KEY_CTRL;
	if(GetAsyncKeyState(VK_SHIFT) & 0x8000)
		nFlags |= KEY_SHIFT;
	if(GetAsyncKeyState(VK_SPACE) & 0x8000)
		nFlags |= KEY_SPACE;
	return nFlags;
}

void CMPListCtrl::OnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	CPoint ptCursor;
	GetCursorPos(&ptCursor);
	ScreenToClient(&ptCursor);

	UINT nHitFlags;
	int nItem = HitTest(ptCursor, &nHitFlags);
	if(nHitFlags == LVHT_ONITEMSTATEICON)
	{
		uint32 nFlags = GetKeyFlags();

		// the list changes the check after this
		LockWindowUpdate();
		PostMessage(LCM_CHECK_CHANGED, nItem, nFlags);
	}
}

void CMPListCtrl::OnKeyDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLVKEYDOWN pKeyDown = (LPNMLVKEYDOWN)pNMHDR;
	*pResult = 0;

	switch(pKeyDown->wVKey)
	{
	case VK_SPACE:
		{
			uint32 nFlags = GetKeyFlags();

			int nItem = GetSelectionMark();
			if(GetSelectedCount() > 1)
			{
				bool bCheck = GetCheck(nItem) != 0;
				SetCheck(nItem, !bCheck);
			}

			LockWindowUpdate();
			PostMessage(LCM_CHECK_CHANGED, nItem, nFlags);
		}
		break;

	case 'A':
		if(GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for(int nItem = 0; nItem < GetItemCount(); nItem++)
				SetItemState(nItem, LVIS_SELECTED, LVIS_SELECTED);
		}
		break;

	case 'Q':
		if(GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for(int nItem = 0; nItem < GetItemCount(); nItem++)
				SetItemState(nItem, 0, LVIS_SELECTED | LVIS_FOCUSED);
		}
		break;
	}
}

LRESULT CMPListCtrl::OnCheckChanged(WPARAM wParam, LPARAM lParam)
{
	int nItem = (int)wParam;
	bool bCheck = GetCheck(nItem) != 0;

	if(GetItemState(nItem, LVIS_SELECTED) & LVIS_SELECTED)
	{
		int nSelected = -1;
		for(uint32 nCurr = 0; nCurr < GetSelectedCount(); nCurr++)
		{
			nSelected = GetNextItem(nSelected, LVNI_SELECTED);
			SetCheck(nSelected, bCheck);
		}
	}
	else
	{
		for(int nCurr = 0; nCurr < GetItemCount(); nCurr++)
			SetItemState(nCurr, 0, LVIS_SELECTED | LVIS_FOCUSED);
		SetItemState(nItem, LVIS_SELECTED, LVIS_SELECTED);
	}

	::LockWindowUpdate(NULL);
	return 0;
}
