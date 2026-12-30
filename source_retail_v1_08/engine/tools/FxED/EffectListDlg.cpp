//------------------------------------------------------------------
//
//   MODULE  : EFFECTLISTDLG.CPP
//
//   PURPOSE : Implements class CEffectListDlg
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "SpellEd.h"
#include "EffectListDlg.h"
#include "MainFrm.h"
#include "ChildFrm.h"
#include "SpellEdDoc.h"
#include "SpellEdView.h"
#include "ImportSpellsDlg.h"
#include "MPMenu.h"

extern CMPMenu g_Menu;

// The label edit was left with escape
static bool s_bCancelLabelEdit = false;

static bool FilterGroups(CMultiSelTreeCtrl *pTree, HTREEITEM hItem, int nType, void *pUser)
{
	return pTree->GetItemType(hItem) == 0;
}

static bool FilterEffects(CMultiSelTreeCtrl *pTree, HTREEITEM hItem, int nType, void *pUser)
{
	return pTree->GetItemType(hItem) == 2;
}

BEGIN_MESSAGE_MAP(CEffectListDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_CONTEXTMENU()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONUP()
	ON_NOTIFY(TVN_BEGINDRAG, IDC_EFFECTTREE, OnBegindragTree)
	ON_NOTIFY(TVN_BEGINLABELEDIT, IDC_EFFECTTREE, OnBeginlabeleditTree)
	ON_NOTIFY(TVN_ENDLABELEDIT, IDC_EFFECTTREE, OnEndlabeleditTree)
	ON_NOTIFY(TVN_KEYDOWN, IDC_EFFECTTREE, OnKeydownTree)
	ON_NOTIFY(NM_DBLCLK, IDC_EFFECTTREE, OnDblclkTree)
	ON_COMMAND(ID_TREE_NEWGROUP, OnNewGroup)
	ON_COMMAND(ID_TREE_NEWEFFECT, OnNewEffect)
	ON_COMMAND(ID_TREE_IMPORT, OnImport)
	ON_COMMAND(ID_TREE_DUPLICATE, OnDuplicate)
	ON_COMMAND(ID_TREE_DELETE, OnDelete)
	ON_COMMAND(ID_TREE_RENAME, OnRename)
	ON_COMMAND(ID_TREE_OPEN, OnOpen)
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

CEffectListDlg::CEffectListDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CEffectListDlg::IDD, NULL)
{
	m_bDragging = false;
	m_hDropItem = NULL;
}

static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CSpell *pItem1 = (CSpell *)lParam1;
	CSpell *pItem2 = (CSpell *)lParam2;
	if (!pItem1)
		return pItem2 ? -1 : 0;
	if (!pItem2)
		return 1;
	return stricmp(pItem1->GetName(), pItem2->GetName());
}

LRESULT CEffectListDlg::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
	g_Menu.OnUnInitMenuPopup(wParam, lParam);
	return 0;
}

void CEffectListDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	CDialog::OnDrawItem(nIDCtl, lpDrawItemStruct);
	g_Menu.OnDrawItem(nIDCtl, lpDrawItemStruct);
}

void CEffectListDlg::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct)
{
	g_Menu.OnMeasureItem(nIDCtl, lpMeasureItemStruct);
	CDialog::OnMeasureItem(nIDCtl, lpMeasureItemStruct);
}

LRESULT CEffectListDlg::OnShowPage(WPARAM wParam, LPARAM lParam)
{
	m_tree.ShowFindDialog(wParam ? SW_SHOW : SW_HIDE);
	return 0;
}

void CEffectListDlg::Clear()
{
	m_tree.DeleteAllItems();
}

void CEffectListDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EFFECTTREE, m_tree);
}

void CEffectListDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	m_SizeCtrl.Resize();
}

void CEffectListDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
	CRect rcTree;
	m_tree.GetWindowRect(&rcTree);
	if (!rcTree.PtInRect(point))
		return;

	CMenu Menu;
	Menu.LoadMenu(IDR_EFFECTPOPUP);

	CMenu *pPopup = Menu.GetSubMenu(0);
	if (pPopup)
	{
		pPopup->SetDefaultItem(ID_TREE_OPEN);

		m_tree.SetFilter(FilterGroups, NULL);
		int nSelected = m_tree.GetSelectedCount();
		int nGroups = m_tree.GetSelectedCount(-1);

		if (nSelected != 1 || nGroups != 1)
		{
			pPopup->EnableMenuItem(ID_TREE_NEWGROUP, MF_GRAYED);
			pPopup->EnableMenuItem(ID_TREE_NEWEFFECT, MF_GRAYED);

			if (nSelected == 0)
			{
				pPopup->EnableMenuItem(ID_TREE_DUPLICATE, MF_GRAYED);
				pPopup->EnableMenuItem(ID_TREE_DELETE, MF_GRAYED);
				pPopup->EnableMenuItem(ID_TREE_OPEN, MF_GRAYED);
			}

			if (nSelected != 1)
				pPopup->EnableMenuItem(ID_TREE_RENAME, MF_GRAYED);
		}

		pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
	}

	Menu.DestroyMenu();
}

void CEffectListDlg::OnMouseMove(UINT nFlags, CPoint point)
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

void CEffectListDlg::OnBegindragTree(NMHDR* pNMHDR, LRESULT* pResult)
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

void CEffectListDlg::OnBeginlabeleditTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	// The root can't be renamed

	*pResult = m_tree.GetParentItem(m_tree.GetSelectedItem()) == NULL;
	s_bCancelLabelEdit = false;
}

void CEffectListDlg::OnNewGroup()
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

void CEffectListDlg::OnNewEffect()
{
	HTREEITEM hParent = m_tree.GetSelectedItem();
	if (!hParent)
		return;

	if (m_tree.GetItemType(hParent) != 0)
		return;

	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
	CSpellMgr *pSpellMgr = pApp->GetSpellMgr();
	CSpell *pSpell = pSpellMgr->AddSpell();
	if (!pSpell)
		return;

	HTREEITEM hItem = m_tree.InsertItem(pSpell->GetName(), 2, 2, hParent);
	m_tree.SetItemData(hItem, (DWORD)pSpell);
	m_tree.SelectOnly(hItem);
	m_tree.EnsureVisible(hItem);
	m_tree.EditLabel(hItem);
}

void CEffectListDlg::OnRename()
{
	m_tree.EditLabel(m_tree.GetSelectedItem());
}

void CEffectListDlg::SortTree(HTREEITEM hItem)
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

void CEffectListDlg::OnEditFind()
{
	if (::IsWindow(m_tree.GetSafeHwnd()))
		m_tree.ShowFindDialog();
}

void CEffectListDlg::OnUpdateEditFind(CCmdUI* pCmdUI)
{
	if (::IsWindow(m_tree.GetSafeHwnd()))
		m_tree.OnUpdateFind(pCmdUI);
	else
		pCmdUI->Enable(FALSE);
}

void CEffectListDlg::OnFindNext()
{
	if (::IsWindow(m_tree.GetSafeHwnd()))
		m_tree.FindAgain();
}

void CEffectListDlg::OnUpdateFindNext(CCmdUI* pCmdUI)
{
	if (::IsWindow(m_tree.GetSafeHwnd()))
		m_tree.OnUpdateFindNext(pCmdUI);
	else
		pCmdUI->Enable(FALSE);
}

void CEffectListDlg::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
	CDialog::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
	g_Menu.OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
}

BOOL CEffectListDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_SizeCtrl.Initialize(this);
	m_SizeCtrl.AddControl(IDC_EFFECTTREE, 0, 0, 0, 0);

	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
	m_tree.SetImageList(pApp->GetImageList(), TVSIL_NORMAL);
	m_tree.InsertItem("[Effects]", 0, 1, NULL);

	HACCEL hAccel = LoadAccelerators(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_EFFECTPOPUP));
	if (hAccel)
		g_Menu.AddAccelerators(hAccel);

	return TRUE;
}

void CEffectListDlg::OnEndlabeleditTree(NMHDR* pNMHDR, LRESULT* pResult)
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
	CSpellMgr *pSpellMgr = pApp->GetSpellMgr();
	CString sOldName = m_tree.GetItemText(hItem);
	if (sOldName.CompareNoCase(sName) != 0)
	{
		if (pSpellMgr->FindSpellByName(sName))
		{
			CString sError;
			sError.Format("An effect with the name '%s' already exists.", sName);
			MessageBox(sError, "Error Renaming Effect", MB_OK | MB_ICONWARNING);
			m_tree.SetFocus();
		}
		else
		{
			CSpell *pSpell = (CSpell *)m_tree.GetItemData(hItem);
			pSpell->SetName(sName);
			m_tree.SetItemText(hItem, sName);

			pApp->UpdateViewNames();
			SortTree(m_tree.GetRootItem());
		}
	}
}

void CEffectListDlg::OnImport()
{
	char sDir[MAX_PATH + 1];
	GetCurrentDirectory(MAX_PATH + 1, sDir);

	CFileDialog fileDlg(TRUE, "*.Fx00c", "*.Fx00c", OFN_OVERWRITEPROMPT,
		"Effect Files (*.Fx00a,*.Fx00c)|*.Fx00a;*.Fx00c|All Files (*.*)|*.*||");
	fileDlg.GetOFN().lpstrInitialDir = sDir;

	if (fileDlg.DoModal() == IDOK)
	{
		CImportSpellsDlg dlg(fileDlg.GetPathName());

		if (dlg.DoModal() == IDOK)
		{
			CSpellMgr *pSpellMgr = ((CSpellEdApp *)AfxGetApp())->GetSpellMgr();

			CLinkListNode<CSpell *> *pSpellNode = dlg.m_selectedSpells.GetHead();
			while (pSpellNode)
			{
				CSpell *pSpell = pSpellNode->m_Data;

				// The prefabs of the other file aren't imported

				CLinkListNode<CTrack *> *pTrackNode = pSpell->GetPhase()->GetTracks()->GetHead();
				while (pTrackNode)
				{
					CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();
					while (pKeyNode)
					{
						pKeyNode->m_Data->Disconnect();
						pKeyNode = pKeyNode->m_pNext;
					}
					pTrackNode = pTrackNode->m_pNext;
				}

				// Move the effect from the dialog to our list

				dlg.m_spellMgr.GetSpells()->Remove(pSpell);

				CString sName;
				pSpellMgr->GetUniqueSpellName(pSpell->GetName(), sName);
				pSpell->SetName(sName);
				pSpellMgr->GetSpells()->AddTail(pSpell);

				HTREEITEM hItem = m_tree.InsertItem(pSpell->GetName(), 2, 2, m_tree.GetRootItem());
				m_tree.SetItemData(hItem, (DWORD)pSpell);

				pSpellNode = pSpellNode->m_pNext;
			}

			SortTree(m_tree.GetRootItem());
		}
	}
}

void CEffectListDlg::OnDuplicate()
{
	CMultiSelTreeCtrl::CItemList lstItems;
	m_tree.GetSelectedItems(lstItems);
	for (uint32 i = 0; i < lstItems.size(); i++)
	{
		m_tree.Expand(lstItems[i], TVE_EXPAND);
		m_tree.ExpandChildren(lstItems[i], TRUE, TRUE);
		m_tree.SelectChildren(lstItems[i], TRUE, TRUE);
	}

	m_tree.SetFilter(FilterEffects, NULL);

	uint32 nSelected = m_tree.GetSelectedCount(-1);
	if (nSelected < 1)
	{
		MessageBox("No effects are selected for copying...", "Effect Duplicate Error", MB_OK | MB_ICONWARNING);
		m_tree.SetFocus();
		return;
	}

	if (nSelected > 4)
	{
		CString sMessage;
		sMessage.Format("You currently have %d effects in the selection...\n\nDo you really want to duplicate these?", nSelected);
		if (MessageBox(sMessage, "Duplicate Effects?", MB_OKCANCEL) != IDOK)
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

		CSpell *pSpell = (CSpell *)m_tree.GetItemData(hItem);
		CSpell *pNewSpell = pSpellMgr->AddSpell();

		CString sName;
		pSpellMgr->GetUniqueSpellName(pSpell->GetName(), sName);
		pNewSpell->SetName(sName);

		CPhase *pNewPhase = pNewSpell->GetPhase();
		pNewPhase->SetPhaseLength(pSpell->GetPhase()->GetPhaseLength());

		CLinkListNode<CTrack *> *pTrackNode = pSpell->GetPhase()->GetTracks()->GetHead();
		while (pTrackNode)
		{
			CTrack *pNewTrack = new CTrack;

			CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();
			while (pKeyNode)
			{
				CKey *pNewKey = pKeyNode->GetData()->Clone();
				pNewKey->SetID(pKeyNode->GetData()->GetID());

				if (pKeyNode->GetData()->IsLinked())
					pNewKey->SetMotionLink(pKeyNode->GetData()->GetLinkedID());
				else
					pNewKey->ClearMotionLink();

				pNewTrack->GetKeys()->AddTail(pNewKey);
				pKeyNode = pKeyNode->m_pNext;
			}

			pNewPhase->GetTracks()->AddTail(pNewTrack);
			pTrackNode = pTrackNode->m_pNext;
		}
		pNewPhase->SetupUniqueID();

		HTREEITEM hNewItem = m_tree.InsertItem(pNewSpell->GetName(), 2, 2, m_tree.GetParentItem(hItem));
		m_tree.SetItemData(hNewItem, (DWORD)pNewSpell);
		m_tree.SelectOnly(hNewItem);
		m_tree.EnsureVisible(hNewItem);
	}

	SortTree(m_tree.GetRootItem());
}

void CEffectListDlg::OnDelete()
{
	CMultiSelTreeCtrl::CItemList lstItems;
	m_tree.GetSelectedItems(lstItems);
	for (uint32 i = 0; i < lstItems.size(); i++)
	{
		m_tree.Expand(lstItems[i], TVE_EXPAND);
		m_tree.ExpandChildren(lstItems[i], TRUE, TRUE);
		m_tree.SelectChildren(lstItems[i], TRUE, TRUE);
	}

	m_tree.SetFilter(FilterEffects, NULL);

	uint32 nSelected = m_tree.GetSelectedCount();
	uint32 nEffects = m_tree.GetSelectedCount(-1);
	uint32 nGroups = nSelected - nEffects;
	if (nSelected < 1)
		return;

	CString sMessage;
	sMessage.Format("%d groups selected.\n%d effects selected.\n\nDo you really want to delete all of these?", nGroups, nEffects);
	if (MessageBox(sMessage, "Delete Selection?", MB_OKCANCEL) != IDOK)
	{
		m_tree.SetFocus();
		return;
	}
	m_tree.SetFocus();

	m_tree.GetSelectedItems(lstItems);
	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
	CSpellMgr *pSpellMgr = pApp->GetSpellMgr();

	// The effects go first, then the groups that held them

	for (uint32 nItem = 0; nItem < lstItems.size(); nItem++)
	{
		HTREEITEM hItem = lstItems[nItem];
		if (m_tree.GetItemType(hItem) == 2)
		{
			CSpell *pSpell = (CSpell *)m_tree.GetItemData(hItem);
			pApp->CloseSpellViews(pSpell);
			pSpellMgr->DeleteSpell(pSpell);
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

void CEffectListDlg::OnOpen()
{
	CMultiSelTreeCtrl::CItemList lstItems;
	m_tree.GetSelectedItems(lstItems);
	for (uint32 i = 0; i < lstItems.size(); i++)
	{
		m_tree.Expand(lstItems[i], TVE_EXPAND);
		m_tree.ExpandChildren(lstItems[i], TRUE, TRUE);
		m_tree.SelectChildren(lstItems[i], TRUE, TRUE);
	}

	m_tree.SetFilter(FilterEffects, NULL);

	uint32 nSelected = m_tree.GetSelectedCount(-1);
	if (nSelected < 1)
	{
		MessageBox("No effects are selected for opening...", "Effect Open Error", MB_OK | MB_ICONWARNING);
		m_tree.SetFocus();
		return;
	}

	if (nSelected > 4)
	{
		CString sMessage;
		sMessage.Format("You currently have %d effects in the selection...\n\nDo you really want to open these for editing?", nSelected);
		if (MessageBox(sMessage, "Open Effects?", MB_OKCANCEL) != IDOK)
		{
			m_tree.SetFocus();
			return;
		}
		m_tree.SetFocus();
	}

	m_tree.GetSelectedItems(lstItems);
	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
	CMainFrame *pMainWnd = (CMainFrame *)AfxGetMainWnd();

	for (uint32 nItem = 0; nItem < lstItems.size(); nItem++)
	{
		HTREEITEM hItem = lstItems[nItem];
		if (m_tree.GetItemType(hItem) != 2)
			continue;

		CSpell *pSpell = (CSpell *)m_tree.GetItemData(hItem);
		CSpellEdView *pView = pApp->GetViewBySpell(pSpell);
		if (pView)
		{
			pView->GetParent()->BringWindowToTop();
		}
		else
		{
			CDocument *pDoc = pApp->GetDocTemplate()->CreateNewDocument();
			CChildFrame *pFrame = (CChildFrame *)pApp->GetDocTemplate()->CreateNewFrame(pDoc, NULL);
			pFrame->GetView()->Init(pSpell);
			pFrame->GetView()->GetDocument()->SetTitle(pSpell->GetName());
			pApp->GetDocTemplate()->InitialUpdateFrame(pFrame, NULL);
			pMainWnd->RecalcLayout();
		}
	}
}

void CEffectListDlg::MoveSelection(HTREEITEM hParent)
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

BOOL CEffectListDlg::OnCommand(WPARAM wParam, LPARAM lParam)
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

void CEffectListDlg::OnLButtonUp(UINT nFlags, CPoint point)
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

void CEffectListDlg::OnKeydownTree(NMHDR* pNMHDR, LRESULT* pResult)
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

void CEffectListDlg::OnDblclkTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	if (m_tree.GetItemType(m_tree.GetSelectedItem()) == 2)
		OnOpen();
}
