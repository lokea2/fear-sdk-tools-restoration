// PhysicsPropShapeBoxDlg.h: the physics properties of a box
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSPROPSHAPEBOXDLG_H__
#define __PHYSICSPROPSHAPEBOXDLG_H__

#include "TabbedDialog.h"
#include "FloatSpinCtrl.h"

class CPhysicsBox;

class CPhysicsPropShapeBoxDlg : public CTabbedDialog
{
	DECLARE_DYNAMIC(CPhysicsPropShapeBoxDlg)

public:
	CPhysicsPropShapeBoxDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsPropShapeBoxDlg();

	enum { IDD = IDD_PHYSICS_PROP_BOX };

	// around the filling of the controls (the names are ours)
	int		BeginUpdate()		{ return ++m_nUpdating; }
	int		EndUpdate()			{ return --m_nUpdating; }
	bool	CanUpdate() const	{ return m_nUpdating == 0; }

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	// shows the weight of the shape
	void	UpdateWeight(float fMassPercent);

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnKillfocusEdit(UINT nID);
	afx_msg void OnKillfocusMass();
	afx_msg void OnChangeMass();
	afx_msg void OnChangeX();
	afx_msg void OnChangeY();
	afx_msg void OnChangeZ();
	afx_msg void OnChangeDensity();
	afx_msg void OnFitMass();
	DECLARE_MESSAGE_MAP()

	CPhysicsBox*	m_pShape;
	int		m_nUpdating;	// > 0 while the controls are filled in

	CEdit	m_editMass;
	CEdit	m_editWeight;
	CEdit	m_editDensity;
	CEdit	m_editX;
	CEdit	m_editY;
	CEdit	m_editZ;
	CFloatSpinCtrl	m_spinMass;
	CFloatSpinCtrl	m_spinDensity;
	CFloatSpinCtrl	m_spinX;
	CFloatSpinCtrl	m_spinY;
	CFloatSpinCtrl	m_spinZ;
};

#endif  // __PHYSICSPROPSHAPEBOXDLG_H__
