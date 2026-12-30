// PhysicsConstraintsDlg.h: the list of the physics constraints
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSCONSTRAINTSDLG_H__
#define __PHYSICSCONSTRAINTSDLG_H__

#include "TabbedDialog.h"
#include "PhysicsConsStiffSpringDlg.h"
#include "PhysicsConsRagdollDlg.h"
#include "PhysicsConsLimitedHingeDlg.h"
#include "PhysicsConsWheelDlg.h"
#include "PhysicsConsPrismaticDlg.h"

class CPhysicsConstraintsDlg : public CTabbedDialog
{
	DECLARE_DYNAMIC(CPhysicsConstraintsDlg)

public:
	CPhysicsConstraintsDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsConstraintsDlg();

	enum { IDD = IDD_PHYSICS_CONSTRAINTS };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	// shows the page of a constraint type, all are hidden with -1
	void	ShowChild(int iChild);
	void	PlaceChild(CWnd* pChild, int cx, int cy);
	void	PlaceChildren(int cx, int cy);

	bool	PopulateList();

	// takes the arrow away from the header of the sorted column
	void	ClearSortArrow();
	static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnHdnItemclickList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnLvnItemchangedList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNMRclickList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnPopupCenterOn();
	DECLARE_MESSAGE_MAP()

	enum ESort { eSortNone, eSortNode1Up, eSortNode1Down, eSortNode2Up, eSortNode2Down, eSortTypeUp, eSortTypeDown };

	CPhysicsConsStiffSpringDlg	m_StiffSpringDlg;
	CPhysicsConsRagdollDlg		m_RagdollDlg;
	CPhysicsConsLimitedHingeDlg	m_LimitedHingeDlg;
	CPhysicsConsWheelDlg		m_WheelDlg;
	CPhysicsConsPrismaticDlg	m_PrismaticDlg;

	CListCtrl	m_List;
	ESort		m_eSort;
	CMenu		m_Menu;
	CDialog*	m_pChildren[CModelConstraint::eConstraintSize];
};

#endif  // __PHYSICSCONSTRAINTSDLG_H__
