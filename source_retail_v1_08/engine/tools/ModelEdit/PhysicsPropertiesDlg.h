// PhysicsPropertiesDlg.h: the tree with the physics properties of the model, its nodes and shapes
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSPROPERTIESDLG_H__
#define __PHYSICSPROPERTIESDLG_H__

#include "TabbedDialog.h"
#include "PhysicsPropModelDlg.h"
#include "PhysicsPropNodeDlg.h"
#include "PhysicsPropShapeBoxDlg.h"
#include "PhysicsPropShapeSphereDlg.h"
#include "PhysicsPropShapeCapsuleDlg.h"

class CPhysicsPropertiesDlg : public CTabbedDialog
{
	DECLARE_DYNAMIC(CPhysicsPropertiesDlg)

public:
	CPhysicsPropertiesDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsPropertiesDlg();

	enum { IDD = IDD_PHYSICS_PROPERTIES };

	enum EPhysProp { ePhysPropModel, ePhysPropNode, ePhysPropBox, ePhysPropSphere, ePhysPropCapsule, ePhysPropSize };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	// shows one of the pages, all are hidden with -1
	void	ShowChild(int iChild);
	void	PlaceChild(CWnd* pChild, int cx, int cy);
	void	PlaceChildren(int cx, int cy);

	bool	PopulateTree();

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnTvnDeleteItemPhyPropTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnTvnSelChangedPhyPropTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNMRclickPhyPropTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNMClickPhyPropTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnPopupCenterOn();
	DECLARE_MESSAGE_MAP()

	CPhysicsPropModelDlg		m_ModelDlg;
	CPhysicsPropNodeDlg			m_NodeDlg;
	CPhysicsPropShapeBoxDlg		m_BoxDlg;
	CPhysicsPropShapeSphereDlg	m_SphereDlg;
	CPhysicsPropShapeCapsuleDlg	m_CapsuleDlg;
	CDialog*					m_pChildren[ePhysPropSize];

	CTreeCtrl	m_Tree;
	CImageList	m_ImageList;
	CMenu		m_Menu;
};

#endif  // __PHYSICSPROPERTIESDLG_H__
