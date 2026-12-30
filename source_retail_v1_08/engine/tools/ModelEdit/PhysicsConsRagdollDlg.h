// PhysicsConsRagdollDlg.h: the values of a ragdoll constraint
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSCONSRAGDOLLDLG_H__
#define __PHYSICSCONSRAGDOLLDLG_H__

#include "FloatSpinCtrl.h"

class CPhysicsRagdoll;

class CPhysicsConsRagdollDlg : public CDialog
{
	DECLARE_DYNAMIC(CPhysicsConsRagdollDlg)

public:
	CPhysicsConsRagdollDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsConsRagdollDlg();

	enum { IDD = IDD_PHYSICS_CONS_RAGDOLL };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnChangeTwistMin();
	afx_msg void OnChangeTwistMax();
	afx_msg void OnChangePosAngle();
	afx_msg void OnChangeNegAngle();
	afx_msg void OnChangeConeMin();
	afx_msg void OnChangeConeMax();
	afx_msg void OnChangeFriction();
	afx_msg void OnKillfocusEdit(UINT nID);
	DECLARE_MESSAGE_MAP()

	CPhysicsRagdoll*		m_pConstraint;
	int						m_nUpdating;	// > 0 while the controls are filled in

	CEdit			m_editTwistMin;
	CFloatSpinCtrl	m_spinTwistMin;
	CEdit			m_editTwistMax;
	CFloatSpinCtrl	m_spinTwistMax;
	CEdit			m_editPosAngle;
	CFloatSpinCtrl	m_spinPosAngle;
	CEdit			m_editNegAngle;
	CFloatSpinCtrl	m_spinNegAngle;
	CEdit			m_editConeMin;
	CFloatSpinCtrl	m_spinConeMin;
	CEdit			m_editConeMax;
	CFloatSpinCtrl	m_spinConeMax;
	CEdit			m_editFriction;
	CFloatSpinCtrl	m_spinFriction;
};

#endif  // __PHYSICSCONSRAGDOLLDLG_H__
