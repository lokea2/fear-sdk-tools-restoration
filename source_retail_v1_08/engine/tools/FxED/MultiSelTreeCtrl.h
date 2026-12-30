//------------------------------------------------------------------
//
//   MODULE  : MULTISELTREECTRL.H
//
//   PURPOSE : Tree control with multiple selection, a selection
//             rectangle and a find dialog
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

#ifndef __MULTISELTREECTRL_H__
#define __MULTISELTREECTRL_H__

// Includes....

#include <afxcmn.h>
#include <afxdlgs.h>
#include <vector>

// The state bit that commctrl.h reserves; here it stands for the focused item
#ifndef TVIS_FOCUSED
#define TVIS_FOCUSED				0x0001
#endif

class CMultiSelTreeCtrl : public CTreeCtrl
{
	public :

		typedef std::vector<HTREEITEM> CItemList;

		// Decides whether a selected item counts, see GetSelectedCount(int)
		typedef bool (*FilterFn)(CMultiSelTreeCtrl *pTree, HTREEITEM hItem, int nType, void *pUser);

		// Constructor

		CMultiSelTreeCtrl();

		// Destructor

		virtual ~CMultiSelTreeCtrl();

		// Member Functions

		int							GetItemType(HTREEITEM hItem);
		void						SetFilter(FilterFn pfnFilter, void *pUser) { m_pfnFilter = pfnFilter; m_pFilterUser = pUser; }

		HTREEITEM					GetFirstSelectedItem();
		HTREEITEM					GetNextSelectedItem(HTREEITEM hItem);
		uint32						GetSelectedCount();
		int							GetSelectedCount(int nType);
		int							GetSelectedCountAtDepth(int nDepth);
		void						GetSelectedItems(CItemList &lstItems);

		UINT						GetItemState(HTREEITEM hItem, UINT nStateMask);
		BOOL						SetItemState(HTREEITEM hItem, UINT nState, UINT nStateMask);
		BOOL						SelectOnly(HTREEITEM hItem);
		void						SelectAll(BOOL bSelect)
		{
			for (HTREEITEM hItem = GetRootItem(); hItem; hItem = GetNextVisibleItem(hItem))
			{
				if (bSelect ? !(CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED)
							: (CTreeCtrl::GetItemState(hItem, TVIS_SELECTED) & TVIS_SELECTED))
					SetItemState(hItem, bSelect ? TVIS_SELECTED : 0, TVIS_SELECTED);
			}
		}
		void						SelectAllBut(BOOL bSelect, HTREEITEM hIgnore);
		void						SelectRange(HTREEITEM hFrom, HTREEITEM hTo, BOOL bOnly);
		BOOL						SelectChildren(HTREEITEM hParent, BOOL bSelect, BOOL bRecurse);
		void						ExpandChildren(HTREEITEM hParent, BOOL bExpand, BOOL bRecurse);

		void						MoveItem(HTREEITEM hItem, HTREEITEM hNewParent);
		HTREEITEM					GetNextTreeItem(HTREEITEM hItem);
		HTREEITEM					FindItemByData(DWORD dwData, BOOL bFromRoot);
		CString						GetUniqueName(CString sName, HTREEITEM hParent, HTREEITEM hIgnore, int nType);

		void						ShowFindDialog();
		void						ShowFindDialog(int nCmdShow);
		BOOL						Find(LPCTSTR pText, bool bWholeWord, bool bMatchCase, bool bDown, BOOL bReserved);
		void						FindAgain();
		void						OnUpdateFind(CCmdUI *pCmdUI);
		void						OnUpdateFindNext(CCmdUI *pCmdUI);

	private :

		// Member Functions

		LRESULT						NotifyParent(LPNMHDR pNMHDR);
		void						ClickItem(HTREEITEM hItem, UINT nFlags, CPoint point);
		void						DragSelection(UINT nFlags, CPoint point);
		void						UpdateRectSelection(LPCRECT pRect, UINT nFlags, CItemList &lstItems);
		BOOL						FindDown(BOOL bReserved);
		BOOL						FindUp(BOOL bReserved);

		// Member Variables

		HTREEITEM					m_hAnchor;
		BOOL						m_bNotifying;
		BOOL						m_bDragSelecting;
		FilterFn					m_pfnFilter;
		void					   *m_pFilterUser;
		CFindReplaceDialog		   *m_pFindDlg;
		CString						m_sFind;
		bool						m_bMatchCase;
		bool						m_bWholeWord;
		bool						m_bFindDown;
		bool						m_bFindDlgOpen;

	protected :

		//{{AFX_MSG(CMultiSelTreeCtrl)
		afx_msg void OnSetFocus(CWnd* pOldWnd);
		afx_msg void OnKillFocus(CWnd* pNewWnd);
		afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
		afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
		afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
		afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
		afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
		afx_msg BOOL OnItemExpanding(NMHDR* pNMHDR, LRESULT* pResult);
		afx_msg void OnTreeKeyDown(NMHDR* pNMHDR, LRESULT* pResult);
		//}}AFX_MSG
		afx_msg LRESULT OnFindDialogMessage(WPARAM wParam, LPARAM lParam);
		DECLARE_MESSAGE_MAP()
};

#endif
