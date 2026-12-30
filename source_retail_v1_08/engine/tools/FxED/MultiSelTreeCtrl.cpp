//------------------------------------------------------------------
//
//   MODULE  : MULTISELTREECTRL.CPP
//
//   PURPOSE : Implements class CMultiSelTreeCtrl
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "resource.h"
#include "MultiSelTreeCtrl.h"
#include "ltstrutils.h"
#include "MFCUtil.h"

static UINT s_nFindDialogMessage = RegisterWindowMessage(FINDMSGSTRING);

BEGIN_MESSAGE_MAP(CMultiSelTreeCtrl, CTreeCtrl)
	//{{AFX_MSG_MAP(CMultiSelTreeCtrl)
	ON_WM_SETFOCUS()
	ON_WM_KILLFOCUS()
	ON_WM_KEYDOWN()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_RBUTTONDOWN()
	ON_WM_RBUTTONUP()
	ON_NOTIFY_REFLECT_EX(TVN_ITEMEXPANDING, OnItemExpanding)
	ON_NOTIFY_REFLECT(TVN_KEYDOWN, OnTreeKeyDown)
	//}}AFX_MSG_MAP
	ON_REGISTERED_MESSAGE(s_nFindDialogMessage, OnFindDialogMessage)
END_MESSAGE_MAP()

CMultiSelTreeCtrl::CMultiSelTreeCtrl()
{
	m_hAnchor = NULL;
	m_bNotifying = FALSE;
	m_bDragSelecting = FALSE;
	m_pfnFilter = NULL;
	m_pFilterUser = NULL;
	m_pFindDlg = NULL;
}

CMultiSelTreeCtrl::~CMultiSelTreeCtrl()
{
}

// The image of an item tells its type: 0 = group, 2 = effect
int CMultiSelTreeCtrl::GetItemType(HTREEITEM hItem)
{
	int nImage, nSelectedImage;
	GetItemImage(hItem, nImage, nSelectedImage);
	return nImage;
}

HTREEITEM CMultiSelTreeCtrl::GetFirstSelectedItem()
{
	HTREEITEM hItem;
	for (hItem = GetRootItem(); hItem; hItem = GetNextVisibleItem(hItem))
	{
		if (CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED)
			break;
	}
	return hItem;
}

HTREEITEM CMultiSelTreeCtrl::GetNextSelectedItem(HTREEITEM hItem)
{
	for (hItem = GetNextVisibleItem(hItem); hItem; hItem = GetNextVisibleItem(hItem))
	{
		if (CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED)
			break;
	}
	return hItem;
}

uint32 CMultiSelTreeCtrl::GetSelectedCount()
{
	int nCount = 0;
	for (HTREEITEM hItem = GetFirstSelectedItem(); hItem; hItem = GetNextSelectedItem(hItem))
		nCount++;
	return nCount;
}

int CMultiSelTreeCtrl::GetSelectedCount(int nType)
{
	if (!m_pfnFilter)
		return 0;

	int nCount = 0;
	for (HTREEITEM hItem = GetFirstSelectedItem(); hItem; hItem = GetNextSelectedItem(hItem))
	{
		if (m_pfnFilter(this, hItem, nType, m_pFilterUser))
			nCount++;
	}
	return nCount;
}

int CMultiSelTreeCtrl::GetSelectedCountAtDepth(int nDepth)
{
	int nCount = 0;
	for (HTREEITEM hItem = GetFirstSelectedItem(); hItem; hItem = GetNextSelectedItem(hItem))
	{
		int nItemDepth = 0;
		for (HTREEITEM hParent = GetParentItem(hItem); hParent; hParent = GetParentItem(hParent))
			nItemDepth++;

		if (nItemDepth == nDepth)
			nCount++;
	}
	return nCount;
}

void CMultiSelTreeCtrl::GetSelectedItems(CItemList &lstItems)
{
	lstItems.clear();
	for (HTREEITEM hItem = GetFirstSelectedItem(); hItem; hItem = GetNextSelectedItem(hItem))
		lstItems.push_back(hItem);
}

// Moves an item with everything below it under another parent
void CMultiSelTreeCtrl::MoveItem(HTREEITEM hItem, HTREEITEM hNewParent)
{
	if (!hItem)
		return;

	if (GetParentItem(hItem) == hNewParent)
		return;

	int nType = GetItemType(hItem);
	HTREEITEM hNewItem = InsertItem(GetItemText(hItem), nType, nType, hNewParent);
	SetItemData(hNewItem, GetItemData(hItem));

	HTREEITEM hChild;
	while ((hChild = GetChildItem(hItem)) != NULL)
		MoveItem(hChild, hNewItem);

	DeleteItem(hItem);
}

UINT CMultiSelTreeCtrl::GetItemState(HTREEITEM hItem, UINT nStateMask)
{
	UINT nState = CTreeCtrl::GetItemState(hItem, nStateMask & ~TVIS_FOCUSED);
	if (nStateMask & TVIS_FOCUSED)
	{
		if (GetSelectedItem() == hItem)
			nState |= TVIS_FOCUSED;
	}
	return nState;
}

LRESULT CMultiSelTreeCtrl::NotifyParent(LPNMHDR pNMHDR)
{
	BOOL bNotifying = m_bNotifying;
	m_bNotifying = TRUE;
	LRESULT lResult = GetParent()->SendMessage(WM_NOTIFY, pNMHDR->idFrom, (LPARAM)pNMHDR);
	m_bNotifying = bNotifying;
	return lResult;
}

HTREEITEM CMultiSelTreeCtrl::GetNextTreeItem(HTREEITEM hItem)
{
	if (!hItem)
		return GetRootItem();

	HTREEITEM hNext = GetChildItem(hItem);
	if (hNext)
		return hNext;

	hNext = GetNextSiblingItem(hItem);
	if (hNext)
		return hNext;

	HTREEITEM hParent = GetParentItem(hItem);
	while (hParent)
	{
		hNext = GetNextSiblingItem(hParent);
		if (hNext)
			return hNext;
		hParent = GetParentItem(hParent);
	}
	return NULL;
}

HTREEITEM CMultiSelTreeCtrl::FindItemByData(DWORD dwData, BOOL bFromRoot)
{
	HTREEITEM hItem = NULL;
	if (bFromRoot)
		hItem = GetRootItem();
	else
		hItem = GetNextTreeItem(hItem);

	while (hItem)
	{
		if (GetItemData(hItem) == dwData)
			return hItem;
		hItem = GetNextTreeItem(hItem);
	}
	return NULL;
}

// Counts a number at the end of the name up until no sibling has the name
CString CMultiSelTreeCtrl::GetUniqueName(CString sName, HTREEITEM hParent, HTREEITEM hIgnore, int nType)
{
	CString sResult(sName);
	sResult.TrimLeft();
	sResult.TrimRight();

	// hItem isn't set back for another pass, so a second pass doesn't find anything
	HTREEITEM hItem = hParent ? GetChildItem(hParent) : GetRootItem();
	if (hItem)
	{
		BOOL bChanged;
		do
		{
			bChanged = FALSE;
			for (; hItem; hItem = GetNextSiblingItem(hItem))
			{
				if (hItem == hIgnore)
					continue;
				if (nType != -1 && (!m_pfnFilter || !m_pfnFilter(this, hItem, nType, m_pFilterUser)))
					continue;

				CString sItem = GetItemText(hItem);
				if (sItem.CompareNoCase(sResult) == 0)
				{
					int nLength = sResult.GetLength();
					int i = nLength - 1;
					for (; i > 0; i--)
					{
						if (!isdigit(sResult[i]))
							break;
					}

					int nNumber = (i == nLength - 1) ? 0 : atoi(sResult.Mid(i + 1)) + 1;
					sResult = sResult.Left(i + 1);

					CString sNumber;
					sNumber.Format("%d", nNumber);
					sResult += sNumber;
					bChanged = TRUE;
				}
			}
		} while (bChanged);
	}
	return sResult;
}

void CMultiSelTreeCtrl::OnSetFocus(CWnd* pOldWnd)
{
	CTreeCtrl::OnSetFocus(pOldWnd);

	CRect rcItem;
	for (HTREEITEM hItem = GetFirstSelectedItem(); hItem; hItem = GetNextSelectedItem(hItem))
	{
		GetItemRect(hItem, &rcItem, TRUE);
		InvalidateRect(&rcItem);
	}
}

void CMultiSelTreeCtrl::OnKillFocus(CWnd* pNewWnd)
{
	CTreeCtrl::OnKillFocus(pNewWnd);

	CRect rcItem;
	for (HTREEITEM hItem = GetFirstSelectedItem(); hItem; hItem = GetNextSelectedItem(hItem))
	{
		GetItemRect(hItem, &rcItem, TRUE);
		InvalidateRect(&rcItem);
	}
}

void CMultiSelTreeCtrl::OnLButtonUp(UINT nFlags, CPoint point)
{
	CTreeCtrl::OnLButtonUp(nFlags, point);
}

void CMultiSelTreeCtrl::OnRButtonUp(UINT nFlags, CPoint point)
{
	if (GetFocus() != this)
		SetFocus();

	CTreeCtrl::OnRButtonUp(nFlags, point);
}

void CMultiSelTreeCtrl::ShowFindDialog()
{
	m_bFindDlgOpen = false;
	m_pFindDlg = new CFindReplaceDialog;
	m_pFindDlg->Create(TRUE, "", NULL, FR_DOWN, this);
}

void CMultiSelTreeCtrl::OnTreeKeyDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	TV_KEYDOWN *pTVKeyDown = (TV_KEYDOWN *)pNMHDR;
	*pResult = 0;

	if (pTVKeyDown->wVKey == 'F' && (GetKeyState(VK_CONTROL) & 0x8000))
	{
		ShowFindDialog();
		*pResult = 1;
	}
}

void CMultiSelTreeCtrl::ShowFindDialog(int nCmdShow)
{
	if (m_pFindDlg != NULL && ::IsWindow(m_pFindDlg->GetSafeHwnd()))
		m_pFindDlg->ShowWindow(nCmdShow);
}

void CMultiSelTreeCtrl::ExpandChildren(HTREEITEM hParent, BOOL bExpand, BOOL bRecurse)
{
	UINT nCode = bExpand ? TVE_EXPAND : TVE_COLLAPSE;

	for (HTREEITEM hItem = GetChildItem(hParent); hItem; hItem = GetNextSiblingItem(hItem))
	{
		CTreeCtrl::GetItemState(hItem, TVIS_EXPANDED);
		if (bRecurse)
			ExpandChildren(hItem, bExpand, bRecurse);
		Expand(hItem, nCode);
	}
}

BOOL CMultiSelTreeCtrl::SetItemState(HTREEITEM hItem, UINT nState, UINT nStateMask)
{
	if (!hItem)
		return FALSE;

	HTREEITEM hFocus = GetSelectedItem();
	BOOL bFocused = (hFocus == hItem);
	BOOL bFocusSelected = hFocus && (CTreeCtrl::GetItemState(hFocus, TVIS_SELECTED) & TVIS_SELECTED);
	BOOL bSelected = CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED;

	UINT nNewState = nState & ~TVIS_FOCUSED;
	UINT nNewMask = nStateMask & ~TVIS_FOCUSED;

	if (nStateMask & TVIS_FOCUSED)
	{
		if (nState & TVIS_FOCUSED)
		{
			// The tree clears the old item, but it has to stay selected
			if (!bFocused && bFocusSelected)
			{
				SelectItem(NULL);
				CTreeCtrl::SetItemState(hFocus, TVIS_SELECTED, TVIS_SELECTED);
				UpdateWindow();
			}

			if (!SelectItem(hItem))
				return FALSE;

			if (nStateMask & TVIS_SELECTED)
			{
				if ((nState & TVIS_SELECTED) && (!bFocused || bFocusSelected))
				{
					nNewState &= ~TVIS_SELECTED;
					nNewMask &= ~TVIS_SELECTED;
				}
			}
			else if (!bSelected)
			{
				nNewState &= ~TVIS_SELECTED;
				nNewMask |= TVIS_SELECTED;
			}
		}
		else if (bFocused)
		{
			SelectItem(NULL);

			if (!(nStateMask & TVIS_SELECTED))
			{
				if (bSelected)
					CTreeCtrl::SetItemState(hItem, TVIS_SELECTED, TVIS_SELECTED);
			}
			else if (nState & TVIS_SELECTED)
			{
				if (bSelected)
					CTreeCtrl::SetItemState(hItem, TVIS_SELECTED, TVIS_SELECTED);
				nNewState &= ~TVIS_SELECTED;
				nNewMask &= ~TVIS_SELECTED;
			}
		}
	}

	if (!nNewMask)
		return TRUE;

	if (nNewMask & TVIS_SELECTED)
	{
		NM_TREEVIEW nmtv;
		memset(&nmtv, 0, sizeof(nmtv));
		nmtv.hdr.hwndFrom = m_hWnd;
		nmtv.hdr.idFrom = GetDlgCtrlID();
		nmtv.hdr.code = TVN_SELCHANGING;

		TV_ITEM &item = (nNewState & TVIS_SELECTED) ? nmtv.itemNew : nmtv.itemOld;
		item.mask = TVIF_HANDLE | TVIF_PARAM;
		item.hItem = hItem;
		item.lParam = GetItemData(hItem);

		if (NotifyParent(&nmtv.hdr))
			return FALSE;

		CTreeCtrl::SetItemState(hItem, nNewState, nNewMask);

		nmtv.hdr.code = TVN_SELCHANGED;
		NotifyParent(&nmtv.hdr);

		nNewState &= ~TVIS_SELECTED;
		nNewMask &= ~TVIS_SELECTED;
	}

	if (nNewMask)
		CTreeCtrl::SetItemState(hItem, nNewState, nNewMask);

	return TRUE;
}

void CMultiSelTreeCtrl::SelectAllBut(BOOL bSelect, HTREEITEM hIgnore)
{
	UINT nState = bSelect ? TVIS_SELECTED : 0;
	HTREEITEM hItem = GetRootItem();
	while (hItem)
	{
		if (hIgnore && hIgnore == hItem)
		{
			hItem = GetNextVisibleItem(hItem);
			continue;
		}

		if (bSelect ? !(CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED)
					: (CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
			SetItemState(hItem, nState, TVIS_SELECTED);

		hItem = GetNextVisibleItem(hItem);
	}
}

// The callers pass bOnly as if the other items were cleared when it is TRUE, but it is the other way round
void CMultiSelTreeCtrl::SelectRange(HTREEITEM hFrom, HTREEITEM hTo, BOOL bOnly)
{
	HTREEITEM hItem = GetRootItem();

	// Clear everything before the range
	while (hItem)
	{
		if (hItem == hFrom || hItem == hTo)
		{
			if (hFrom != hTo)
			{
				if (!(CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
					SetItemState(hItem, TVIS_SELECTED, TVIS_SELECTED);
				hItem = GetNextVisibleItem(hItem);
			}
			break;
		}

		if (!bOnly && (CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
			SetItemState(hItem, 0, TVIS_SELECTED);
		hItem = GetNextVisibleItem(hItem);
	}

	// Select the range
	while (hItem)
	{
		if (!(CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
			SetItemState(hItem, TVIS_SELECTED, TVIS_SELECTED);

		if (hItem == hFrom || hItem == hTo)
		{
			hItem = GetNextVisibleItem(hItem);
			break;
		}
		hItem = GetNextVisibleItem(hItem);
	}

	// Clear everything after the range
	if (!bOnly)
	{
		while (hItem)
		{
			if (CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED)
				SetItemState(hItem, 0, TVIS_SELECTED);
			hItem = GetNextVisibleItem(hItem);
		}
	}
}

// Returns whether one of the items has the focus
BOOL CMultiSelTreeCtrl::SelectChildren(HTREEITEM hParent, BOOL bSelect, BOOL bRecurse)
{
	UINT nNewState = bSelect ? TVIS_SELECTED : 0;
	HTREEITEM hItem = GetChildItem(hParent);
	BOOL bFocus = FALSE;

	for (; hItem; hItem = GetNextSiblingItem(hItem))
	{
		UINT nState = GetItemState(hItem, TVIS_SELECTED | TVIS_EXPANDED | TVIS_FOCUSED);
		if ((nState & TVIS_SELECTED) != nNewState)
			SetItemState(hItem, nNewState, TVIS_SELECTED);
		bFocus |= (nState & TVIS_FOCUSED);

		if (bRecurse && (nState & TVIS_EXPANDED))
			bFocus |= SelectChildren(hItem, bSelect, bRecurse);
	}
	return bFocus;
}

void CMultiSelTreeCtrl::ClickItem(HTREEITEM hItem, UINT nFlags, CPoint point)
{
	if (nFlags & MK_SHIFT)
	{
		if (!m_hAnchor)
			m_hAnchor = GetSelectedItem();

		SelectRange(m_hAnchor, hItem, (nFlags & MK_CONTROL) == 0);
		SetItemState(hItem, TVIS_FOCUSED, TVIS_FOCUSED);
	}
	else
	{
		if (!(nFlags & MK_CONTROL))
		{
			if (!(CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
				SelectAllBut(FALSE, hItem);
			SetItemState(hItem, TVIS_SELECTED | TVIS_FOCUSED, TVIS_SELECTED | TVIS_FOCUSED);
		}
		m_hAnchor = NULL;
	}

	// Wait for the button to go up or for the start of a drag
	enum { eNone, eClick, eDrag };
	int nAction = eNone;
	int cyDrag = GetSystemMetrics(SM_CYDRAG);
	int cxDrag = GetSystemMetrics(SM_CXDRAG);

	SetCapture();

	MSG msg;
	while (nAction == eNone && ::GetMessage(&msg, NULL, 0, 0))
	{
		if (GetCapture() != this)
			break;

		switch (msg.message)
		{
			case WM_MOUSEMOVE :
			{
				CPoint ptMouse(LOWORD(msg.lParam), HIWORD(msg.lParam));
				if (abs(ptMouse.x - point.x) > cxDrag || abs(ptMouse.y - point.y) > cyDrag)
					nAction = eDrag;
				break;
			}

			case WM_LBUTTONUP :
				nAction = eClick;
				break;

			default :
				::DispatchMessage(&msg);
				break;
		}
	}

	ReleaseCapture();

	NM_TREEVIEW nmtv;
	nmtv.hdr.hwndFrom = m_hWnd;
	nmtv.hdr.idFrom = GetDlgCtrlID();
	nmtv.itemNew.mask = TVIF_HANDLE | TVIF_PARAM;
	nmtv.itemNew.hItem = hItem;
	nmtv.itemNew.lParam = GetItemData(hItem);

	DWORD dwStyle = GetStyle();

	if (nAction == eClick)
	{
		if (!(nFlags & MK_SHIFT))
		{
			UINT nState = TVIS_SELECTED;
			if (nFlags & MK_CONTROL)
				nState = ~CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED;
			else
				SelectAllBut(FALSE, hItem);
			SetItemState(hItem, nState | TVIS_FOCUSED, TVIS_SELECTED | TVIS_FOCUSED);
		}

		if (GetFocus() != this)
			SetFocus();

		nmtv.hdr.code = NM_CLICK;
		NotifyParent(&nmtv.hdr);
	}
	else if (nAction == eDrag)
	{
		SetItemState(hItem, TVIS_SELECTED | TVIS_FOCUSED, TVIS_SELECTED | TVIS_FOCUSED);

		if (!(dwStyle & TVS_DISABLEDRAGDROP))
		{
			nmtv.hdr.code = TVN_BEGINDRAG;
			nmtv.ptDrag = point;
			NotifyParent(&nmtv.hdr);
		}
	}
}

void CMultiSelTreeCtrl::OnRButtonDown(UINT nFlags, CPoint point)
{
	UINT nHit;
	HTREEITEM hItem = HitTest(point, &nHit);

	if (GetFocus() != this)
		SetFocus();

	if (nFlags & MK_SHIFT)
	{
		if (hItem && !(nHit & TVHT_NOWHERE))
		{
			if (!(CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
				SelectAllBut(FALSE, hItem);
			SetItemState(hItem, TVIS_SELECTED, TVIS_SELECTED);
		}
	}
	else if (nFlags & MK_CONTROL)
	{
		// Leave the current selection unchanged.
	}
	else if (!hItem || (nHit & (TVHT_NOWHERE | TVHT_ONITEMINDENT | TVHT_ONITEMRIGHT)))
	{
		SelectAll(FALSE);
		Invalidate();
		return;
	}
	else if (nHit & TVHT_ONITEM)
	{
		if (!(CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
			SelectAllBut(FALSE, hItem);
		SetItemState(hItem, TVIS_SELECTED | TVIS_FOCUSED, TVIS_SELECTED | TVIS_FOCUSED);
	}

	Invalidate();
}

BOOL CMultiSelTreeCtrl::OnItemExpanding(NMHDR* pNMHDR, LRESULT* pResult)
{
	NM_TREEVIEW *pNMTreeView = (NM_TREEVIEW *)pNMHDR;
	*pResult = 0;

	if (pNMTreeView->action == TVE_COLLAPSE || pNMTreeView->action == TVE_COLLAPSERESET)
	{
		HTREEITEM hItem = pNMTreeView->itemNew.hItem;
		BOOL bSelected = CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED;
		BOOL bFocus = SelectChildren(pNMTreeView->itemNew.hItem, FALSE, TRUE);
		ExpandChildren(pNMTreeView->itemNew.hItem, FALSE, TRUE);
		if (bFocus && !bSelected)
			SelectItem(NULL);
	}
	else if (pNMTreeView->action == TVE_EXPAND)
	{
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			ExpandChildren(pNMTreeView->itemNew.hItem, TRUE, TRUE);
	}
	return FALSE;
}

BOOL CMultiSelTreeCtrl::SelectOnly(HTREEITEM hItem)
{
	if (!hItem)
	{
		SelectAll(FALSE);
		return FALSE;
	}

	if (!(CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
	{
		SelectAll(FALSE);
		SetItemState(hItem, TVIS_SELECTED | TVIS_FOCUSED, TVIS_SELECTED | TVIS_FOCUSED);
	}
	return CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED;
}

// lstItems holds the items that were selected before the drag
void CMultiSelTreeCtrl::UpdateRectSelection(LPCRECT pRect, UINT nFlags, CItemList &lstItems)
{
	CRect rcItem;
	for (HTREEITEM hItem = GetRootItem(); hItem; hItem = GetNextVisibleItem(hItem))
	{
		GetItemRect(hItem, &rcItem, TRUE);
		BOOL bSelected = CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED;

		if (rcItem.IntersectRect(rcItem, pRect))
		{
			int nIndex = -1;
			for (uint32 i = 0; i < lstItems.size(); i++)
			{
				if (lstItems[i] == hItem)
				{
					nIndex = i;
					break;
				}
			}

			if (!bSelected && nIndex == -1)
			{
				SetItemState(hItem, TVIS_SELECTED, TVIS_SELECTED);
			}
			else if ((nFlags & MK_CONTROL) && nIndex != -1)
			{
				SetItemState(hItem, 0, TVIS_SELECTED);
			}
			else if ((nFlags & MK_SHIFT) && nIndex != -1)
			{
				for (CItemList::iterator it = lstItems.begin(); it != lstItems.end(); ++it)
				{
					if (hItem == *it)
					{
						lstItems.erase(it);
						break;
					}
				}
			}
		}
		else
		{
			int nIndex = -1;
			for (uint32 i = 0; i < lstItems.size(); i++)
			{
				if (lstItems[i] == hItem)
				{
					nIndex = i;
					break;
				}
			}

			if (bSelected && nIndex == -1)
				SetItemState(hItem, 0, TVIS_SELECTED);
			else if (nIndex != -1)
				SetItemState(hItem, TVIS_SELECTED, TVIS_SELECTED);
		}
	}
	UpdateWindow();
}

BOOL CMultiSelTreeCtrl::FindDown(BOOL bReserved)
{
	HTREEITEM hStart = GetSelectedItem();
	if (!hStart)
		hStart = GetRootItem();
	if (!hStart)
		return FALSE;

	HTREEITEM hItem = hStart;
	CString sItem;
	CString sFind(m_sFind);
	if (!m_bMatchCase)
		sFind.MakeLower();

	while (1)
	{
		HTREEITEM hNext;
		if (ItemHasChildren(hItem))
			hNext = GetChildItem(hItem);
		else
			hNext = GetNextSiblingItem(hItem);

		if (!hNext)
		{
			while (!hNext)
			{
				hItem = GetParentItem(hItem);
				if (!hItem)
					break;
				hNext = GetNextSiblingItem(hItem);
			}

			if (!hNext)
			{
				if (CMFCUtil::MessageBox(m_pFindDlg, MB_YESNO | MB_ICONQUESTION, IDS_FIND_END_TITLE, IDS_FIND_END) == IDNO)
					return FALSE;
				// The search does not go back to the root here, FindUp does it
			}
		}

		if (hNext == hStart)
		{
			CMFCUtil::MessageBox(m_pFindDlg, MB_OK | MB_ICONEXCLAMATION, IDS_FIND_NOTFOUND_TITLE, IDS_FIND_NOTFOUND, (LPCTSTR)m_sFind);
			return FALSE;
		}

		if (ItemHasChildren(hNext))
		{
			hItem = hNext;
			continue;
		}

		sItem = GetItemText(hNext);
		bool bFound;
		if (m_bMatchCase)
		{
			if (m_bWholeWord)
				bFound = LTStrEquals(sItem, sFind);
			else
				bFound = strstr(sItem, sFind) != NULL;
		}
		else
		{
			sItem.MakeLower();
			if (m_bWholeWord)
				bFound = LTStrEquals(sItem, sFind);
			else
				bFound = strstr(sItem, sFind) != NULL;
		}

		if (bFound)
		{
			SelectOnly(NULL);
			SelectOnly(hNext);
			EnsureVisible(hNext);
			return FALSE;
		}
		hItem = hNext;
	}
}

BOOL CMultiSelTreeCtrl::FindUp(BOOL bReserved)
{
	HTREEITEM hStart = GetSelectedItem();
	if (!hStart)
		hStart = GetRootItem();
	if (!hStart)
		return FALSE;

	HTREEITEM hItem = hStart;
	CString sItem;
	CString sFind(m_sFind);
	if (!m_bMatchCase)
		sFind.MakeLower();

	while (1)
	{
		HTREEITEM hNext;
		if (ItemHasChildren(hItem))
		{
			hNext = GetChildItem(hItem);
			if (hNext)
			{
				HTREEITEM hChild = hNext;
				while (hChild)
				{
					hNext = hChild;
					hChild = GetNextSiblingItem(hChild);
				}
			}
		}
		else
			hNext = GetPrevSiblingItem(hItem);

		if (!hNext)
		{
			while (!hNext)
			{
				hItem = GetParentItem(hItem);
				if (!hItem)
					break;
				hNext = GetPrevSiblingItem(hItem);
			}

			if (!hNext)
			{
				if (CMFCUtil::MessageBox(m_pFindDlg, MB_YESNO | MB_ICONQUESTION, IDS_FIND_END_TITLE, IDS_FIND_END) == IDNO)
					return FALSE;
				hNext = GetRootItem();
			}
		}

		if (hNext == hStart)
		{
			CMFCUtil::MessageBox(m_pFindDlg, MB_OK | MB_ICONEXCLAMATION, IDS_FIND_NOTFOUND_TITLE, IDS_FIND_NOTFOUND, (LPCTSTR)m_sFind);
			return FALSE;
		}

		if (ItemHasChildren(hNext))
		{
			hItem = hNext;
			continue;
		}

		sItem = GetItemText(hNext);
		bool bFound;
		if (m_bMatchCase)
		{
			if (m_bWholeWord)
				bFound = LTStrEquals(sItem, sFind);
			else
				bFound = strstr(sItem, sFind) != NULL;
		}
		else
		{
			sItem.MakeLower();
			if (m_bWholeWord)
				bFound = LTStrEquals(sItem, sFind);
			else
				bFound = strstr(sItem, sFind) != NULL;
		}

		if (bFound)
		{
			SelectOnly(NULL);
			SelectOnly(hNext);
			EnsureVisible(hNext);
			return FALSE;
		}
		hItem = hNext;
	}
}

void CMultiSelTreeCtrl::FindAgain()
{
	if (m_sFind.IsEmpty())
	{
		ShowFindDialog();
		return;
	}

	if (m_bFindDown)
		FindDown(FALSE);
	else
		FindUp(FALSE);
}

BOOL CMultiSelTreeCtrl::Find(LPCTSTR pText, bool bWholeWord, bool bMatchCase, bool bDown, BOOL bReserved)
{
	m_sFind = pText;
	m_bMatchCase = bMatchCase;
	m_bWholeWord = bWholeWord;
	m_bFindDown = bDown;

	if (bDown)
		return FindDown(bReserved);
	else
		return FindUp(bReserved);
}

// Selects with a rectangle until the button goes up
void CMultiSelTreeCtrl::DragSelection(UINT nFlags, CPoint point)
{
	CClientDC dc(this);
	CRect rcDrag(0, 0, 0, 0);
	CRect rcClient;
	GetClientRect(&rcClient);

	BOOL bDragging = FALSE;
	CSize szBorder(2, 2);
	CSize szDrag(GetSystemMetrics(SM_CXDRAG), GetSystemMetrics(SM_CYDRAG));

	CItemList lstItems;
	if (nFlags & (MK_SHIFT | MK_CONTROL))
		GetSelectedItems(lstItems);

	if (GetFocus() != this)
		SetFocus();

	SetCapture();
	m_bDragSelecting = FALSE;

	MSG msg;
	BOOL bDone = FALSE;
	while (!bDone && ::GetMessage(&msg, NULL, 0, 0))
	{
		if (GetCapture() != this)
			break;

		switch (msg.message)
		{
			case WM_KEYDOWN :
				if (LOWORD(msg.wParam) == VK_ESCAPE)
				{
					SelectAll(FALSE);
					bDone = TRUE;
				}
				break;

			case WM_MOUSEMOVE :
			{
				CPoint pt(msg.lParam);
				if (!bDragging)
				{
					if (abs(pt.x - point.x) > szDrag.cx || abs(pt.y - point.y) > szDrag.cy)
					{
						m_bDragSelecting = TRUE;
						bDragging = TRUE;

						if (!(nFlags & (MK_SHIFT | MK_CONTROL)))
							SelectAll(FALSE);

						rcDrag.SetRect(point, point);
						dc.DrawDragRect(&rcDrag, szBorder, NULL, szBorder);
					}
				}
				else
				{
					dc.DrawDragRect(&rcDrag, szBorder, NULL, szBorder);
					rcDrag.SetRect(point, pt);
					rcDrag.NormalizeRect();
					UpdateRectSelection(&rcDrag, nFlags, lstItems);
					dc.DrawDragRect(&rcDrag, szBorder, NULL, szBorder);
				}
				break;
			}

			case WM_LBUTTONUP :
				bDone = TRUE;
				break;

			case WM_MOUSEWHEEL :
				if (!bDragging)
					::DispatchMessage(&msg);
				break;

			default :
				::DispatchMessage(&msg);
				break;
		}
	}

	ReleaseCapture();
	m_bDragSelecting = FALSE;

	if (bDragging)
		dc.DrawDragRect(&rcDrag, szBorder, NULL, szBorder);
	else if (!(nFlags & (MK_SHIFT | MK_CONTROL)))
		SelectAll(FALSE);

	NMHDR nmhdr;
	nmhdr.hwndFrom = m_hWnd;
	nmhdr.idFrom = GetDlgCtrlID();
	nmhdr.code = NM_CLICK;
	NotifyParent(&nmhdr);

	::DispatchMessage(&msg);
}

void CMultiSelTreeCtrl::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	BOOL bCtrl = GetKeyState(VK_CONTROL) & 0x8000;
	BOOL bShift = GetKeyState(VK_SHIFT) & 0x8000;
	HTREEITEM hItem = NULL;
	BOOL bUp = FALSE;

	switch (nChar)
	{
		case VK_UP :
			bUp = TRUE;
			// fall through

		case VK_DOWN :
			hItem = GetSelectedItem();
			if (!m_hAnchor)
				m_hAnchor = hItem;

			if (!bCtrl && !bShift)
			{
				m_hAnchor = NULL;
				SelectAll(FALSE);
			}
			break;

		case VK_F2 :
			hItem = GetSelectedItem();
			if (hItem && GetSelectedCount() == 1)
				EditLabel(hItem);
			break;

		case VK_F3 :
			FindAgain();
			break;
	}

	CTreeCtrl::OnKeyDown(nChar, nRepCnt, nFlags);

	if (hItem)
	{
		HTREEITEM hNext = bUp ? GetPrevVisibleItem(hItem) : GetNextVisibleItem(hItem);
		if (!hNext)
		{
			hNext = hItem;
			if (!bCtrl)
				SetItemState(hItem, TVIS_SELECTED | TVIS_FOCUSED, TVIS_SELECTED | TVIS_FOCUSED);
		}

		if (bShift)
			SelectRange(m_hAnchor, hNext, TRUE);
		else if (bCtrl)
			SetItemState(hNext, TVIS_FOCUSED, TVIS_FOCUSED);
	}
}

void CMultiSelTreeCtrl::OnLButtonDown(UINT nFlags, CPoint point)
{
	UINT nHit;
	HTREEITEM hItem = HitTest(point, &nHit);

	if (GetFocus() != this)
		SetFocus();

	if (hItem)
	{
		// Clicks on the button and a click on the only selected label are for the tree
		UINT nDefault = nHit & TVHT_ONITEMBUTTON;
		if (!nDefault && (GetStyle() & TVS_CHECKBOXES))
			nDefault = nHit & TVHT_ONITEMSTATEICON;

		if ((nHit & TVHT_ONITEMLABEL) && (CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED)
			&& GetSelectedItem() == hItem && GetSelectedCount() == 1)
			nDefault |= 1;

		if (nDefault)
		{
			CTreeCtrl::OnLButtonDown(nFlags, point);
			Invalidate();
			return;
		}

		if (!(nHit & (TVHT_NOWHERE | TVHT_ONITEMINDENT | TVHT_ONITEMRIGHT)))
		{
			ClickItem(hItem, nFlags, point);
			Invalidate();
			return;
		}
	}

	DragSelection(nFlags, point);
	Invalidate();
}

LRESULT CMultiSelTreeCtrl::OnFindDialogMessage(WPARAM wParam, LPARAM lParam)
{
	if (m_pFindDlg)
	{
		if (m_pFindDlg->IsTerminating())
		{
			m_pFindDlg = NULL;
			m_bFindDlgOpen = false;
			SetFocus();
			return 0;
		}

		if (m_pFindDlg->FindNext())
		{
			CWaitCursor wait;
			Find(m_pFindDlg->GetFindString(), m_pFindDlg->MatchWholeWord() == TRUE,
				m_pFindDlg->MatchCase() == TRUE, m_pFindDlg->SearchDown() == TRUE, FALSE);
		}
	}
	return 0;
}

void CMultiSelTreeCtrl::OnUpdateFind(CCmdUI *pCmdUI)
{
	pCmdUI->Enable(TRUE);
}

void CMultiSelTreeCtrl::OnUpdateFindNext(CCmdUI *pCmdUI)
{
	pCmdUI->Enable(TRUE);
}
