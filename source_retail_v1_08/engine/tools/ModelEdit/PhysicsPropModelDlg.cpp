// PhysicsPropModelDlg.cpp: the physics properties of the model
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsPropModelDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsPropModelDlg, CTabbedDialog)

BEGIN_MESSAGE_MAP(CPhysicsPropModelDlg, CTabbedDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_EN_CHANGE(IDC_EDIT_PHYSMODEL_RADIUS, OnChangeRadius)
	ON_EN_CHANGE(IDC_EDIT_PHYSMODEL_WEIGHT, OnChangeWeight)
	ON_EN_CHANGE(IDC_EDIT_PHYSMODEL_DENSITY, OnChangeDensity)
	ON_CBN_SELCHANGE(IDC_COMBO_PHYSMODEL_NODE, OnSelchangeNode)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_PHYSMODEL_RADIUS, IDC_EDIT_PHYSMODEL_DENSITY, OnKillfocusEdit)
	ON_BN_CLICKED(IDC_PHYSMODEL_NORMALIZE, OnNormalize)
END_MESSAGE_MAP()

CPhysicsPropModelDlg::CPhysicsPropModelDlg(CWnd* pParent /*=NULL*/)
	: CTabbedDialog(CPhysicsPropModelDlg::IDD, pParent)
{
	m_pModel = NULL;
	m_nUpdating = 0;
}

CPhysicsPropModelDlg::~CPhysicsPropModelDlg()
{
}

void CPhysicsPropModelDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_COMBO_PHYSMODEL_NODE, m_comboNode);
	DDX_Control(pDX, IDC_EDIT_PHYSMODEL_RADIUS, m_editRadius);
	DDX_Control(pDX, IDC_EDIT_PHYSMODEL_WEIGHT, m_editWeight);
	DDX_Control(pDX, IDC_EDIT_PHYSMODEL_DENSITY, m_editDensity);
	DDX_Control(pDX, IDC_SPIN_PHYSMODEL_RADIUS, m_spinRadius);
	DDX_Control(pDX, IDC_SPIN_PHYSMODEL_WEIGHT, m_spinWeight);
	DDX_Control(pDX, IDC_SPIN_PHYSMODEL_DENSITY, m_spinDensity);
	CTabbedDialog::DoDataExchange(pDX);
}

BOOL CPhysicsPropModelDlg::OnInitDialog()
{
	CTabbedDialog::OnInitDialog();

	m_spinRadius.SetRange(0.0f, 100000.0f);
	m_spinWeight.SetRange(0.0f, 100000.0f);
	m_spinDensity.SetRange(0.0f, 100000.0f);

	UDACCEL aModelAccel[] = { { 1, 100 }, { 2, 1000 }, { 3, 10000 } };
	m_spinRadius.SetAccel(3, aModelAccel);
	m_spinWeight.SetAccel(3, aModelAccel);

	UDACCEL aDensityAccel[] = { { 1, 10 }, { 2, 100 }, { 3, 1000 } };
	m_spinDensity.SetAccel(3, aDensityAccel);

	return TRUE;
}

LRESULT CPhysicsPropModelDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pModel = (Model*)wParam;

#line 85
	LTASSERT(m_pModel, __FUNCTION__);
	if (m_pModel)
	{
		if (lParam)
		{
			BeginUpdate();
			m_spinRadius.SetPos(m_pModel->m_Physics.m_fVisibilityRadius, true);
			m_spinWeight.SetPos(m_pModel->m_Physics.m_fWeight, true);
			m_spinDensity.SetPos(m_pModel->m_Physics.m_fDensity, true);
			m_comboNode.SetCurSel(m_comboNode.FindStringExact(-1, m_pModel->m_Physics.m_sVisibilityNode.c_str()));
			EndUpdate();
		}
		else
		{
			PopulateList();
		}
	}

	return 0;
}

bool CPhysicsPropModelDlg::PopulateList()
{
#line 116
	LTASSERT(m_pModel, __FUNCTION__);
	if (!m_pModel)
		return false;

	m_comboNode.ResetContent();
	for (uint32 nNode = 0; nNode < m_pModel->NumNodes(); nNode++)
	{
		ModelNode* pNode = m_pModel->GetNode(nNode);
		int nItem = m_comboNode.AddString(pNode->GetName());
		m_comboNode.SetItemDataPtr(nItem, pNode);
	}

	return true;
}

void CPhysicsPropModelDlg::OnChangeRadius()
{
	if (m_pModel)
	{
		CString sText;
		float fValue;

		m_editRadius.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_spinRadius.SetPos(fValue, false);
		m_pModel->m_Physics.m_fVisibilityRadius = fValue;

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropModelDlg::OnChangeWeight()
{
	if (m_pModel)
	{
		CString sText;
		float fValue;

		m_editWeight.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_spinWeight.SetPos(fValue, false);
		m_pModel->m_Physics.m_fWeight = fValue;

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropModelDlg::OnChangeDensity()
{
	if (m_pModel)
	{
		CString sText;
		float fValue;

		m_editDensity.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_spinDensity.SetPos(fValue, false);
		m_pModel->m_Physics.m_fDensity = fValue;

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

// writes the value back in the form of the spin button
void CPhysicsPropModelDlg::OnKillfocusEdit(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	if (pEdit)
	{
		CString sText;
		float fValue;

		pEdit->GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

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

void CPhysicsPropModelDlg::OnSelchangeNode()
{
	if (m_pModel)
	{
		ModelNode* pNode = (ModelNode*)m_comboNode.GetItemData(m_comboNode.GetCurSel());
		if (pNode)
		{
			m_pModel->m_Physics.m_sVisibilityNode = pNode->GetName();

			if (CanUpdate())
				((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
		}
	}
}

// scales the mass percents of all shapes, their sum is 1 then
void CPhysicsPropModelDlg::OnNormalize()
{
	if (!m_pModel)
		return;

	float fTotal = 0.0f;
	for (uint32 nNode = 0; nNode < m_pModel->NumNodes(); nNode++)
	{
		ModelNode* pNode = m_pModel->GetNode(nNode);
		for (uint32 nShape = 0; nShape < pNode->m_Physics.m_Shapes.size(); nShape++)
			fTotal += pNode->m_Physics.m_Shapes[nShape]->m_fMassPercent;
	}

	if (fTotal <= 0.00001f)
		return;

	for (uint32 nNode = 0; nNode < m_pModel->NumNodes(); nNode++)
	{
		ModelNode* pNode = m_pModel->GetNode(nNode);
		for (uint32 nShape = 0; nShape < pNode->m_Physics.m_Shapes.size(); nShape++)
			pNode->m_Physics.m_Shapes[nShape]->m_fMassPercent *= 1.0f / fTotal;
	}
}
