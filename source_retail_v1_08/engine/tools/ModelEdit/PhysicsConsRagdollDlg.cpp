// PhysicsConsRagdollDlg.cpp: the values of a ragdoll constraint
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsConsRagdollDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsConsRagdollDlg, CDialog)

BEGIN_MESSAGE_MAP(CPhysicsConsRagdollDlg, CDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_EN_CHANGE(IDC_EDIT_RAGDOLL_TWISTMIN, OnChangeTwistMin)
	ON_EN_CHANGE(IDC_EDIT_RAGDOLL_TWISTMAX, OnChangeTwistMax)
	ON_EN_CHANGE(IDC_EDIT_RAGDOLL_POSANGLE, OnChangePosAngle)
	ON_EN_CHANGE(IDC_EDIT_RAGDOLL_NEGANGLE, OnChangeNegAngle)
	ON_EN_CHANGE(IDC_EDIT_RAGDOLL_CONEMIN, OnChangeConeMin)
	ON_EN_CHANGE(IDC_EDIT_RAGDOLL_CONEMAX, OnChangeConeMax)
	ON_EN_CHANGE(IDC_EDIT_RAGDOLL_FRICTION, OnChangeFriction)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_RAGDOLL_TWISTMIN, IDC_EDIT_RAGDOLL_CONEMAX, OnKillfocusEdit)
END_MESSAGE_MAP()

CPhysicsConsRagdollDlg::CPhysicsConsRagdollDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPhysicsConsRagdollDlg::IDD, pParent)
{
	m_pConstraint = NULL;
	m_nUpdating = 0;
}

CPhysicsConsRagdollDlg::~CPhysicsConsRagdollDlg()
{
}

void CPhysicsConsRagdollDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_RAGDOLL_TWISTMIN, m_editTwistMin);
	DDX_Control(pDX, IDC_SPIN_RAGDOLL_TWISTMIN, m_spinTwistMin);
	DDX_Control(pDX, IDC_EDIT_RAGDOLL_TWISTMAX, m_editTwistMax);
	DDX_Control(pDX, IDC_SPIN_RAGDOLL_TWISTMAX, m_spinTwistMax);
	DDX_Control(pDX, IDC_EDIT_RAGDOLL_POSANGLE, m_editPosAngle);
	DDX_Control(pDX, IDC_SPIN_RAGDOLL_POSANGLE, m_spinPosAngle);
	DDX_Control(pDX, IDC_EDIT_RAGDOLL_NEGANGLE, m_editNegAngle);
	DDX_Control(pDX, IDC_SPIN_RAGDOLL_NEGANGLE, m_spinNegAngle);
	DDX_Control(pDX, IDC_EDIT_RAGDOLL_CONEMIN, m_editConeMin);
	DDX_Control(pDX, IDC_SPIN_RAGDOLL_CONEMIN, m_spinConeMin);
	DDX_Control(pDX, IDC_EDIT_RAGDOLL_CONEMAX, m_editConeMax);
	DDX_Control(pDX, IDC_SPIN_RAGDOLL_CONEMAX, m_spinConeMax);
	DDX_Control(pDX, IDC_EDIT_RAGDOLL_FRICTION, m_editFriction);
	DDX_Control(pDX, IDC_SPIN_RAGDOLL_FRICTION, m_spinFriction);
}

BOOL CPhysicsConsRagdollDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_spinTwistMin.SetRange(0.0f, 180.0f);
	m_spinTwistMax.SetRange(0.0f, 180.0f);
	m_spinPosAngle.SetRange(0.0f, 90.0f);
	m_spinNegAngle.SetRange(0.0f, 90.0f);
	m_spinConeMin.SetRange(0.0f, 180.0f);
	m_spinConeMax.SetRange(0.0f, 180.0f);
	m_spinFriction.SetRange(0.0f, 100000.0f);

	UDACCEL aFrictionAccel[] = { { 1, 10 }, { 2, 100 }, { 3, 1000 } };
	m_spinFriction.SetAccel(3, aFrictionAccel);

	UDACCEL aAngleAccel[] = { { 1, 10000 }, { 2, 100000 } };
	m_spinTwistMin.SetAccel(2, aAngleAccel);
	m_spinTwistMax.SetAccel(2, aAngleAccel);
	m_spinPosAngle.SetAccel(2, aAngleAccel);
	m_spinNegAngle.SetAccel(2, aAngleAccel);
	m_spinConeMin.SetAccel(2, aAngleAccel);
	m_spinConeMax.SetAccel(2, aAngleAccel);

	return TRUE;
}

LRESULT CPhysicsConsRagdollDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pConstraint = (CPhysicsRagdoll*)wParam;

#line 105
	LTASSERT(m_pConstraint, __FUNCTION__);
	if (m_pConstraint)
	{
#line 109
		LTASSERT(m_pConstraint->GetType() == CModelConstraint::eConstraint_Ragdoll, __FUNCTION__);
		if (m_pConstraint->GetType() != CModelConstraint::eConstraint_Ragdoll)
		{
			m_pConstraint = NULL;
		}
		else
		{
			m_nUpdating++;
			m_spinTwistMin.SetPos(m_pConstraint->m_fTwistMin, true);
			m_spinTwistMax.SetPos(m_pConstraint->m_fTwistMax, true);
			m_spinPosAngle.SetPos(m_pConstraint->m_fPosAngle, true);
			m_spinNegAngle.SetPos(m_pConstraint->m_fNegAngle, true);
			m_spinConeMin.SetPos(m_pConstraint->m_fConeMin, true);
			m_spinConeMax.SetPos(m_pConstraint->m_fConeMax, true);
			m_spinFriction.SetPos(m_pConstraint->m_fFriction, true);
			m_nUpdating--;
		}
	}

	return 0;
}

void CPhysicsConsRagdollDlg::OnChangeTwistMin()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editTwistMin.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(180.0, fValue));

		m_pConstraint->m_fTwistMin = (float)fValue;
		m_spinTwistMin.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsRagdollDlg::OnChangeTwistMax()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editTwistMax.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(180.0, fValue));

		m_pConstraint->m_fTwistMax = (float)fValue;
		m_spinTwistMax.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsRagdollDlg::OnChangePosAngle()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editPosAngle.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(180.0, fValue));

		m_pConstraint->m_fPosAngle = (float)fValue;
		m_spinPosAngle.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsRagdollDlg::OnChangeNegAngle()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editNegAngle.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(180.0, fValue));

		m_pConstraint->m_fNegAngle = (float)fValue;
		m_spinNegAngle.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsRagdollDlg::OnChangeConeMin()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editConeMin.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(180.0, fValue));

		m_pConstraint->m_fConeMin = (float)fValue;
		m_spinConeMin.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsRagdollDlg::OnChangeConeMax()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editConeMax.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(180.0, fValue));

		m_pConstraint->m_fConeMax = (float)fValue;
		m_spinConeMax.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsRagdollDlg::OnChangeFriction()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editFriction.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		m_pConstraint->m_fFriction = (float)fValue;
		m_spinFriction.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

// writes the value back in the form of the spin button
void CPhysicsConsRagdollDlg::OnKillfocusEdit(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	if (pEdit)
	{
		CString sText;
		double fValue;

		pEdit->GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		sText.Format("%lf", fValue);
		pEdit->SetWindowText(sText);

		// the spin button follows its edit control
		CWnd* pNext = pEdit->GetNextWindow();
		if (pNext)
		{
			char szClass[256];
			GetClassName(pNext->GetSafeHwnd(), szClass, sizeof(szClass));
			szClass[sizeof(szClass) - 1] = '\0';

			if (LTStrICmp(szClass, UPDOWN_CLASS) == 0)
				((CFloatSpinCtrl*)pNext)->SetPos((float)fValue, true);
		}
	}
}
