// PhysicsPropShapeCapsuleDlg.cpp: the physics properties of a capsule
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsBaseDlg.h"
#include "PhysicsPropShapeCapsuleDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsPropShapeCapsuleDlg, CTabbedDialog)

BEGIN_MESSAGE_MAP(CPhysicsPropShapeCapsuleDlg, CTabbedDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_PHYSCAPSULE_LENGTH, IDC_EDIT_PHYSCAPSULE_DENSITY, OnKillfocusEdit)
	ON_EN_KILLFOCUS(IDC_EDIT_PHYSCAPSULE_MASS, OnKillfocusMass)
	ON_EN_CHANGE(IDC_EDIT_PHYSCAPSULE_LENGTH, OnChangeLength)
	ON_EN_CHANGE(IDC_EDIT_PHYSCAPSULE_RADIUS, OnChangeRadius)
	ON_EN_CHANGE(IDC_EDIT_PHYSCAPSULE_MASS, OnChangeMass)
	ON_EN_CHANGE(IDC_EDIT_PHYSCAPSULE_DENSITY, OnChangeDensity)
	ON_BN_CLICKED(IDC_PHYSSHAPE_FIT, OnFitMass)
END_MESSAGE_MAP()

CPhysicsPropShapeCapsuleDlg::CPhysicsPropShapeCapsuleDlg(CWnd* pParent /*=NULL*/)
	: CTabbedDialog(CPhysicsPropShapeCapsuleDlg::IDD, pParent)
{
	m_pShape = NULL;
	m_nUpdating = 0;
}

CPhysicsPropShapeCapsuleDlg::~CPhysicsPropShapeCapsuleDlg()
{
}

void CPhysicsPropShapeCapsuleDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EDIT_PHYSCAPSULE_MASS, m_editMass);
	DDX_Control(pDX, IDC_EDIT_PHYSCAPSULE_WEIGHT, m_editWeight);
	DDX_Control(pDX, IDC_EDIT_PHYSCAPSULE_DENSITY, m_editDensity);
	DDX_Control(pDX, IDC_EDIT_PHYSCAPSULE_LENGTH, m_editLength);
	DDX_Control(pDX, IDC_EDIT_PHYSCAPSULE_RADIUS, m_editRadius);
	DDX_Control(pDX, IDC_SPIN_PHYSCAPSULE_MASS, m_spinMass);
	DDX_Control(pDX, IDC_SPIN_PHYSCAPSULE_DENSITY, m_spinDensity);
	DDX_Control(pDX, IDC_SPIN_PHYSCAPSULE_RADIUS, m_spinRadius);
	DDX_Control(pDX, IDC_SPIN_PHYSCAPSULE_LENGTH, m_spinLength);
	CTabbedDialog::DoDataExchange(pDX);
}

BOOL CPhysicsPropShapeCapsuleDlg::OnInitDialog()
{
	CTabbedDialog::OnInitDialog();

	m_spinRadius.SetRange(0.0f, 100000.0f);
	m_spinLength.SetRange(0.0f, 100000.0f);
	m_spinDensity.SetRange(0.0f, 100000.0f);
	m_spinMass.SetRange(0.0f, 100.0f);

	UDACCEL aMassAccel[] = { { 1, 10000 }, { 2, 100000 } };
	m_spinMass.SetAccel(2, aMassAccel);

	UDACCEL aDensityAccel[] = { { 1, 10 }, { 2, 100 }, { 3, 1000 } };
	m_spinDensity.SetAccel(3, aDensityAccel);

	UDACCEL aSizeAccel[] = { { 1, 1 }, { 2, 10 }, { 3, 100 }, { 4, 1000 } };
	m_spinRadius.SetAccel(4, aSizeAccel);
	m_spinLength.SetAccel(4, aSizeAccel);

	return TRUE;
}

void CPhysicsPropShapeCapsuleDlg::UpdateWeight(float fMassPercent)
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
void CPhysicsPropShapeCapsuleDlg::OnKillfocusMass()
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

void CPhysicsPropShapeCapsuleDlg::OnChangeMass()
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

void CPhysicsPropShapeCapsuleDlg::OnChangeRadius()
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

void CPhysicsPropShapeCapsuleDlg::OnChangeLength()
{
	if (m_pShape)
	{
		CString sText;
		float fValue;

		m_editLength.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = max(0.0f, fValue);

		m_pShape->m_fLength = fValue;
		m_spinLength.SetPos(fValue, false);

		if (CanUpdate())
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropShapeCapsuleDlg::OnChangeDensity()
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
void CPhysicsPropShapeCapsuleDlg::OnKillfocusEdit(UINT nID)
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

LRESULT CPhysicsPropShapeCapsuleDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pShape = (CPhysicsCapsule*)wParam;

#line 93
	LTASSERT(m_pShape, __FUNCTION__);
	if (m_pShape)
	{
#line 97
		LTASSERT(m_pShape->GetType() == CModelPhysicsShape::eShape_Capsule, __FUNCTION__);
		if (m_pShape->GetType() != CModelPhysicsShape::eShape_Capsule)
		{
			m_pShape = NULL;
		}
		else
		{
			BeginUpdate();
			m_spinMass.SetPos(m_pShape->m_fMassPercent * 100.0f, true);
			m_spinDensity.SetPos(m_pShape->m_fDensityScale, true);
			m_spinLength.SetPos(m_pShape->m_fLength, true);
			m_spinRadius.SetPos(m_pShape->m_fRadius, true);
			EndUpdate();
			UpdateWeight(m_pShape->m_fMassPercent);
		}
	}

	return 0;
}

// scales the mass percents of the other shapes, the sum with this one is 1 then
void CPhysicsPropShapeCapsuleDlg::OnFitMass()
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
