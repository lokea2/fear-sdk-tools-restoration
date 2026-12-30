// PhysicsConsLimitedHingeDlg.cpp: the values of a limited hinge
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsConsLimitedHingeDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsConsLimitedHingeDlg, CDialog)

BEGIN_MESSAGE_MAP(CPhysicsConsLimitedHingeDlg, CDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_EN_CHANGE(IDC_EDIT_HINGE_ANGLEMIN, OnChangeAngleMin)
	ON_EN_CHANGE(IDC_EDIT_HINGE_ANGLEMAX, OnChangeAngleMax)
	ON_EN_CHANGE(IDC_EDIT_HINGE_FRICTION, OnChangeFriction)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_HINGE_ANGLEMIN, IDC_EDIT_HINGE_FRICTION, OnKillfocusEdit)
END_MESSAGE_MAP()

CPhysicsConsLimitedHingeDlg::CPhysicsConsLimitedHingeDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPhysicsConsLimitedHingeDlg::IDD, pParent)
{
	m_pConstraint = NULL;
	m_nUpdating = 0;
}

CPhysicsConsLimitedHingeDlg::~CPhysicsConsLimitedHingeDlg()
{
}

void CPhysicsConsLimitedHingeDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_HINGE_ANGLEMIN, m_editAngleMin);
	DDX_Control(pDX, IDC_EDIT_HINGE_ANGLEMAX, m_editAngleMax);
	DDX_Control(pDX, IDC_EDIT_HINGE_FRICTION, m_editFriction);
	DDX_Control(pDX, IDC_SPIN_HINGE_ANGLEMIN, m_spinAngleMin);
	DDX_Control(pDX, IDC_SPIN_HINGE_ANGLEMAX, m_spinAngleMax);
	DDX_Control(pDX, IDC_SPIN_HINGE_FRICTION, m_spinFriction);
}

BOOL CPhysicsConsLimitedHingeDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_spinAngleMin.SetRange(0.0f, 180.0f);
	m_spinAngleMax.SetRange(0.0f, 180.0f);
	m_spinFriction.SetRange(0.0f, 100000.0f);

	UDACCEL aFrictionAccel[] = { { 1, 10 }, { 2, 100 }, { 3, 1000 } };
	m_spinFriction.SetAccel(3, aFrictionAccel);

	UDACCEL aAngleAccel[] = { { 1, 10000 }, { 2, 100000 } };
	m_spinAngleMin.SetAccel(2, aAngleAccel);
	m_spinAngleMax.SetAccel(2, aAngleAccel);

	return TRUE;
}

LRESULT CPhysicsConsLimitedHingeDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pConstraint = (CPhysicsLimitedHinge*)wParam;

#line 83
	LTASSERT(m_pConstraint, __FUNCTION__);
	if (m_pConstraint)
	{
#line 87
		LTASSERT(m_pConstraint->GetType() == CModelConstraint::eConstraint_LimitedHinge, __FUNCTION__);
		if (m_pConstraint->GetType() != CModelConstraint::eConstraint_LimitedHinge)
		{
			m_pConstraint = NULL;
		}
		else
		{
			m_nUpdating++;
			m_spinAngleMin.SetPos(m_pConstraint->m_fAngleMin, true);
			m_spinAngleMax.SetPos(m_pConstraint->m_fAngleMax, true);
			m_spinFriction.SetPos(m_pConstraint->m_fFriction, true);
			m_nUpdating--;
		}
	}

	return 0;
}

void CPhysicsConsLimitedHingeDlg::OnChangeAngleMin()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editAngleMin.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(175.0, fValue));

		m_pConstraint->m_fAngleMin = (float)fValue;
		m_spinAngleMin.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsLimitedHingeDlg::OnChangeAngleMax()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editAngleMax.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, min(175.0, fValue));

		m_pConstraint->m_fAngleMax = (float)fValue;
		m_spinAngleMax.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsLimitedHingeDlg::OnChangeFriction()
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
void CPhysicsConsLimitedHingeDlg::OnKillfocusEdit(UINT nID)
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
