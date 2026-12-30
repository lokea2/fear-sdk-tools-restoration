// PhysicsConsWheelDlg.cpp: the values of a wheel constraint
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsConsWheelDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsConsWheelDlg, CDialog)

BEGIN_MESSAGE_MAP(CPhysicsConsWheelDlg, CDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_EN_CHANGE(IDC_EDIT_WHEEL_SUSPENSIONMIN, OnChangeSuspensionMin)
	ON_EN_CHANGE(IDC_EDIT_WHEEL_SUSPENSIONMAX, OnChangeSuspensionMax)
	ON_EN_CHANGE(IDC_EDIT_WHEEL_STRENGTH, OnChangeStrength)
	ON_EN_CHANGE(IDC_EDIT_WHEEL_STRENGTH, OnChangeDamping)	// the mistake of the original: the id is not that of the damping
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_WHEEL_SUSPENSIONMIN, IDC_EDIT_WHEEL_DAMPING, OnKillfocusEdit)
END_MESSAGE_MAP()

CPhysicsConsWheelDlg::CPhysicsConsWheelDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPhysicsConsWheelDlg::IDD, pParent)
{
	m_pConstraint = NULL;
	m_nUpdating = 0;
}

CPhysicsConsWheelDlg::~CPhysicsConsWheelDlg()
{
}

void CPhysicsConsWheelDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_WHEEL_SUSPENSIONMIN, m_editSuspensionMin);
	DDX_Control(pDX, IDC_EDIT_WHEEL_SUSPENSIONMAX, m_editSuspensionMax);
	DDX_Control(pDX, IDC_EDIT_WHEEL_STRENGTH, m_editStrength);
	DDX_Control(pDX, IDC_EDIT_WHEEL_DAMPING, m_editDamping);
	DDX_Control(pDX, IDC_SPIN_WHEEL_SUSPENSIONMIN, m_spinSuspensionMin);
	DDX_Control(pDX, IDC_SPIN_WHEEL_SUSPENSIONMAX, m_spinSuspensionMax);
	DDX_Control(pDX, IDC_SPIN_WHEEL_STRENGTH, m_spinStrength);
	DDX_Control(pDX, IDC_SPIN_WHEEL_DAMPING, m_spinDamping);
}

BOOL CPhysicsConsWheelDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_spinSuspensionMin.SetRange(0.0f, 100000.0f);
	m_spinSuspensionMax.SetRange(0.0f, 100000.0f);
	m_spinStrength.SetRange(0.0f, 100000.0f);
	m_spinDamping.SetRange(0.0f, 100000.0f);

	UDACCEL aSuspensionAccel[] = { { 1, 100 }, { 2, 1000 }, { 3, 10000 } };
	m_spinSuspensionMin.SetAccel(3, aSuspensionAccel);
	m_spinSuspensionMax.SetAccel(3, aSuspensionAccel);
	m_spinStrength.SetAccel(3, aSuspensionAccel);
	m_spinDamping.SetAccel(3, aSuspensionAccel);

	return TRUE;
}

LRESULT CPhysicsConsWheelDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pConstraint = (CPhysicsWheel*)wParam;

#line 85
	LTASSERT(m_pConstraint, __FUNCTION__);
	if (m_pConstraint)
	{
#line 89
		LTASSERT(m_pConstraint->GetType() == CModelConstraint::eConstraint_Wheel, __FUNCTION__);
		if (m_pConstraint->GetType() != CModelConstraint::eConstraint_Wheel)
		{
			m_pConstraint = NULL;
		}
		else
		{
			m_nUpdating++;
			m_spinSuspensionMin.SetPos(m_pConstraint->m_fSuspensionMin, true);
			m_spinSuspensionMax.SetPos(m_pConstraint->m_fSuspensionMax, true);
			m_spinStrength.SetPos(m_pConstraint->m_fSuspensionStrength, true);
			m_spinDamping.SetPos(m_pConstraint->m_fSuspensionDamping, true);
			m_nUpdating--;
		}
	}

	return 0;
}

void CPhysicsConsWheelDlg::OnChangeSuspensionMin()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editSuspensionMin.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		m_pConstraint->m_fSuspensionMin = (float)fValue;
		m_spinSuspensionMin.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsWheelDlg::OnChangeSuspensionMax()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editSuspensionMax.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		m_pConstraint->m_fSuspensionMax = (float)fValue;
		m_spinSuspensionMax.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsWheelDlg::OnChangeStrength()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editStrength.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		m_pConstraint->m_fSuspensionStrength = (float)fValue;
		m_spinStrength.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsConsWheelDlg::OnChangeDamping()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editDamping.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		m_pConstraint->m_fSuspensionDamping = (float)fValue;
		m_spinDamping.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

// writes the value back in the form of the spin button
void CPhysicsConsWheelDlg::OnKillfocusEdit(UINT nID)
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
