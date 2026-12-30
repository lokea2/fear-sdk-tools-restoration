// PhysicsPropModelDlg.h: the physics properties of the model
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSPROPMODELDLG_H__
#define __PHYSICSPROPMODELDLG_H__

#include "TabbedDialog.h"
#include "FloatSpinCtrl.h"


class CPhysicsPropModelDlg : public CTabbedDialog
{
	DECLARE_DYNAMIC(CPhysicsPropModelDlg)

public:
	CPhysicsPropModelDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsPropModelDlg();

	enum { IDD = IDD_PHYSICS_PROP_MODEL };

	// around the filling of the controls (the names are ours)
	int		BeginUpdate()		{ return ++m_nUpdating; }
	int		EndUpdate()			{ return --m_nUpdating; }
	bool	CanUpdate() const	{ return m_nUpdating == 0; }

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	// fills the list of the nodes
	bool	PopulateList();

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnChangeRadius();
	afx_msg void OnChangeWeight();
	afx_msg void OnChangeDensity();
	afx_msg void OnKillfocusEdit(UINT nID);
	afx_msg void OnSelchangeNode();
	afx_msg void OnNormalize();
	DECLARE_MESSAGE_MAP()

	Model*	m_pModel;
	int		m_nUpdating;	// > 0 while the controls are filled in

	CComboBox	m_comboNode;
	CEdit	m_editRadius;
	CEdit	m_editWeight;
	CEdit	m_editDensity;
	CFloatSpinCtrl	m_spinRadius;
	CFloatSpinCtrl	m_spinWeight;
	CFloatSpinCtrl	m_spinDensity;
};

#endif  // __PHYSICSPROPMODELDLG_H__
