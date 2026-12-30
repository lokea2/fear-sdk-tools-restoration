// PhysicsPropNodeDlg.cpp: the physics properties of a node
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsPropNodeDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsPropNodeDlg, CTabbedDialog)

BEGIN_MESSAGE_MAP(CPhysicsPropNodeDlg, CTabbedDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_EN_CHANGE(IDC_EDIT_PHYSNODE_RESTITUTION, OnChangeRestitution)
	ON_EN_CHANGE(IDC_EDIT_PHYSNODE_FRICTION, OnChangeFriction)
	ON_EN_CHANGE(IDC_EDIT_PHYSNODE_GROUP, OnChangeGroup)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_PHYSNODE_RESTITUTION, IDC_EDIT_PHYSNODE_FRICTION, OnKillfocusEdit)
	ON_CONTROL_RANGE(EN_KILLFOCUS, IDC_EDIT_PHYSNODE_GROUP, IDC_EDIT_PHYSNODE_GROUP, OnKillfocusGroup)
END_MESSAGE_MAP()

CPhysicsPropNodeDlg::CPhysicsPropNodeDlg(CWnd* pParent /*=NULL*/)
	: CTabbedDialog(CPhysicsPropNodeDlg::IDD, pParent)
{
	m_pNode = NULL;
	m_nUpdating = 0;
}

CPhysicsPropNodeDlg::~CPhysicsPropNodeDlg()
{
}

void CPhysicsPropNodeDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EDIT_PHYSNODE_RESTITUTION, m_editRestitution);
	DDX_Control(pDX, IDC_EDIT_PHYSNODE_FRICTION, m_editFriction);
	DDX_Control(pDX, IDC_EDIT_PHYSNODE_GROUP, m_editGroup);
	DDX_Control(pDX, IDC_SPIN_PHYSNODE_RESTITUTION, m_spinRestitution);
	DDX_Control(pDX, IDC_SPIN_PHYSNODE_FRICTION, m_spinFriction);
	DDX_Control(pDX, IDC_SPIN_PHYSNODE_GROUP, m_spinGroup);
	CTabbedDialog::DoDataExchange(pDX);
}

BOOL CPhysicsPropNodeDlg::OnInitDialog()
{
	CTabbedDialog::OnInitDialog();

	m_spinGroup.SetRange(0, 63);

	UDACCEL aUnitAccel[] = { { 1, 10000 }, { 2, 100000 }, { 3, 1000000 } };
	m_spinRestitution.SetAccel(3, aUnitAccel);
	m_spinFriction.SetAccel(3, aUnitAccel);

	return TRUE;
}

LRESULT CPhysicsPropNodeDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	m_pNode = (ModelNode*)wParam;

#line 78
	LTASSERT(m_pNode, __FUNCTION__);
	if (m_pNode)
	{
		m_nUpdating++;
		m_spinRestitution.SetPos(m_pNode->m_Physics.m_fCoefficientOfRestitution, true);
		m_spinFriction.SetPos(m_pNode->m_Physics.m_fFriction, true);
		m_spinGroup.SetPos(m_pNode->m_Physics.m_nCollisionGroup);
		m_nUpdating--;
	}

	return 0;
}

// writes the value back in the form of the spin button
void CPhysicsPropNodeDlg::OnKillfocusEdit(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	if (pEdit)
	{
		CString sText;
		float fValue;

		pEdit->GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = min(1.0f, max(0.0f, fValue));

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

// writes the value back in the form of the spin button
void CPhysicsPropNodeDlg::OnKillfocusGroup(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	if (pEdit)
	{
		CString sText;
		int nValue;

		pEdit->GetWindowText(sText);
		sscanf(sText, "%d", &nValue);
		nValue = min(63, max(0, nValue));

		sText.Format("%d", nValue);
		pEdit->SetWindowText(sText);

		// the spin button follows its edit control
		CWnd* pNext = pEdit->GetNextWindow();
		if (pNext)
		{
			char szClass[256];
			GetClassName(pNext->GetSafeHwnd(), szClass, sizeof(szClass));
			szClass[sizeof(szClass) - 1] = '\0';

			if (LTStrICmp(szClass, UPDOWN_CLASS) == 0)
				((CSpinButtonCtrl*)pNext)->SetPos(nValue);
		}
	}
}

void CPhysicsPropNodeDlg::OnChangeRestitution()
{
	if (m_pNode)
	{
		CString sText;
		float fValue;

		m_editRestitution.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = min(1.0f, max(0.0f, fValue));

		m_spinRestitution.SetPos(fValue, false);
		m_pNode->m_Physics.m_fCoefficientOfRestitution = fValue;

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropNodeDlg::OnChangeFriction()
{
	if (m_pNode)
	{
		CString sText;
		float fValue;

		m_editFriction.GetWindowText(sText);
		sscanf(sText, "%f", &fValue);
		fValue = min(1.0f, max(0.0f, fValue));

		m_spinFriction.SetPos(fValue, false);
		m_pNode->m_Physics.m_fFriction = fValue;

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}

void CPhysicsPropNodeDlg::OnChangeGroup()
{
	if (m_pNode)
	{
		CString sText;
		int nValue;

		m_editGroup.GetWindowText(sText);
		sscanf(sText, "%d", &nValue);
		nValue = min(63, max(0, nValue));

		m_pNode->m_Physics.m_nCollisionGroup = nValue;

		if (m_nUpdating == 0)
			((CModelEditDlg*)AfxGetMainWnd())->SetChangesMade();
	}
}
