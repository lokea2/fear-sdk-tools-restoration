// PhysicsPropNodeDlg.h: the physics properties of a node
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSPROPNODEDLG_H__
#define __PHYSICSPROPNODEDLG_H__

#include "TabbedDialog.h"
#include "FloatSpinCtrl.h"


class CPhysicsPropNodeDlg : public CTabbedDialog
{
	DECLARE_DYNAMIC(CPhysicsPropNodeDlg)

public:
	CPhysicsPropNodeDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsPropNodeDlg();

	enum { IDD = IDD_PHYSICS_PROP_NODE };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnChangeRestitution();
	afx_msg void OnChangeFriction();
	afx_msg void OnChangeGroup();
	afx_msg void OnKillfocusEdit(UINT nID);
	afx_msg void OnKillfocusGroup(UINT nID);
	DECLARE_MESSAGE_MAP()

	ModelNode*	m_pNode;
	int		m_nUpdating;	// > 0 while the controls are filled in

	CEdit	m_editRestitution;
	CEdit	m_editFriction;
	CEdit	m_editGroup;
	CFloatSpinCtrl	m_spinRestitution;
	CFloatSpinCtrl	m_spinFriction;
	CSpinButtonCtrl	m_spinGroup;
};

#endif  // __PHYSICSPROPNODEDLG_H__
