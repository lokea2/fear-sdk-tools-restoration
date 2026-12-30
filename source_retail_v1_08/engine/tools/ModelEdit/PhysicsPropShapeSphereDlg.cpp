// PhysicsPropShapeSphereDlg.cpp: the physics properties of a sphere
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsBaseDlg.h"
#include "PhysicsPropShapeSphereDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsPropShapeSphereDlg, CTabbedDialog)

BEGIN_MESSAGE_MAP(CPhysicsPropShapeSphereDlg, CTabbedDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_PHYSSPHERE_RADIUS, IDC_EDIT_PHYSSPHERE_DENSITY, OnKillfocusEdit)
	ON_EN_KILLFOCUS(IDC_EDIT_PHYSSPHERE_MASS, OnKillfocusMass)
	ON_EN_CHANGE(IDC_EDIT_PHYSSPHERE_RADIUS, OnChangeRadius)
	ON_EN_CHANGE(IDC_EDIT_PHYSSPHERE_MASS, OnChangeMass)
	ON_EN_CHANGE(IDC_EDIT_PHYSSPHERE_DENSITY, OnChangeDensity)
	ON_BN_CLICKED(IDC_PHYSSHAPE_FIT, OnFitMass)
END_MESSAGE_MAP()

CPhysicsPropShapeSphereDlg::CPhysicsPropShapeSphereDlg(CWnd* pParent /*=NULL*/)
	: CTabbedDialog(CPhysicsPropShapeSphereDlg::IDD, pParent)
{
	m_pShape = NULL;
	m_nUpdating = 0;
}

CPhysicsPropShapeSphereDlg::~CPhysicsPropShapeSphereDlg()
{
}

void CPhysicsPropShapeSphereDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EDIT_PHYSSPHERE_MASS, m_editMass);
	DDX_Control(pDX, IDC_EDIT_PHYSSPHERE_WEIGHT, m_editWeight);
	DDX_Control(pDX, IDC_EDIT_PHYSSPHERE_DENSITY, m_editDensity);
	DDX_Control(pDX, IDC_EDIT_PHYSSPHERE_RADIUS, m_editRadius);
	DDX_Control(pDX, IDC_SPIN_PHYSSPHERE_MASS, m_spinMass);
	DDX_Control(pDX, IDC_SPIN_PHYSSPHERE_DENSITY, m_spinDensity);
	DDX_Control(pDX, IDC_SPIN_PHYSSPHERE_RADIUS, m_spinRadius);
	CTabbedDialog::DoDataExchange(pDX);
}

BOOL CPhysicsPropShapeSphereDlg::OnInitDialog()
{
	CTabbedDialog::OnInitDialog();

	m_spinRadius.SetRange(0.0f, 100000.0f);
	m_spinDensity.SetRange(0.0f, 100000.0f);
	m_spinMass.SetRange(0.0f, 100.0f);

	UDACCEL aMassAccel[] = { { 1, 10000 }, { 2, 100000 } };
	m_spinMass.SetAccel(2, aMassAccel);

	UDACCEL aDensityAccel[] = { { 1, 10 }, { 2, 100 }, { 3, 1000 } };
	m_spinDensity.SetAccel(3, aDensityAccel);

	UDACCEL aSizeAccel[] = { { 1, 1 }, { 2, 10 }, { 3, 100 }, { 4, 1000 } };
	m_spinRadius.SetAccel(4, aSizeAccel);

	return TRUE;
}

void CPhysicsPropShapeSphereDlg::UpdateWeight(float fMassPercent)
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
void CPhysicsPropShapeSphereDlg::OnKillfocusMass()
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

void CPhysicsPropShapeSphereDlg::OnChangeMass()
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

void CPhysicsPropShapeSphereDlg::OnChangeRadius()
{
	if (m_pShape)
	{
		CString sText;
		float fValue;

		m_editRadius.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_pShape->m_fRadius = fValue;
		m_spinRadius.SetPos(fValue, false);

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropShapeSphereDlg::OnChangeDensity()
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
void CPhysicsPropShapeSphereDlg::OnKillfocusEdit(UINT nID)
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

LRESULT CPhysicsPropShapeSphereDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pShape = (CPhysicsSphere*)wParam;

#line 88
	LTASSERT(m_pShape, __FUNCTION__);
	if (m_pShape)
	{
#line 92
		LTASSERT(m_pShape->GetType() == CModelPhysicsShape::eShape_Sphere, __FUNCTION__);
		if (m_pShape->GetType() != CModelPhysicsShape::eShape_Sphere)
		{
			m_pShape = NULL;
		}
		else
		{
			BeginUpdate();
			m_spinMass.SetPos(m_pShape->m_fMassPercent * 100.0f, true);
			m_spinDensity.SetPos(m_pShape->m_fDensityScale, true);
			m_spinRadius.SetPos(m_pShape->m_fRadius, true);
			EndUpdate();
			UpdateWeight(m_pShape->m_fMassPercent);
		}
	}

	return 0;
}

// scales the mass percents of the other shapes, the sum with this one is 1 then
void CPhysicsPropShapeSphereDlg::OnFitMass()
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
