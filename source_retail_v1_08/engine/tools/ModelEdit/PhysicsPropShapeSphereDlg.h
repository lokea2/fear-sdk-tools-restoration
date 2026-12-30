// PhysicsPropShapeSphereDlg.h: the physics properties of a sphere
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSPROPSHAPESPHEREDLG_H__
#define __PHYSICSPROPSHAPESPHEREDLG_H__

#include "TabbedDialog.h"
#include "FloatSpinCtrl.h"

class CPhysicsSphere;

class CPhysicsPropShapeSphereDlg : public CTabbedDialog
{
	DECLARE_DYNAMIC(CPhysicsPropShapeSphereDlg)

public:
	CPhysicsPropShapeSphereDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsPropShapeSphereDlg();

	enum { IDD = IDD_PHYSICS_PROP_SPHERE };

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
	afx_msg void OnChangeRadius();
	afx_msg void OnChangeDensity();
	afx_msg void OnFitMass();
	DECLARE_MESSAGE_MAP()

	CPhysicsSphere*	m_pShape;
	int		m_nUpdating;	// > 0 while the controls are filled in

	CEdit	m_editMass;
	CEdit	m_editWeight;
	CEdit	m_editDensity;
	CEdit	m_editRadius;
	CFloatSpinCtrl	m_spinMass;
	CFloatSpinCtrl	m_spinDensity;
	CFloatSpinCtrl	m_spinRadius;
};

#endif  // __PHYSICSPROPSHAPESPHEREDLG_H__
