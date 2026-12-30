//------------------------------------------------------------------
//
//   MODULE  : FXPROPDLG.H
//
//   PURPOSE : Edits the properties of a key or of a prefab
//
//------------------------------------------------------------------

#ifndef __FXPROPDLG_H__
#define __FXPROPDLG_H__

// Includes....

#include "resource.h"
#include "EffectPropertySet.h"
#include "EffectPropertyCtrls.h"
#include "WindowToolTip.h"
#include <vector>

class CFxPropDlg : public CDialog
{
	public :

		CFxPropDlg(const CEffectPropertySet *pPropertySet, CWnd* pParent = NULL);

		enum { IDD = IDD_FXPROP };

		// Accessors

		CEffectPropertySet&			GetPropertySet() { return m_PropertySet; }

	protected :

		virtual void				DoDataExchange(CDataExchange* pDX);
		virtual BOOL				OnInitDialog();
		virtual BOOL				OnCommand(WPARAM wParam, LPARAM lParam);

		afx_msg void				OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
		afx_msg BOOL				OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
		afx_msg void				OnOpenParent();
		afx_msg void				OnDisconnect();

		DECLARE_MESSAGE_MAP()

	public :

		virtual BOOL				DestroyWindow();

	private :

		// The controls of one property. All the names below are ours.

		struct SRow
		{
			CEffectPropertyCtrls   *m_pCtrls;
			CButton				   *m_pInherit;
		};

		// The area of the properties and the number of rows that fit into it

		CRect						GetPropsRect();
		uint32						GetNumVisibleRows();
		bool						IsRowVisible(uint32 nRow);
		void						UpdateScrollBar();

		void						MoveRow(uint32 nRow, int nOffset);
		void						ShowRow(uint32 nRow);
		bool						EnableRow(uint32 nRow);

		// Copy the values from the controls to the properties and back

		void						SaveValues();
		void						LoadValue(uint32 nRow);
		void						LoadValues();

		// Member Variables

		CEffectPropertySet			m_PropertySet;
		std::vector<SRow>			m_lstRows;
		int							m_nScrollPos;
		bool						m_bScroll;
		CWindowToolTip				m_ToolTip;
};

#endif
