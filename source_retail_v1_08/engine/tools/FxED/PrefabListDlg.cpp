//------------------------------------------------------------------
//
//   MODULE  : PREFABLISTDLG.CPP
//
//   PURPOSE : Implements class CPrefabListDlg
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "SpellEd.h"
#include "PrefabListDlg.h"
#include "MainFrm.h"
#include "FxDlg.h"
#include "FxPropDlg.h"
#include "MPMenu.h"

extern CMPMenu g_Menu;

// The label edit was left with escape
static bool s_bCancelLabelEdit = false;

static bool FilterGroups(CMultiSelTreeCtrl *pTree, HTREEITEM hItem, int nType, void *pUser)
{
	return pTree->GetItemType(hItem) == 0;
}

static bool FilterPrefabs(CMultiSelTreeCtrl *pTree, HTREEITEM hItem, int nType, void *pUser)
{
	return pTree->GetItemType(hItem) == 2;
}

BEGIN_MESSAGE_MAP(CPrefabListDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_CONTEXTMENU()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONUP()
	ON_NOTIFY(TVN_BEGINDRAG, IDC_PREFABTREE, OnBegindragTree)
	ON_NOTIFY(TVN_BEGINLABELEDIT, IDC_PREFABTREE, OnBeginlabeleditTree)
	ON_NOTIFY(TVN_ENDLABELEDIT, IDC_PREFABTREE, OnEndlabeleditTree)
	ON_NOTIFY(TVN_KEYDOWN, IDC_PREFABTREE, OnKeydownTree)
	ON_NOTIFY(NM_DBLCLK, IDC_PREFABTREE, OnDblclkTree)
	ON_COMMAND(ID_TREE_NEWGROUP, OnNewGroup)
	ON_COMMAND(ID_TREE_NEWPREFAB, OnNewPrefab)
	ON_COMMAND(ID_TREE_DUPLICATE, OnDuplicate)
	ON_COMMAND(ID_TREE_DELETE, OnDelete)
	ON_COMMAND(ID_TREE_RENAME, OnRename)
	ON_COMMAND(ID_TREE_OPEN, OnOpen)
	ON_COMMAND(ID_PREFAB_SETACTIVE, OnSetActive)
	ON_WM_INITMENUPOPUP()
	ON_MESSAGE(WM_UNINITMENUPOPUP, OnUnInitMenuPopup)
	ON_WM_DRAWITEM()
	ON_WM_MEASUREITEM()
	ON_COMMAND(ID_EDIT_FIND, OnEditFind)
	ON_UPDATE_COMMAND_UI(ID_EDIT_FIND, OnUpdateEditFind)
	ON_COMMAND(ID_TREE_FINDNEXT, OnFindNext)
	ON_UPDATE_COMMAND_UI(ID_TREE_FINDNEXT, OnUpdateFindNext)
	ON_MESSAGE(WM_USER_SHOWPAGE, OnShowPage)
END_MESSAGE_MAP()

CPrefabListDlg::CPrefabListDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPrefabListDlg::IDD, NULL)
{
	m_bDragging = false;
	m_hDropItem = NULL;
	m_hActiveItem = NULL;
}

CEffectPropertySet* CPrefabListDlg::GetActivePrefab()
{
	if (!m_hActiveItem)
		return NULL;
	return (CEffectPropertySet *)m_tree.GetItemData(m_hActiveItem);
}

static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CEffectPropertySet *pItem1 = (CEffectPropertySet *)lParam1;
	CEffectPropertySet *pItem2 = (CEffectPropertySet *)lParam2;
	if (!pItem1)
		return pItem2 ? -1 : 0;
	if (!pItem2)
		return 1;
	return stricmp(pItem1->GetName(), pItem2->GetName());
}

LRESULT CPrefabListDlg::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
	g_Menu.OnUnInitMenuPopup(wParam, lParam);
	return 0;
}

void CPrefabListDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	CDialog::OnDrawItem(nIDCtl, lpDrawItemStruct);
	g_Menu.OnDrawItem(nIDCtl, lpDrawItemStruct);
}

void CPrefabListDlg::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct)
{
	g_Menu.OnMeasureItem(nIDCtl, lpMeasureItemStruct);
	CDialog::OnMeasureItem(nIDCtl, lpMeasureItemStruct);
}

LRESULT CPrefabListDlg::OnShowPage(WPARAM wParam, LPARAM lParam)
{
	m_tree.ShowFindDialog(wParam ? SW_SHOW : SW_HIDE);
	return 0;
}

void CPrefabListDlg::Clear()
{
	m_tree.DeleteAllItems();
}

void CPrefabListDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_PREFABTREE, m_tree);
}

void CPrefabListDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	m_SizeCtrl.Resize();
}

void CPrefabListDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
	CRect rcTree;
	m_tree.GetWindowRect(&rcTree);
	if (!rcTree.PtInRect(point))
		return;

	CMenu Menu;
	Menu.LoadMenu(IDR_PREFABPOPUP);

	CMenu *pPopup = Menu.GetSubMenu(0);
	if (pPopup)
	{
		pPopup->SetDefaultItem(ID_TREE_OPEN);

		m_tree.SetFilter(FilterGroups, NULL);
		int nSelected = m_tree.GetSelectedCount();
		int nGroups = m_tree.GetSelectedCount(-1);
		int nPrefabs = nSelected - nGroups;

		if (nSelected != 1 || nGroups != 1)
		{
			pPopup->EnableMenuItem(ID_TREE_NEWGROUP, MF_GRAYED);
			pPopup->EnableMenuItem(ID_TREE_NEWPREFAB, MF_GRAYED);

			if (nSelected == 0)
			{
				pPopup->EnableMenuItem(ID_TREE_DUPLICATE, MF_GRAYED);
				pPopup->EnableMenuItem(ID_TREE_DELETE, MF_GRAYED);
				pPopup->EnableMenuItem(ID_TREE_OPEN, MF_GRAYED);
			}
		}

		if (nSelected != 1 || nPrefabs != 1)
			pPopup->EnableMenuItem(ID_PREFAB_SETACTIVE, MF_GRAYED);
		if (nSelected != 1)
			pPopup->EnableMenuItem(ID_TREE_RENAME, MF_GRAYED);

		pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
	}

	Menu.DestroyMenu();
}

void CPrefabListDlg::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_bDragging)
		return;

	ClientToScreen(&point);
	m_tree.ScreenToClient(&point);

	HTREEITEM hItem = m_tree.HitTest(point);
	if (hItem)
	{
		if (m_hDropItem != hItem)
		{
			if (m_hDropItem)
				m_tree.SetItemState(m_hDropItem, 0, TVIS_DROPHILITED);
			m_hDropItem = NULL;

			bool bSelected = (m_tree.GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED) != 0;
			if (!bSelected)
			{
				// Only a group can take the selection

				if (m_tree.GetItemType(hItem) == 2)
				{
					m_hDropItem = m_tree.GetParentItem(hItem);
					m_tree.SetItemState(m_hDropItem, TVIS_DROPHILITED, TVIS_DROPHILITED);
				}
				else
				{
					m_hDropItem = hItem;
					m_tree.SetItemState(m_hDropItem, TVIS_DROPHILITED, TVIS_DROPHILITED);
				}
			}
		}
	}
	else
	{
		if (m_hDropItem)
			m_tree.SetItemState(m_hDropItem, 0, TVIS_DROPHILITED);
		m_hDropItem = NULL;
	}
}

void CPrefabListDlg::OnBegindragTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	NM_TREEVIEW *pNMTreeView = (NM_TREEVIEW *)pNMHDR;

	m_bDragging = true;
	SetCapture();

	if (m_tree.GetSelectedCount() > 1)
		SetCursor(AfxGetApp()->LoadCursor(IDC_DRAGMULTI));
	else
		SetCursor(AfxGetApp()->LoadCursor(IDC_DRAGSINGLE));

	if (m_tree.GetSelectedCount() <= 1)
		m_tree.SelectOnly(pNMTreeView->itemNew.hItem);
}

void CPrefabListDlg::OnBeginlabeleditTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	// The root can't be renamed

	*pResult = m_tree.GetParentItem(m_tree.GetSelectedItem()) == NULL;
	s_bCancelLabelEdit = false;
}

void CPrefabListDlg::OnNewGroup()
{
	HTREEITEM hParent = m_tree.GetSelectedItem();
	if (!hParent)
		return;

	if (m_tree.GetItemType(hParent) != 0)
		return;

	HTREEITEM hItem = m_tree.InsertItem("New_Group", 0, 1, hParent);
	m_tree.SelectOnly(hItem);
	m_tree.EnsureVisible(hItem);
	m_tree.EditLabel(hItem);
}

void CPrefabListDlg::OnRename()
{
	m_tree.EditLabel(m_tree.GetSelectedItem());
}

void CPrefabListDlg::OnSetActive()
{
	HTREEITEM hItem = m_tree.GetSelectedItem();
	if (m_tree.GetItemType(hItem) != 2)
		return;

	if (m_hActiveItem)
		m_tree.SetItemState(m_hActiveItem, 0, TVIS_BOLD);

	m_tree.SetItemState(hItem, TVIS_BOLD, TVIS_BOLD);
	m_hActiveItem = hItem;
}

void CPrefabListDlg::SortTree(HTREEITEM hItem)
{
	while (hItem)
	{
		if (m_tree.ItemHasChildren(hItem))
		{
			TVSORTCB Sort;
			Sort.hParent = hItem;
			Sort.lParam = 0;
			Sort.lpfnCompare = CompareItems;

			SortTree(m_tree.GetChildItem(hItem));
			m_tree.SortChildrenCB(&Sort);
		}
		hItem = m_tree.GetNextSiblingItem(hItem);
	}
}

void CPrefabListDlg::OnEditFind()
{
	if (::IsWindow(m_tree.GetSafeHwnd()))
		m_tree.ShowFindDialog();
}

void CPrefabListDlg::OnUpdateEditFind(CCmdUI* pCmdUI)
{
	if (::IsWindow(m_tree.GetSafeHwnd()))
		m_tree.OnUpdateFind(pCmdUI);
	else
		pCmdUI->Enable(FALSE);
}

void CPrefabListDlg::OnFindNext()
{
	if (::IsWindow(m_tree.GetSafeHwnd()))
		m_tree.FindAgain();
}

void CPrefabListDlg::OnUpdateFindNext(CCmdUI* pCmdUI)
{
	if (::IsWindow(m_tree.GetSafeHwnd()))
		m_tree.OnUpdateFindNext(pCmdUI);
	else
		pCmdUI->Enable(FALSE);
}

void CPrefabListDlg::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
	CDialog::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
	g_Menu.OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
}

BOOL CPrefabListDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_SizeCtrl.Initialize(this);
	m_SizeCtrl.AddControl(IDC_PREFABTREE, 0, 0, 0, 0);

	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
	m_tree.SetImageList(pApp->GetImageList(), TVSIL_NORMAL);
	m_tree.InsertItem("[Prefabs]", 0, 1, NULL);

	return TRUE;
}

void CPrefabListDlg::OnEndlabeleditTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	CEdit *pEdit = m_tree.GetEditControl();
	HTREEITEM hItem = m_tree.GetSelectedItem();

	*pResult = 0;

	if (s_bCancelLabelEdit || !pEdit || !hItem)
		return;

	CString sName;
	pEdit->GetWindowText(sName);
	sName.TrimLeft();
	sName.TrimRight();

	if (sName.GetLength() < 1)
		return;

	if (!m_tree.GetItemType(hItem))
	{
		m_tree.SetItemText(hItem, sName);
		return;
	}

	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
	CString sOldName = m_tree.GetItemText(hItem);
	if (sOldName.CompareNoCase(sName) != 0)
	{
		if (pApp->GetSpellMgr()->FindPrefabByName(sName))
		{
			CString sError;
			sError.Format("A prefab with the name '%s' already exists.", sName);
			MessageBox(sError, "Error Renaming Prefab", MB_OK | MB_ICONWARNING);
			m_tree.SetFocus();
		}
		else
		{
			CEffectPropertySet *pPrefab = (CEffectPropertySet *)m_tree.GetItemData(hItem);
			pPrefab->SetName(sName);
			m_tree.SetItemText(hItem, sName);

			pApp->UpdateViewNames();
			SortTree(m_tree.GetRootItem());
		}
	}
}

void CPrefabListDlg::OnNewPrefab()
{
	HTREEITEM hParent = m_tree.GetSelectedItem();
	if (!hParent)
		return;

	if (m_tree.GetItemType(hParent) != 0)
		return;

	CFxDlg dlg;
	if (dlg.DoModal() != IDOK)
		return;
	if (!dlg.m_pFxRef)
		return;

	CSpellMgr *pSpellMgr = ((CSpellEdApp *)AfxGetApp())->GetSpellMgr();
	CEffectPropertySet *pPrefab = pSpellMgr->AddPrefab(dlg.m_pFxRef);
	if (pPrefab)
	{
		CString sName;
		pSpellMgr->GetUniquePrefabName(dlg.m_pFxRef->m_pszName, sName);
		pPrefab->SetName(sName);
		CreateDefaultProperties(pPrefab);

		HTREEITEM hItem = m_tree.InsertItem(pPrefab->GetName(), 2, 2, hParent);
		m_tree.SetItemData(hItem, (DWORD)pPrefab);
		m_tree.SelectOnly(hItem);
		m_tree.EnsureVisible(hItem);
		m_tree.EditLabel(hItem);

		if (!GetActivePrefab())
			OnSetActive();
	}
}

void CPrefabListDlg::OnDuplicate()
{
	CMultiSelTreeCtrl::CItemList lstItems;
	m_tree.GetSelectedItems(lstItems);
	for (uint32 i = 0; i < lstItems.size(); i++)
	{
		m_tree.Expand(lstItems[i], TVE_EXPAND);
		m_tree.ExpandChildren(lstItems[i], TRUE, TRUE);
		m_tree.SelectChildren(lstItems[i], TRUE, TRUE);
	}

	m_tree.SetFilter(FilterPrefabs, NULL);

	uint32 nSelected = m_tree.GetSelectedCount(-1);
	if (nSelected < 1)
	{
		MessageBox("No prefabs are selected for copying...", "Prefab Duplicate Error", MB_OK | MB_ICONWARNING);
		m_tree.SetFocus();
		return;
	}

	if (nSelected > 4)
	{
		CString sMessage;
		sMessage.Format("You currently have %d prefabs in the selection...\n\nDo you really want to duplicate these?", nSelected);
		if (MessageBox(sMessage, "Duplicate Prefabs?", MB_OKCANCEL) != IDOK)
		{
			m_tree.SetFocus();
			return;
		}
		m_tree.SetFocus();
	}

	m_tree.GetSelectedItems(lstItems);
	CSpellMgr *pSpellMgr = ((CSpellEdApp *)AfxGetApp())->GetSpellMgr();

	for (uint32 nItem = 0; nItem < lstItems.size(); nItem++)
	{
		HTREEITEM hItem = lstItems[nItem];
		if (m_tree.GetItemType(hItem) != 2)
			continue;

		CEffectPropertySet *pPrefab = (CEffectPropertySet *)m_tree.GetItemData(hItem);
		CEffectPropertySet *pNewPrefab = pSpellMgr->AddPrefab(pPrefab->GetTypeDesc());
		*pNewPrefab = *pPrefab;

		CString sName;
		pSpellMgr->GetUniquePrefabName(pPrefab->GetName(), sName);
		pNewPrefab->SetName(sName);

		HTREEITEM hNewItem = m_tree.InsertItem(pNewPrefab->GetName(), 2, 2, m_tree.GetParentItem(hItem));
		m_tree.SetItemData(hNewItem, (DWORD)pNewPrefab);
		m_tree.SelectOnly(hNewItem);
		m_tree.EnsureVisible(hNewItem);
	}

	SortTree(m_tree.GetRootItem());
}

void CPrefabListDlg::OnDelete()
{
	CMultiSelTreeCtrl::CItemList lstItems;
	m_tree.GetSelectedItems(lstItems);
	for (uint32 i = 0; i < lstItems.size(); i++)
	{
		m_tree.Expand(lstItems[i], TVE_EXPAND);
		m_tree.ExpandChildren(lstItems[i], TRUE, TRUE);
		m_tree.SelectChildren(lstItems[i], TRUE, TRUE);
	}

	m_tree.SetFilter(FilterPrefabs, NULL);

	uint32 nSelected = m_tree.GetSelectedCount();
	uint32 nPrefabs = m_tree.GetSelectedCount(-1);
	uint32 nGroups = nSelected - nPrefabs;
	if (nSelected < 1)
		return;

	CString sMessage;
	sMessage.Format("%d groups selected.\n%d prefabs selected.\n\nDo you really want to delete all of these?", nGroups, nPrefabs);
	if (MessageBox(sMessage, "Delete Selection?", MB_OKCANCEL) != IDOK)
	{
		m_tree.SetFocus();
		return;
	}
	m_tree.SetFocus();

	m_tree.GetSelectedItems(lstItems);
	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();

	// The prefabs go first, then the groups that held them

	for (uint32 nItem = 0; nItem < lstItems.size(); nItem++)
	{
		HTREEITEM hItem = lstItems[nItem];
		if (m_tree.GetItemType(hItem) == 2)
		{
			CEffectPropertySet *pPrefab = (CEffectPropertySet *)m_tree.GetItemData(hItem);

			// Keys that use the prefab get their own properties

			CLinkListNode<CSpell *> *pSpellNode = pApp->GetSpellMgr()->GetSpells()->GetHead();
			while (pSpellNode)
			{
				CLinkListNode<CTrack *> *pTrackNode = pSpellNode->m_Data->GetPhase()->GetTracks()->GetHead();
				while (pTrackNode)
				{
					CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();
					while (pKeyNode)
					{
						pKeyNode->m_Data->DisconnectFrom(pPrefab);
						pKeyNode = pKeyNode->m_pNext;
					}
					pTrackNode = pTrackNode->m_pNext;
				}
				pSpellNode = pSpellNode->m_pNext;
			}

			if (pApp->GetClipboard()->GetKey())
			{
				CKey *pKey = pApp->GetClipboard()->GetKey();
				pKey->DisconnectFrom(pPrefab);
			}

			pApp->GetSpellMgr()->DeletePrefab(pPrefab);
			m_tree.DeleteItem(hItem);
		}
	}

	for (uint32 nGroup = 0; nGroup < lstItems.size(); nGroup++)
	{
		HTREEITEM hItem = lstItems[nGroup];
		if (m_tree.GetItemType(hItem) == 0)
			m_tree.DeleteItem(hItem);
	}
}

void CPrefabListDlg::OnOpen()
{
	CMultiSelTreeCtrl::CItemList lstItems;
	m_tree.GetSelectedItems(lstItems);
	for (uint32 i = 0; i < lstItems.size(); i++)
	{
		m_tree.Expand(lstItems[i], TVE_EXPAND);
		m_tree.ExpandChildren(lstItems[i], TRUE, TRUE);
		m_tree.SelectChildren(lstItems[i], TRUE, TRUE);
	}

	m_tree.SetFilter(FilterPrefabs, NULL);

	uint32 nSelected = m_tree.GetSelectedCount(-1);
	if (nSelected < 1)
	{
		MessageBox("No prefabs are selected for opening...", "Prefab Open Error", MB_OK | MB_ICONWARNING);
		m_tree.SetFocus();
		return;
	}

	if (nSelected > 4)
	{
		CString sMessage;
		sMessage.Format("You currently have %d prefabs in the selection...\n\nDo you really want to open these for editing?", nSelected);
		if (MessageBox(sMessage, "Open Prefabs?", MB_OKCANCEL) != IDOK)
		{
			m_tree.SetFocus();
			return;
		}
		m_tree.SetFocus();
	}

	m_tree.GetSelectedItems(lstItems);

	for (uint32 nItem = 0; nItem < lstItems.size(); nItem++)
	{
		HTREEITEM hItem = lstItems[nItem];
		if (m_tree.GetItemType(hItem) != 2)
			continue;

		CEffectPropertySet *pPrefab = (CEffectPropertySet *)m_tree.GetItemData(hItem);
		CFxPropDlg dlg(pPrefab, this);
		if (dlg.DoModal() == IDOK)
			*pPrefab = dlg.GetPropertySet();
	}
}

void CPrefabListDlg::MoveSelection(HTREEITEM hParent)
{
	int nType = m_tree.GetItemType(hParent);
	if (hParent && nType)
		return;

	CMultiSelTreeCtrl::CItemList lstItems;
	m_tree.GetSelectedItems(lstItems);
	if (lstItems.size() == 0)
		return;

	for (uint32 nItem = 0; nItem < lstItems.size(); nItem++)
	{
		if (m_tree.GetItemType(lstItems[nItem]) == 2)
			m_tree.MoveItem(lstItems[nItem], hParent);
	}

	for (uint32 nGroup = 0; nGroup < lstItems.size(); nGroup++)
	{
		if (m_tree.GetItemType(lstItems[nGroup]) == 0)
			m_tree.MoveItem(lstItems[nGroup], hParent);
	}
}

BOOL CPrefabListDlg::OnCommand(WPARAM wParam, LPARAM lParam)
{
	// Enter and escape end the edit of a label, not the dialog

	if (wParam == IDOK || wParam == IDCANCEL)
	{
		if (m_tree.GetEditControl())
		{
			s_bCancelLabelEdit = wParam == IDCANCEL;
			m_tree.SetFocus();
			return TRUE;
		}

		if (wParam == IDOK)
			OnOpen();
		return TRUE;
	}
	return CDialog::OnCommand(wParam, lParam);
}

void CPrefabListDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (!m_bDragging)
		return;

	m_bDragging = false;
	ReleaseCapture();
	SetCursor(AfxGetApp()->LoadCursor(IDC_ARROW));

	CRect rcTree;
	m_tree.GetWindowRect(&rcTree);
	ScreenToClient(&rcTree);

	if (rcTree.PtInRect(point))
	{
		if (m_hDropItem)
			m_tree.SetItemState(m_hDropItem, 0, TVIS_DROPHILITED);
		MoveSelection(m_hDropItem);
		SortTree(m_tree.GetRootItem());
	}
	else
	{
		OnOpen();
	}

	if (m_hDropItem)
		m_tree.SetItemState(m_hDropItem, 0, TVIS_DROPHILITED);
	m_hDropItem = NULL;
}

void CPrefabListDlg::OnKeydownTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	TV_KEYDOWN *pTVKeyDown = (TV_KEYDOWN *)pNMHDR;
	switch (pTVKeyDown->wVKey)
	{
		case VK_INSERT :
			OnDuplicate();
			break;

		case VK_DELETE :
			OnDelete();
			break;
	}
}

void CPrefabListDlg::OnDblclkTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	if (m_tree.GetItemType(m_tree.GetSelectedItem()) == 2)
		OnOpen();
}
