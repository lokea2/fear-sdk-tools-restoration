// PhysicsWeightEditDlg.cpp: the physics weight sets of the model
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "StringDlg.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsBaseDlg.h"
#include "PhysicsWeightEditDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsWeightEditDlg, CTabbedDialog)

BEGIN_MESSAGE_MAP(CPhysicsWeightEditDlg, CTabbedDialog)
	ON_BN_CLICKED(IDC_PHYSWEIGHT_BTN_NEWSET, OnBnClickedPhysweightBtnNewSet)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_BN_CLICKED(IDC_PHYSWEIGHT_BTN_DELSET, OnBnClickedPhysweightBtnDelSet)
	ON_BN_CLICKED(IDC_PHYSWEIGHT_SHAPESONLY, OnBnClickedShapesOnly)
	ON_BN_CLICKED(IDC_PHYSWEIGHT_PHYSICS, OnBnClickedPhysics)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_PHYSWEIGHT_EDIT_VELOCITY, IDC_PHYSWEIGHT_EDIT_HIERARCHY, OnKillfocusEdit)
	ON_CONTROL_RANGE(EN_CHANGE, IDC_PHYSWEIGHT_EDIT_VELOCITY, IDC_PHYSWEIGHT_EDIT_HIERARCHY, OnChangeEdit)
	ON_LBN_SELCHANGE(IDC_PHYSWEIGHT_LIST_SETS, OnSelchangeSets)
	ON_LBN_SELCHANGE(IDC_PHYSWEIGHT_LIST_NODES, OnSelchangeNodes)
	ON_BN_CLICKED(IDC_PHYSWEIGHT_BTN_COPYSET, OnBnClickedPhysweightBtnCopySet)
	ON_WM_VSCROLL()
END_MESSAGE_MAP()

CPhysicsWeightEditDlg::CPhysicsWeightEditDlg(CWnd* pParent /*=NULL*/)
	: CTabbedDialog(CPhysicsWeightEditDlg::IDD, pParent)
{
	m_pModel = NULL;
}

CPhysicsWeightEditDlg::~CPhysicsWeightEditDlg()
{
}

void CPhysicsWeightEditDlg::DoDataExchange(CDataExchange* pDX)
{
	CTabbedDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_PHYSWEIGHT_LIST_SETS, m_listSets);
	DDX_Control(pDX, IDC_PHYSWEIGHT_LIST_NODES, m_listNodes);
	DDX_Control(pDX, IDC_PHYSWEIGHT_BTN_NEWSET, m_btnNewSet);
	DDX_Control(pDX, IDC_PHYSWEIGHT_BTN_DELSET, m_btnDelSet);
	DDX_Control(pDX, IDC_PHYSWEIGHT_SHAPESONLY, m_checkShapesOnly);
	DDX_Control(pDX, IDC_PHYSWEIGHT_EDIT_VELOCITY, m_editVelocity);
	DDX_Control(pDX, IDC_PHYSWEIGHT_EDIT_HIERARCHY, m_editHierarchy);
	DDX_Control(pDX, IDC_PHYSWEIGHT_PHYSICS, m_checkPhysics);
	DDX_Control(pDX, IDC_PHYSWEIGHT_STATIC_VELOCITY, m_staticVelocity);
	DDX_Control(pDX, IDC_PHYSWEIGHT_STATIC_HIERARCHY, m_staticHierarchy);
	DDX_Control(pDX, IDC_PHYSWEIGHT_STATIC_FRAME, m_staticFrame);
	DDX_Control(pDX, IDC_PHYSWEIGHT_BTN_COPYSET, m_btnCopySet);
	DDX_Control(pDX, IDC_PHYSWEIGHT_SPIN_VELOCITY, m_spinVelocity);
	DDX_Control(pDX, IDC_PHYSWEIGHT_SPIN_HIERARCHY, m_spinHierarchy);
}

int CPhysicsWeightEditDlg::DoModal(Model* pModel)
{
#line 82
	LTASSERT(pModel, __FUNCTION__);
	if (!pModel)
		return IDABORT;

	m_pModel = pModel;
	return CTabbedDialog::DoModal();
}

BOOL CPhysicsWeightEditDlg::OnInitDialog()
{
	CTabbedDialog::OnInitDialog();

	UDACCEL aAccel[] = { { 1, 10000 }, { 2, 100000 }, { 3, 1000000 } };
	m_spinVelocity.SetAccel(3, aAccel);
	m_spinHierarchy.SetAccel(3, aAccel);

	return TRUE;
}

LRESULT CPhysicsWeightEditDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	CPhysicsBaseDlg* pParent = (CPhysicsBaseDlg*)GetParent();
#line 109
	LTASSERT(pParent, __FUNCTION__);
	if (!pParent)
		return 0;

	m_pModel = pParent->GetModel();
#line 114
	LTASSERT(m_pModel, __FUNCTION__);
	if (m_pModel)
	{
		PopulateSetList();
		PopulateNodeList();
		if (m_listSets.GetCurSel() >= 0)
		{
			m_btnDelSet.EnableWindow(TRUE);
			m_btnCopySet.EnableWindow(TRUE);
		}
	}

	return 0;
}

void CPhysicsWeightEditDlg::EnableValueFields(bool bEnable)
{
	m_staticHierarchy.EnableWindow(bEnable);
	m_staticVelocity.EnableWindow(bEnable);
	m_editHierarchy.EnableWindow(bEnable);
	m_editVelocity.EnableWindow(bEnable);
	m_spinVelocity.EnableWindow(bEnable);
	m_spinHierarchy.EnableWindow(bEnable);
	m_checkPhysics.EnableWindow(bEnable);
	m_staticFrame.EnableWindow(bEnable);

	if (!bEnable)
	{
		m_editHierarchy.SetWindowText("");
		m_editVelocity.SetWindowText("");
		m_checkPhysics.SetCheck(BST_UNCHECKED);

		if (m_listSets.GetCount() <= 0)
		{
			m_listNodes.ResetContent();
			m_btnDelSet.EnableWindow(FALSE);
			m_btnCopySet.EnableWindow(FALSE);
		}
	}
}

bool CPhysicsWeightEditDlg::PopulateNodeList()
{
	m_listNodes.ResetContent();
	if (!m_pModel)
		return false;

	if (m_listSets.GetCount() > 0)
	{
		bool bShapesOnly = m_checkShapesOnly.GetCheck() == BST_CHECKED;
		for (uint32 nNode = 0; nNode < m_pModel->NumNodes(); nNode++)
		{
			ModelNode* pNode = m_pModel->GetNode(nNode);
			if (!bShapesOnly || pNode->m_Physics.HasShapes())
			{
				int nItem = m_listNodes.AddString(pNode->GetName());
				m_listNodes.SetItemData(nItem, nNode);
			}
		}
	}

	if (m_listNodes.GetSelCount() <= 0)
		EnableValueFields(false);

	return true;
}

bool CPhysicsWeightEditDlg::PopulateSetList()
{
	m_listSets.ResetContent();
	if (!m_pModel)
		return false;

	CModelPhysics& ModelPhysics = m_pModel->m_Physics;
	for (uint32 nSet = 0; nSet < ModelPhysics.m_PhysicsWeightSets.size(); nSet++)
		m_listSets.AddString(ModelPhysics.m_PhysicsWeightSets[nSet]->GetName());
	m_listSets.SetCurSel(0);

	return true;
}

void CPhysicsWeightEditDlg::GetSelectedNodeList(std::vector<uint32>& Nodes)
{
	int nSelected = m_listNodes.GetSelCount();
	if (nSelected > 0)
	{
		int* pItems = new int[nSelected];
		m_listNodes.GetSelItems(nSelected, pItems);
		for (int i = 0; i < nSelected; i++)
		{
			uint32 idxNode = m_listNodes.GetItemData(pItems[i]);
#line 231
			LTASSERT(m_pModel->NumNodes() > idxNode, __FUNCTION__);
			Nodes.push_back(idxNode);
		}
		delete [] pItems;
	}
}

// shows the values of the selected nodes, a field stays empty when they differ
void CPhysicsWeightEditDlg::UpdateValueFields()
{
	int iWeightSet = m_listSets.GetCurSel();
	int nSelected = m_listNodes.GetSelCount();
	if (iWeightSet < 0 || nSelected <= 0)
	{
		EnableValueFields(false);
		return;
	}

		std::vector<uint32> Nodes;
		GetSelectedNodeList(Nodes);

		CModelPhysics& ModelPhysics = m_pModel->m_Physics;
#line 255
		LTASSERT(ModelPhysics.m_PhysicsWeightSets.size() > (uint32)iWeightSet, __FUNCTION__);
		if (ModelPhysics.m_PhysicsWeightSets.size() <= (uint32)iWeightSet)
			return;

			CPhysicsWeightSet* pWeightSet = ModelPhysics.m_PhysicsWeightSets[iWeightSet];
#line 260
			LTASSERT(pWeightSet, __FUNCTION__);
			if (!pWeightSet)
				return;

				bool bSameHierarchy = true;
				bool bSameVelocity = true;
				bool bSamePhysics = true;
				CPhysicsWeightSet::SNodeWeight Weight = pWeightSet->m_NodeWeights[Nodes[0]];
				for (uint32 nNode = 1; nNode < Nodes.size(); nNode++)
				{
					CPhysicsWeightSet::SNodeWeight NodeWeight = pWeightSet->m_NodeWeights[Nodes[nNode]];
					if (NodeWeight.m_bPhysics != Weight.m_bPhysics)
						bSamePhysics = false;
					if (NodeWeight.m_fHierarchyGain != Weight.m_fHierarchyGain)
						bSameHierarchy = false;
					if (NodeWeight.m_fVelocityGain != Weight.m_fVelocityGain)
						bSameVelocity = false;
				}

				CString sText;
				if (bSameHierarchy == true)
				{
					sText.Format("%f", Weight.m_fHierarchyGain);
					m_spinHierarchy.SetPos(Weight.m_fHierarchyGain, true);
				}
				else
				{
					m_spinHierarchy.SetPos(0.0f, true);
					m_editHierarchy.SetWindowText("");
				}

				if (bSameVelocity == true)
				{
					sText.Format("%f", Weight.m_fVelocityGain);
					m_spinVelocity.SetPos(Weight.m_fVelocityGain, true);
				}
				else
				{
					m_spinVelocity.SetPos(0.0f, true);
					m_editVelocity.SetWindowText("");
				}

				if (bSamePhysics == true)
				{
					m_checkPhysics.ModifyStyle(BS_AUTO3STATE, BS_AUTOCHECKBOX, SWP_FRAMECHANGED);
					m_checkPhysics.SetCheck(Weight.m_bPhysics ? BST_CHECKED : BST_UNCHECKED);
				}
				else
				{
					m_checkPhysics.ModifyStyle(BS_AUTOCHECKBOX, BS_AUTO3STATE, SWP_FRAMECHANGED);
					m_checkPhysics.SetCheck(BST_INDETERMINATE);
				}

				EnableValueFields(true);
}

void CPhysicsWeightEditDlg::SaveValueFields(uint32 nFields)
{
	int iWeightSet = m_listSets.GetCurSel();
	int nSelected = m_listNodes.GetSelCount();
	if (iWeightSet >= 0 && nSelected > 0)
	{
		std::vector<uint32> Nodes;
		GetSelectedNodeList(Nodes);

		CModelPhysics& ModelPhysics = m_pModel->m_Physics;
#line 334
		LTASSERT(ModelPhysics.m_PhysicsWeightSets.size() > (uint32)iWeightSet, __FUNCTION__);
		if (ModelPhysics.m_PhysicsWeightSets.size() <= (uint32)iWeightSet)
			return;

			CPhysicsWeightSet* pWeightSet = ModelPhysics.m_PhysicsWeightSets[iWeightSet];
#line 339
			LTASSERT(pWeightSet, __FUNCTION__);
			if (!pWeightSet)
				return;

				CString sText;
				float fHierarchyGain;
				float fVelocityGain;

				m_editHierarchy.GetWindowText(sText);
				sscanf(sText, "%f", &fHierarchyGain);
				m_editVelocity.GetWindowText(sText);
				sscanf(sText, "%f", &fVelocityGain);
				bool bPhysics = m_checkPhysics.GetCheck() == BST_CHECKED;

				for (uint32 nNode = 0; nNode < Nodes.size(); nNode++)
				{
					if ((nFields & eFieldPhysics) && m_checkPhysics.GetCheck() != BST_INDETERMINATE)
					{
						if (pWeightSet->m_NodeWeights[Nodes[nNode]].m_bPhysics != bPhysics)
							((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
						pWeightSet->m_NodeWeights[Nodes[nNode]].m_bPhysics = bPhysics;
					}
					if (nFields & eFieldHierarchy)
					{
						if (pWeightSet->m_NodeWeights[Nodes[nNode]].m_fHierarchyGain != fHierarchyGain)
							((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
						pWeightSet->m_NodeWeights[Nodes[nNode]].m_fHierarchyGain = fHierarchyGain;
					}
					if (nFields & eFieldVelocity)
					{
						if (pWeightSet->m_NodeWeights[Nodes[nNode]].m_fVelocityGain != fVelocityGain)
							((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
						pWeightSet->m_NodeWeights[Nodes[nNode]].m_fVelocityGain = fVelocityGain;
					}
				}
	}
}

void CPhysicsWeightEditDlg::OnBnClickedPhysweightBtnNewSet()
{
	CStringDlg dlg;

	dlg.m_bAllowLetters = TRUE;
	dlg.m_bAllowNumbers = TRUE;
	dlg.m_bAllowOthers = TRUE;

	if (dlg.DoModal(IDS_NEWPHYSICSWEIGHTSET, IDS_ENTERPHYSICSWEIGHTSETNAME) == IDOK)
	{
		CModelPhysics& ModelPhysics = m_pModel->m_Physics;
		CPhysicsWeightSet* pNewSet = new CPhysicsWeightSet;
		if (!pNewSet)
			return;

			pNewSet->SetName(dlg.m_EnteredText);
			pNewSet->SetNumNodes(m_pModel->NumNodes());
			for (uint32 nNode = 0; nNode < m_pModel->NumNodes(); nNode++)
			{
				pNewSet->m_NodeWeights[nNode].m_bPhysics = false;
				pNewSet->m_NodeWeights[nNode].m_fVelocityGain = 1.0f;
				pNewSet->m_NodeWeights[nNode].m_fHierarchyGain = 0.0f;
			}

			ModelPhysics.m_PhysicsWeightSets.push_back(pNewSet);

			int nItem = m_listSets.AddString(dlg.m_EnteredText);
			if (m_listNodes.GetCount() <= 0)
				PopulateNodeList();
			m_listSets.SetCurSel(nItem);
			OnSelchangeSets();

			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsWeightEditDlg::OnBnClickedPhysweightBtnCopySet()
{
	int iWeightSet = m_listSets.GetCurSel();
	if (iWeightSet < 0)
		return;

	CModelPhysics& ModelPhysics = m_pModel->m_Physics;
	CPhysicsWeightSet* pWeightSet = ModelPhysics.m_PhysicsWeightSets[iWeightSet];
	if (!pWeightSet)
		return;

	CStringDlg dlg;

	dlg.m_bAllowLetters = TRUE;
	dlg.m_bAllowNumbers = TRUE;
	dlg.m_bAllowOthers = TRUE;

	if (dlg.DoModal(IDS_NEWPHYSICSWEIGHTSET, IDS_ENTERPHYSICSWEIGHTSETNAME) == IDOK)
	{
		CPhysicsWeightSet* pNewSet = new CPhysicsWeightSet;
		if (pNewSet)
		{
			pNewSet->SetName(dlg.m_EnteredText);
			pNewSet->SetNumNodes(m_pModel->NumNodes());
			for (uint32 nNode = 0; nNode < m_pModel->NumNodes(); nNode++)
			{
				pNewSet->m_NodeWeights[nNode].m_bPhysics = pWeightSet->m_NodeWeights[nNode].m_bPhysics;
				pNewSet->m_NodeWeights[nNode].m_fVelocityGain = pWeightSet->m_NodeWeights[nNode].m_fVelocityGain;
				pNewSet->m_NodeWeights[nNode].m_fHierarchyGain = pWeightSet->m_NodeWeights[nNode].m_fHierarchyGain;
			}

			ModelPhysics.m_PhysicsWeightSets.push_back(pNewSet);

			int nItem = m_listSets.AddString(dlg.m_EnteredText);
			if (m_listNodes.GetCount() <= 0)
				PopulateNodeList();
			m_listSets.SetCurSel(nItem);
			OnSelchangeSets();

			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
		}
	}
}

void CPhysicsWeightEditDlg::OnBnClickedPhysweightBtnDelSet()
{
	int iWeightSet = m_listSets.GetCurSel();
	if (iWeightSet >= 0)
	{
		CModelPhysics& ModelPhysics = m_pModel->m_Physics;
#line 477
		LTASSERT(ModelPhysics.m_PhysicsWeightSets.size() > (uint32)iWeightSet, __FUNCTION__);
		if (ModelPhysics.m_PhysicsWeightSets.size() > (uint32)iWeightSet)
		{
			CPhysicsWeightSet* pWeightSet = ModelPhysics.m_PhysicsWeightSets[iWeightSet];
			ModelPhysics.m_PhysicsWeightSets.erase(ModelPhysics.m_PhysicsWeightSets.begin() + iWeightSet);
			m_listSets.DeleteString(iWeightSet);
			delete pWeightSet;

			if (m_listSets.GetCount() == 0)
			{
				EnableValueFields(false);
			}
			else
			{
				if (m_listSets.GetCount() <= iWeightSet)
					m_listSets.SetCurSel(iWeightSet - 1);
				else
					m_listSets.SetCurSel(iWeightSet);
				UpdateValueFields();
			}

			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
		}
	}
}

void CPhysicsWeightEditDlg::OnBnClickedShapesOnly()
{
	PopulateNodeList();
}

void CPhysicsWeightEditDlg::OnBnClickedPhysics()
{
	m_checkPhysics.ModifyStyle(BS_AUTO3STATE, BS_AUTOCHECKBOX, SWP_FRAMECHANGED);
	SaveValueFields(eFieldPhysics);
}

void CPhysicsWeightEditDlg::OnSelchangeSets()
{
	BOOL bEnable = m_listSets.GetCurSel() != LB_ERR;
	m_btnDelSet.EnableWindow(bEnable);
	m_btnCopySet.EnableWindow(bEnable);
	UpdateValueFields();
}

void CPhysicsWeightEditDlg::OnSelchangeNodes()
{
	UpdateValueFields();
}

void CPhysicsWeightEditDlg::OnChangeEdit(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	if (pEdit)
	{
		CString sText;
		float fValue;

		pEdit->GetWindowText(sText);
		sscanf(sText, "%f", &fValue);

		switch (nID)
		{
		case IDC_PHYSWEIGHT_EDIT_HIERARCHY:
			SaveValueFields(eFieldHierarchy);
			m_spinHierarchy.SetPos32((int)(fValue * SPIN_RANGE));
			break;
		case IDC_PHYSWEIGHT_EDIT_VELOCITY:
			SaveValueFields(eFieldVelocity);
			m_spinVelocity.SetPos32((int)(fValue * SPIN_RANGE));
			break;
		}
	}
}

// writes the value back in the form of the spin button
void CPhysicsWeightEditDlg::OnKillfocusEdit(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	if (pEdit)
	{
		CString sText;
		float fValue;

		pEdit->GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, min(1.0f, fValue));

		sText.Format("%f", fValue);
		pEdit->SetWindowText(sText);

		// the spin button follows its edit control
		CWnd* pNext = pEdit->GetNextWindow();
		if (pNext)
		{
			char szClass[256];
			GetClassName(pNext->GetSafeHwnd(), szClass, sizeof(szClass));
			szClass[sizeof(szClass) - 1] = '\0';

			if (LTStrICmp(szClass, UPDOWN_CLASS) == 0)
				((CFloatSpinCtrl*)pNext)->SetPos(fValue, true);
		}
	}
}

void CPhysicsWeightEditDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	if (nSBCode != SB_ENDSCROLL)
	{
		int nID = pScrollBar->GetDlgCtrlID();
		if (nID >= IDC_PHYSWEIGHT_SPIN_VELOCITY && nID <= IDC_PHYSWEIGHT_SPIN_HIERARCHY)
		{
			CString sText;
			CSpinButtonCtrl* pSpin = (CSpinButtonCtrl*)pScrollBar;
			nPos = pSpin->GetPos32();
			sText.Format("%f", nPos * (1.0f / SPIN_RANGE));
			pSpin->GetBuddy()->SetWindowText(sText);
		}
	}

	CTabbedDialog::OnVScroll(nSBCode, nPos, pScrollBar);
}
