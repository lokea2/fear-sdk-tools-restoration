// PhysicsConsWheelDlg.h: the values of a wheel constraint
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSCONSWHEELDLG_H__
#define __PHYSICSCONSWHEELDLG_H__

#include "FloatSpinCtrl.h"

class CPhysicsWheel;

class CPhysicsConsWheelDlg : public CDialog
{
	DECLARE_DYNAMIC(CPhysicsConsWheelDlg)

public:
	CPhysicsConsWheelDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsConsWheelDlg();

	enum { IDD = IDD_PHYSICS_CONS_WHEEL };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnChangeSuspensionMin();
	afx_msg void OnChangeSuspensionMax();
	afx_msg void OnChangeStrength();
	afx_msg void OnChangeDamping();
	afx_msg void OnKillfocusEdit(UINT nID);
	DECLARE_MESSAGE_MAP()

	CPhysicsWheel*			m_pConstraint;
	int						m_nUpdating;	// > 0 while the controls are filled in

	CEdit			m_editSuspensionMin;
	CEdit			m_editSuspensionMax;
	CEdit			m_editStrength;
	CEdit			m_editDamping;
	CFloatSpinCtrl	m_spinSuspensionMin;
	CFloatSpinCtrl	m_spinSuspensionMax;
	CFloatSpinCtrl	m_spinStrength;
	CFloatSpinCtrl	m_spinDamping;
};

#endif  // __PHYSICSCONSWHEELDLG_H__
