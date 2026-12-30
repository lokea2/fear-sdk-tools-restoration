// PhysicsBaseDlg.h: the dialog that holds the pages for the physics data of the model
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSBASEDLG_H__
#define __PHYSICSBASEDLG_H__

#include "ClassicTabCtrl.h"
#include "PhysicsPropertiesDlg.h"
#include "PhysicsConstraintsDlg.h"
#include "PhysicsWeightEditDlg.h"

class CPhysicsBaseDlg : public CDialog
{
	DECLARE_DYNAMIC(CPhysicsBaseDlg)

public:
	CPhysicsBaseDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsBaseDlg();

	enum { IDD = IDD_PHYSICS };

	// shows the physics data of this model in the pages
	void	SetModel(Model* pModel);
	Model*	GetModel() { return m_pModel; }

	void	SetCurrentTab(uint32 dwTab);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	void	ShowTab(uint32 dwTab);
	void	PlaceTab(CWnd* pTab, int cx, int cy);
	void	ResizeTabs(int cx, int cy);

	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnTcnSelchangePhysicsTab(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnPhysicsOK();
	DECLARE_MESSAGE_MAP()

	Model*					m_pModel;
	std::vector<CDialog*>	m_TabList;

	CPhysicsPropertiesDlg	m_PropertiesDlg;
	CPhysicsConstraintsDlg	m_ConstraintsDlg;
	CPhysicsWeightEditDlg	m_WeightEditDlg;
	CClassicTabCtrl			m_Tab;
};

#endif  // __PHYSICSBASEDLG_H__
