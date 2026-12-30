//------------------------------------------------------------------
//
//   MODULE  : SPELLDLGBAR.H
//
//   PURPOSE : Bar with the lists of the effects and of the prefabs
//
//   CSpellDlgBar comes from Jupiter, the names of the members are ours.
//
//------------------------------------------------------------------

#ifndef __SPELLDLGBAR_H__
#define __SPELLDLGBAR_H__

// Sent to a page of the bar when it is shown or hidden
#define WM_USER_SHOWPAGE				(WM_APP + 100)

// Includes....

#include "resource.h"
#include "dialogsizectrl.h"
#include "SequencerWnd.h"
#include "EffectListDlg.h"
#include "PrefabListDlg.h"

class CSpellDlgBar : public CDialogBar
{
	public :

		CSpellDlgBar();

		virtual CSize CalcDynamicLayout(int nLength, DWORD nMode);
		virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz);

		// Member Functions

		bool						Init();
		void						ResizeBar(int nOffset);
		void						Collapse();
		void						Restore();

		// Accessors

		CEffectListDlg*				GetEffectListDlg() { return &m_dlgEffects; }
		CPrefabListDlg*				GetPrefabListDlg() { return &m_dlgPrefabs; }

	private :

		enum { ePage_Effects, ePage_Prefabs, NUM_PAGES };

		// Member Functions

		void						CreateSplitter();
		void						CreatePages();

		// Member Variables

		bool						m_bInitialized;
		DialogSizeCtrl				m_SizeCtrl;
		CSequencerWnd				m_wndSplitter;
		int							m_nSplitterWidth;
		CSize						m_szBar;
		CSize						m_szRestore;
		int							m_nPage;
		CDialog					   *m_pPages[NUM_PAGES];
		CEffectListDlg				m_dlgEffects;
		CPrefabListDlg				m_dlgPrefabs;

	protected :

		afx_msg void OnSize(UINT nType, int cx, int cy);
		afx_msg void OnDestroy();
		afx_msg void OnSelchangeTab(NMHDR* pNMHDR, LRESULT* pResult);
		DECLARE_MESSAGE_MAP()
};

#endif
