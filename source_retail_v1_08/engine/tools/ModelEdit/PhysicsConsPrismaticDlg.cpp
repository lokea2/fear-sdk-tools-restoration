// PhysicsConsPrismaticDlg.cpp: the values of a prismatic constraint
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsConsPrismaticDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsConsPrismaticDlg, CDialog)

BEGIN_MESSAGE_MAP(CPhysicsConsPrismaticDlg, CDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_EN_CHANGE(IDC_EDIT_PRISMATIC_MOVEMENTMIN, OnChangeMovementMin)
	ON_EN_CHANGE(IDC_EDIT_PRISMATIC_MOVEMENTMAX, OnChangeMovementMax)
	ON_EN_CHANGE(IDC_EDIT_PRISMATIC_FRICTION, OnChangeFriction)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_PRISMATIC_MOVEMENTMIN, IDC_EDIT_PRISMATIC_FRICTION, OnKillfocusEdit)
END_MESSAGE_MAP()

CPhysicsConsPrismaticDlg::CPhysicsConsPrismaticDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPhysicsConsPrismaticDlg::IDD, pParent)
{
	m_pConstraint = NULL;
	m_nUpdating = 0;
}

CPhysicsConsPrismaticDlg::~CPhysicsConsPrismaticDlg()
{
}

void CPhysicsConsPrismaticDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_PRISMATIC_MOVEMENTMIN, m_editMovementMin);
	DDX_Control(pDX, IDC_EDIT_PRISMATIC_MOVEMENTMAX, m_editMovementMax);
	DDX_Control(pDX, IDC_EDIT_PRISMATIC_FRICTION, m_editFriction);
	DDX_Control(pDX, IDC_SPIN_PRISMATIC_MOVEMENTMIN, m_spinMovementMin);
	DDX_Control(pDX, IDC_SPIN_PRISMATIC_MOVEMENTMAX, m_spinMovementMax);
	DDX_Control(pDX, IDC_SPIN_PRISMATIC_FRICTION, m_spinFriction);
}

BOOL CPhysicsConsPrismaticDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_spinMovementMin.SetRange(0.0f, 100000.0f);
	m_spinMovementMax.SetRange(0.0f, 100000.0f);

	UDACCEL aFrictionAccel[] = { { 1, 10000 }, { 2, 100000 }, { 3, 1000000 } };
	m_spinFriction.SetAccel(3, aFrictionAccel);

	UDACCEL aMovementAccel[] = { { 1, 100 }, { 2, 1000 }, { 3, 10000 } };
	m_spinMovementMin.SetAccel(3, aMovementAccel);
	m_spinMovementMax.SetAccel(3, aMovementAccel);

	return TRUE;
}

LRESULT CPhysicsConsPrismaticDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pConstraint = (CPhysicsPrismatic*)wParam;

#line 81
	LTASSERT(m_pConstraint, __FUNCTION__);
	if (m_pConstraint)
	{
#line 85
		LTASSERT(m_pConstraint->GetType() == CModelConstraint::eConstraint_Prismatic, __FUNCTION__);
		if (m_pConstraint->GetType() != CModelConstraint::eConstraint_Prismatic)
		{
			m_pConstraint = NULL;
		}
		else
		{
			m_nUpdating++;
			m_spinMovementMin.SetPos(m_pConstraint->m_fMovementMin, true);
			m_spinMovementMax.SetPos(m_pConstraint->m_fMovementMax, true);
			m_spinFriction.SetPos(m_pConstraint->m_fFriction, true);
			m_nUpdating--;
		}
	}

	return 0;
}

void CPhysicsConsPrismaticDlg::OnChangeMovementMin()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editMovementMin.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		m_pConstraint->m_fMovementMin = (float)fValue;
		// the original does not move the spin button here

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsPrismaticDlg::OnChangeMovementMax()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editMovementMax.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		m_pConstraint->m_fMovementMax = (float)fValue;
		m_spinMovementMax.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsPrismaticDlg::OnChangeFriction()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editFriction.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(1.0, fValue));

		m_pConstraint->m_fFriction = (float)fValue;
		m_spinFriction.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

// writes the value back in the form of the spin button
void CPhysicsConsPrismaticDlg::OnKillfocusEdit(UINT nID)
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
