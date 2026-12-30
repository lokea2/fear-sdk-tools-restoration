// PhysicsConsPrismaticDlg.h: the values of a prismatic constraint
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSCONSPRISMATICDLG_H__
#define __PHYSICSCONSPRISMATICDLG_H__

#include "FloatSpinCtrl.h"

class CPhysicsPrismatic;

class CPhysicsConsPrismaticDlg : public CDialog
{
	DECLARE_DYNAMIC(CPhysicsConsPrismaticDlg)

public:
	CPhysicsConsPrismaticDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsConsPrismaticDlg();

	enum { IDD = IDD_PHYSICS_CONS_PRISMATIC };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnChangeMovementMin();
	afx_msg void OnChangeMovementMax();
	afx_msg void OnChangeFriction();
	afx_msg void OnKillfocusEdit(UINT nID);
	DECLARE_MESSAGE_MAP()

	CPhysicsPrismatic*		m_pConstraint;
	int						m_nUpdating;	// > 0 while the controls are filled in

	CEdit			m_editMovementMin;
	CEdit			m_editMovementMax;
	CEdit			m_editFriction;
	CFloatSpinCtrl	m_spinMovementMin;
	CFloatSpinCtrl	m_spinMovementMax;
	CFloatSpinCtrl	m_spinFriction;
};

#endif  // __PHYSICSCONSPRISMATICDLG_H__
