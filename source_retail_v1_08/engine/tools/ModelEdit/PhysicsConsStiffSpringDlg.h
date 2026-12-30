// PhysicsConsStiffSpringDlg.h: the values of a stiff spring
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSCONSSTIFFSPRINGDLG_H__
#define __PHYSICSCONSSTIFFSPRINGDLG_H__

#include "FloatSpinCtrl.h"

class CPhysicsStiffSpring;

class CPhysicsConsStiffSpringDlg : public CDialog
{
	DECLARE_DYNAMIC(CPhysicsConsStiffSpringDlg)

public:
	CPhysicsConsStiffSpringDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsConsStiffSpringDlg();

	enum { IDD = IDD_PHYSICS_CONS_STIFFSPRING };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnChangeLength();
	afx_msg void OnKillfocusEdit(UINT nID);
	DECLARE_MESSAGE_MAP()

	CPhysicsStiffSpring*	m_pConstraint;
	int						m_nUpdating;	// > 0 while the controls are filled in

	CEdit			m_editLength;
	CFloatSpinCtrl	m_spinLength;
};

#endif  // __PHYSICSCONSSTIFFSPRINGDLG_H__
