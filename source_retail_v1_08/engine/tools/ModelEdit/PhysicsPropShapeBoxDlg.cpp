// PhysicsPropShapeBoxDlg.cpp: the physics properties of a box
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsBaseDlg.h"
#include "PhysicsPropShapeBoxDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsPropShapeBoxDlg, CTabbedDialog)

BEGIN_MESSAGE_MAP(CPhysicsPropShapeBoxDlg, CTabbedDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_PHYSBOX_X, IDC_EDIT_PHYSBOX_DENSITY, OnKillfocusEdit)
	ON_EN_KILLFOCUS(IDC_EDIT_PHYSBOX_MASS, OnKillfocusMass)
	ON_EN_CHANGE(IDC_EDIT_PHYSBOX_MASS, OnChangeMass)
	ON_EN_CHANGE(IDC_EDIT_PHYSBOX_DENSITY, OnChangeDensity)
	ON_EN_CHANGE(IDC_EDIT_PHYSBOX_X, OnChangeX)
	ON_EN_CHANGE(IDC_EDIT_PHYSBOX_Y, OnChangeY)
	ON_EN_CHANGE(IDC_EDIT_PHYSBOX_Z, OnChangeZ)
	ON_BN_CLICKED(IDC_PHYSSHAPE_FIT, OnFitMass)
END_MESSAGE_MAP()

CPhysicsPropShapeBoxDlg::CPhysicsPropShapeBoxDlg(CWnd* pParent /*=NULL*/)
	: CTabbedDialog(CPhysicsPropShapeBoxDlg::IDD, pParent)
{
	m_pShape = NULL;
	m_nUpdating = 0;
}

CPhysicsPropShapeBoxDlg::~CPhysicsPropShapeBoxDlg()
{
}

void CPhysicsPropShapeBoxDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EDIT_PHYSBOX_MASS, m_editMass);
	DDX_Control(pDX, IDC_EDIT_PHYSBOX_WEIGHT, m_editWeight);
	DDX_Control(pDX, IDC_EDIT_PHYSBOX_DENSITY, m_editDensity);
	DDX_Control(pDX, IDC_EDIT_PHYSBOX_X, m_editX);
	DDX_Control(pDX, IDC_EDIT_PHYSBOX_Y, m_editY);
	DDX_Control(pDX, IDC_EDIT_PHYSBOX_Z, m_editZ);
	DDX_Control(pDX, IDC_SPIN_PHYSBOX_MASS, m_spinMass);
	DDX_Control(pDX, IDC_SPIN_PHYSBOX_DENSITY, m_spinDensity);
	DDX_Control(pDX, IDC_SPIN_PHYSBOX_X, m_spinX);
	DDX_Control(pDX, IDC_SPIN_PHYSBOX_Y, m_spinY);
	DDX_Control(pDX, IDC_SPIN_PHYSBOX_Z, m_spinZ);
	CTabbedDialog::DoDataExchange(pDX);
}

BOOL CPhysicsPropShapeBoxDlg::OnInitDialog()
{
	CTabbedDialog::OnInitDialog();

	m_spinX.SetRange(0.0f, 100000.0f);
	m_spinY.SetRange(0.0f, 100000.0f);
	m_spinZ.SetRange(0.0f, 100000.0f);
	m_spinMass.SetRange(0.0f, 100.0f);
	m_spinDensity.SetRange(0.0f, 100000.0f);

	UDACCEL aMassAccel[] = { { 1, 10000 }, { 2, 100000 } };
	m_spinMass.SetAccel(2, aMassAccel);

	UDACCEL aDensityAccel[] = { { 1, 10 }, { 2, 100 }, { 3, 1000 } };
	m_spinDensity.SetAccel(3, aDensityAccel);

	UDACCEL aSizeAccel[] = { { 1, 1 }, { 2, 10 }, { 3, 100 }, { 4, 1000 } };
	m_spinX.SetAccel(4, aSizeAccel);
	m_spinY.SetAccel(4, aSizeAccel);
	m_spinZ.SetAccel(4, aSizeAccel);

	return TRUE;
}

void CPhysicsPropShapeBoxDlg::UpdateWeight(float fMassPercent)
{
	CWnd* pParent = GetParent();
	if (pParent)
	{
		CPhysicsBaseDlg* pBaseDlg = (CPhysicsBaseDlg*)pParent->GetParent();
		if (pBaseDlg)
		{
			Model* pModel = pBaseDlg->GetModel();
			if (pModel)
			{
				fMassPercent *= pModel->m_Physics.m_fWeight;

				CString sText;
				sText.Format("%f", fMassPercent);
				m_editWeight.SetWindowText(sText);
			}
		}
	}
}

// the percent is shown between 0 and 100
void CPhysicsPropShapeBoxDlg::OnKillfocusMass()
{
	CString sText;
	float fValue;

	m_editMass.GetWindowText(sText);
	sscanf(sText, "%f", &fValue);
	fValue = max(0.0f, min(100.0f, fValue));

	sText.Format("%f", fValue);
	m_editMass.SetWindowText(sText);
	m_spinMass.SetPos(fValue, true);
}

void CPhysicsPropShapeBoxDlg::OnChangeMass()
{
	if (m_pShape)
	{
		CString sText;
		float fValue;

		m_editMass.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue *= 0.01f;
		fValue = max(0.0f, min(1.0f, fValue));

		m_pShape->m_fMassPercent = fValue;
		m_spinMass.SetPos(fValue * 100.0f, false);

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();

		UpdateWeight(fValue);
	}
}

void CPhysicsPropShapeBoxDlg::OnChangeX()
{
	if (m_pShape)
	{
		CString sText;
		float fValue;

		m_editX.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_pShape->m_vHalfDims.x = fValue;
		m_spinX.SetPos(fValue, false);

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropShapeBoxDlg::OnChangeY()
{
	if (m_pShape)
	{
		CString sText;
		float fValue;

		m_editY.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_pShape->m_vHalfDims.y = fValue;
		m_spinY.SetPos(fValue, false);

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropShapeBoxDlg::OnChangeZ()
{
	if (m_pShape)
	{
		CString sText;
		float fValue;

		m_editZ.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_pShape->m_vHalfDims.z = fValue;
		m_spinZ.SetPos(fValue, false);

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropShapeBoxDlg::OnChangeDensity()
{
	if (m_pShape)
	{
		CString sText;
		float fValue;

		m_editDensity.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_pShape->m_fDensityScale = fValue;
		m_spinDensity.SetPos(fValue, false);

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

// writes the value back in the form of the spin button
void CPhysicsPropShapeBoxDlg::OnKillfocusEdit(UINT nID)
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

LRESULT CPhysicsPropShapeBoxDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pShape = (CPhysicsBox*)wParam;

#line 98
	LTASSERT(m_pShape, __FUNCTION__);
	if (m_pShape)
	{
#line 102
		LTASSERT(m_pShape->GetType() == CModelPhysicsShape::eShape_Box, __FUNCTION__);
		if (m_pShape->GetType() != CModelPhysicsShape::eShape_Box)
		{
			m_pShape = NULL;
		}
		else
		{
			BeginUpdate();
			m_spinMass.SetPos(m_pShape->m_fMassPercent * 100.0f, true);
			m_spinDensity.SetPos(m_pShape->m_fDensityScale, true);
			m_spinX.SetPos(m_pShape->m_vHalfDims.x, true);
			m_spinY.SetPos(m_pShape->m_vHalfDims.y, true);
			m_spinZ.SetPos(m_pShape->m_vHalfDims.z, true);
			UpdateWeight(m_pShape->m_fMassPercent);
			EndUpdate();
		}
	}

	return 0;
}

// scales the mass percents of the other shapes, the sum with this one is 1 then
void CPhysicsPropShapeBoxDlg::OnFitMass()
{
	if (!m_pShape)
		return;

	CWnd* pParent = GetParent();
	if (!pParent)
		return;

	CPhysicsBaseDlg* pBaseDlg = (CPhysicsBaseDlg*)pParent->GetParent();
	if (!pBaseDlg)
		return;

	Model* pModel = pBaseDlg->GetModel();
	if (!pModel)
		return;

	float fTotal = 0.0f;
	for (uint32 nNode = 0; nNode < pModel->NumNodes(); nNode++)
	{
		ModelNode* pNode = pModel->GetNode(nNode);
		for (uint32 nShape = 0; nShape < pNode->m_Physics.m_Shapes.size(); nShape++)
			fTotal += pNode->m_Physics.m_Shapes[nShape]->m_fMassPercent;
	}

	float fScale = (fTotal - m_pShape->m_fMassPercent) / (1.0f - m_pShape->m_fMassPercent);
	if (fScale <= 0.00001f)
		return;

	for (uint32 nNode = 0; nNode < pModel->NumNodes(); nNode++)
	{
		ModelNode* pNode = pModel->GetNode(nNode);
		for (uint32 nShape = 0; nShape < pNode->m_Physics.m_Shapes.size(); nShape++)
		{
			if (m_pShape != pNode->m_Physics.m_Shapes[nShape])
				pNode->m_Physics.m_Shapes[nShape]->m_fMassPercent /= fScale;
		}
	}
}
