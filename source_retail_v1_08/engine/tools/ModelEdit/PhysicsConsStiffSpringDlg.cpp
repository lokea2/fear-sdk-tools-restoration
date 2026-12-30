// PhysicsConsStiffSpringDlg.cpp: the values of a stiff spring
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsConsStiffSpringDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsConsStiffSpringDlg, CDialog)

BEGIN_MESSAGE_MAP(CPhysicsConsStiffSpringDlg, CDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_EN_CHANGE(IDC_EDIT_SPRING_LENGTH, OnChangeLength)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_SPRING_LENGTH, IDC_EDIT_SPRING_LENGTH, OnKillfocusEdit)
END_MESSAGE_MAP()

CPhysicsConsStiffSpringDlg::CPhysicsConsStiffSpringDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPhysicsConsStiffSpringDlg::IDD, pParent)
{
	m_pConstraint = NULL;
	m_nUpdating = 0;
}

CPhysicsConsStiffSpringDlg::~CPhysicsConsStiffSpringDlg()
{
}

void CPhysicsConsStiffSpringDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_SPRING_LENGTH, m_editLength);
	DDX_Control(pDX, IDC_SPIN_SPRING_LENGTH, m_spinLength);
}

BOOL CPhysicsConsStiffSpringDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_spinLength.SetRange(0.0f, 100000.0f);

	UDACCEL aLengthAccel[] = { { 1, 100 }, { 2, 1000 }, { 3, 10000 } };
	m_spinLength.SetAccel(3, aLengthAccel);

	return TRUE;
}

LRESULT CPhysicsConsStiffSpringDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pConstraint = (CPhysicsStiffSpring*)wParam;

#line 70
	LTASSERT(m_pConstraint, __FUNCTION__);
	if (m_pConstraint)
	{
#line 74
		LTASSERT(m_pConstraint->GetType() == CModelConstraint::eConstraint_StiffSpring, __FUNCTION__);
		if (m_pConstraint->GetType() != CModelConstraint::eConstraint_StiffSpring)
		{
			m_pConstraint = NULL;
		}
		else
		{
			m_nUpdating++;
			m_spinLength.SetPos(m_pConstraint->m_fLength, true);
			m_nUpdating--;
		}
	}

	return 0;
}

void CPhysicsConsStiffSpringDlg::OnChangeLength()
{
	if (m_pConstraint)
	{
		CString sText;
		double fValue;

		m_editLength.GetWindowText(sText);
		sscanf(sText, "%lf", &fValue);
		fValue = max(0.0, fValue);

		m_pConstraint->m_fLength = (float)fValue;
		m_spinLength.SetPos((float)fValue, false);

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

// writes the value back in the form of the spin button
void CPhysicsConsStiffSpringDlg::OnKillfocusEdit(UINT nID)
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
