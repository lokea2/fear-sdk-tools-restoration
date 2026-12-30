// PhysicsConsLimitedHingeDlg.h: the values of a limited hinge
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSCONSLIMITEDHINGEDLG_H__
#define __PHYSICSCONSLIMITEDHINGEDLG_H__

#include "FloatSpinCtrl.h"

class CPhysicsLimitedHinge;

class CPhysicsConsLimitedHingeDlg : public CDialog
{
	DECLARE_DYNAMIC(CPhysicsConsLimitedHingeDlg)

public:
	CPhysicsConsLimitedHingeDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsConsLimitedHingeDlg();

	enum { IDD = IDD_PHYSICS_CONS_LIMITEDHINGE };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnChangeAngleMin();
	afx_msg void OnChangeAngleMax();
	afx_msg void OnChangeFriction();
	afx_msg void OnKillfocusEdit(UINT nID);
	DECLARE_MESSAGE_MAP()

	CPhysicsLimitedHinge*	m_pConstraint;
	int						m_nUpdating;	// > 0 while the controls are filled in

	CEdit			m_editAngleMin;
	CFloatSpinCtrl	m_spinAngleMin;
	CEdit			m_editAngleMax;
	CFloatSpinCtrl	m_spinAngleMax;
	CEdit			m_editFriction;
	CFloatSpinCtrl	m_spinFriction;
};

#endif  // __PHYSICSCONSLIMITEDHINGEDLG_H__
