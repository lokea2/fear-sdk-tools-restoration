// PhysicsWeightEditDlg.h: the physics weight sets of the model
//
//////////////////////////////////////////////////////////////////////

#ifndef __PHYSICSWEIGHTEDITDLG_H__
#define __PHYSICSWEIGHTEDITDLG_H__

#include "TabbedDialog.h"
#include "FloatSpinCtrl.h"

class CPhysicsWeightEditDlg : public CTabbedDialog
{
	DECLARE_DYNAMIC(CPhysicsWeightEditDlg)

public:
	CPhysicsWeightEditDlg(CWnd* pParent = NULL);
	virtual ~CPhysicsWeightEditDlg();

	enum { IDD = IDD_PHYSICS_WEIGHTEDIT };

	int		DoModal(Model* pModel);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	// the fields that SaveValueFields() writes to the selected nodes
	enum { eFieldVelocity = 1, eFieldHierarchy = 2, eFieldPhysics = 4 };

	void	EnableValueFields(bool bEnable);
	bool	PopulateNodeList();
	bool	PopulateSetList();
	void	GetSelectedNodeList(std::vector<uint32>& Nodes);
	void	UpdateValueFields();
	void	SaveValueFields(uint32 nFields);

	afx_msg LRESULT OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg void OnBnClickedPhysweightBtnNewSet();
	afx_msg void OnBnClickedPhysweightBtnDelSet();
	afx_msg void OnBnClickedPhysweightBtnCopySet();
	afx_msg void OnBnClickedShapesOnly();
	afx_msg void OnBnClickedPhysics();
	afx_msg void OnKillfocusEdit(UINT nID);
	afx_msg void OnChangeEdit(UINT nID);
	afx_msg void OnSelchangeSets();
	afx_msg void OnSelchangeNodes();
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	DECLARE_MESSAGE_MAP()

	Model*			m_pModel;

	CListBox		m_listSets;
	CListBox		m_listNodes;
	CButton			m_btnNewSet;
	CButton			m_btnDelSet;
	CButton			m_btnCopySet;
	CButton			m_checkShapesOnly;
	CButton			m_checkPhysics;
	CEdit			m_editVelocity;
	CEdit			m_editHierarchy;
	CStatic			m_staticVelocity;
	CStatic			m_staticHierarchy;
	CStatic			m_staticFrame;
	CFloatSpinCtrl	m_spinVelocity;
	CFloatSpinCtrl	m_spinHierarchy;
};

#endif  // __PHYSICSWEIGHTEDITDLG_H__
