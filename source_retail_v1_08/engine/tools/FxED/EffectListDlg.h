//------------------------------------------------------------------
//
//   MODULE  : EFFECTLISTDLG.H
//
//   PURPOSE : List of the effects
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

#ifndef __EFFECTLISTDLG_H__
#define __EFFECTLISTDLG_H__

// Includes....

#include "resource.h"
#include "dialogsizectrl.h"
#include "MultiSelTreeCtrl.h"

class CEffectListDlg : public CDialog
{
	public :

		CEffectListDlg(CWnd* pParent = NULL);   // standard constructor

		enum { IDD = IDD_EFFECTLIST };

		CMultiSelTreeCtrl			m_tree;

		// Member Functions

		void						Clear();
		void						SortTree(HTREEITEM hItem);

	protected :

		virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
		virtual BOOL OnInitDialog();
		virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);

		// Member Functions

		void						MoveSelection(HTREEITEM hParent);

		// Member Variables

		DialogSizeCtrl				m_SizeCtrl;
		bool						m_bDragging;
		HTREEITEM					m_hDropItem;

		// Generated message map functions

		afx_msg void OnSize(UINT nType, int cx, int cy);
		afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
		afx_msg void OnMouseMove(UINT nFlags, CPoint point);
		afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
		afx_msg void OnBegindragTree(NMHDR* pNMHDR, LRESULT* pResult);
		afx_msg void OnBeginlabeleditTree(NMHDR* pNMHDR, LRESULT* pResult);
		afx_msg void OnEndlabeleditTree(NMHDR* pNMHDR, LRESULT* pResult);
		afx_msg void OnKeydownTree(NMHDR* pNMHDR, LRESULT* pResult);
		afx_msg void OnDblclkTree(NMHDR* pNMHDR, LRESULT* pResult);
		afx_msg void OnNewGroup();
		afx_msg void OnNewEffect();
		afx_msg void OnImport();
		afx_msg void OnDuplicate();
		afx_msg void OnDelete();
		afx_msg void OnRename();
		afx_msg void OnOpen();
		afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
		afx_msg LRESULT OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam);
		afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
		afx_msg void OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct);
		afx_msg void OnEditFind();
		afx_msg void OnUpdateEditFind(CCmdUI* pCmdUI);
		afx_msg void OnFindNext();
		afx_msg void OnUpdateFindNext(CCmdUI* pCmdUI);
		afx_msg LRESULT OnShowPage(WPARAM wParam, LPARAM lParam);
		DECLARE_MESSAGE_MAP()
};

#endif
