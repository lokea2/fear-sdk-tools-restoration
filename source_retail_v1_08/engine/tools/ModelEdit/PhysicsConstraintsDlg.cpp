// PhysicsConstraintsDlg.cpp: the list of the physics constraints
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "gl_physicsrender.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsBaseDlg.h"
#include "PhysicsConstraintsDlg.h"

// the headers of the compiler do not have the arrows of Windows XP
#ifndef HDF_SORTUP
#define HDF_SORTUP		0x0400
#define HDF_SORTDOWN	0x0200
#endif

static const char* s_aConstraintNames[] = { "Ball And Socket", "Stiff Spring", "Hinge", "Limited Hinge", "Ragdoll", "Wheel", "Prismatic" };

IMPLEMENT_DYNAMIC(CPhysicsConstraintsDlg, CTabbedDialog)

BEGIN_MESSAGE_MAP(CPhysicsConstraintsDlg, CTabbedDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_NOTIFY(HDN_ITEMCLICK, 0, OnHdnItemclickList)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_PHYSICS_CONSLIST, OnLvnItemchangedList)
	ON_NOTIFY(NM_RCLICK, IDC_PHYSICS_CONSLIST, OnNMRclickList)
	ON_COMMAND(ID_PHYSICSPOPUP_CENTERON, OnPopupCenterOn)
END_MESSAGE_MAP()

CPhysicsConstraintsDlg::CPhysicsConstraintsDlg(CWnd* pParent /*=NULL*/)
	: CTabbedDialog(CPhysicsConstraintsDlg::IDD, pParent)
{
	m_eSort = eSortNone;
	m_Menu.LoadMenu(IDR_PHYSICS_LIST_POPUP);
}

CPhysicsConstraintsDlg::~CPhysicsConstraintsDlg()
{
}

void CPhysicsConstraintsDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_PHYSICS_CONSLIST, m_List);
	CTabbedDialog::DoDataExchange(pDX);
}

BOOL CPhysicsConstraintsDlg::OnInitDialog()
{
	CTabbedDialog::OnInitDialog();

	for (int i = 0; i < CModelConstraint::eConstraintSize; i++)
		m_pChildren[i] = NULL;

	m_StiffSpringDlg.Create(IDD_PHYSICS_CONS_STIFFSPRING, this);
	m_pChildren[CModelConstraint::eConstraint_StiffSpring] = &m_StiffSpringDlg;
	m_RagdollDlg.Create(IDD_PHYSICS_CONS_RAGDOLL, this);
	m_pChildren[CModelConstraint::eConstraint_Ragdoll] = &m_RagdollDlg;
	m_LimitedHingeDlg.Create(IDD_PHYSICS_CONS_LIMITEDHINGE, this);
	m_pChildren[CModelConstraint::eConstraint_LimitedHinge] = &m_LimitedHingeDlg;
	m_WheelDlg.Create(IDD_PHYSICS_CONS_WHEEL, this);
	m_pChildren[CModelConstraint::eConstraint_Wheel] = &m_WheelDlg;
	m_PrismaticDlg.Create(IDD_PHYSICS_CONS_PRISMATIC, this);
	m_pChildren[CModelConstraint::eConstraint_Prismatic] = &m_PrismaticDlg;

	m_List.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_List.InsertColumn(0, "Node 1", LVCFMT_LEFT, 120);
	m_List.InsertColumn(1, "Node 2", LVCFMT_LEFT, 120);
	m_List.InsertColumn(2, "Type", LVCFMT_LEFT, 120);

	ShowChild(-1);

	CRect rcClient;
	GetClientRect(&rcClient);
	PlaceChildren(rcClient.Width(), rcClient.Height());

	return TRUE;
}

LRESULT CPhysicsConstraintsDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	PopulateList();
	return 0;
}

void CPhysicsConstraintsDlg::ShowChild(int iChild)
{
#line 104
	LTASSERT(iChild < CModelConstraint::eConstraintSize, __FUNCTION__);
	if (iChild >= CModelConstraint::eConstraintSize)
		return;

	if (iChild >= 0 && m_pChildren[iChild] && ::IsWindow(m_pChildren[iChild]->m_hWnd))
		m_pChildren[iChild]->ShowWindow(SW_SHOW);

	for (int i = 0; i < CModelConstraint::eConstraintSize; i++)
	{
		if (i != iChild && m_pChildren[i] && ::IsWindow(m_pChildren[i]->m_hWnd))
			m_pChildren[i]->ShowWindow(SW_HIDE);
	}
}

// places a page in the lower half of the dialog
void CPhysicsConstraintsDlg::PlaceChild(CWnd* pChild, int cx, int cy)
{
	if (pChild && ::IsWindow(pChild->m_hWnd))
	{
		CRect rcChild(20, cy / 2 + 16, cx - 20, cy - 10);
		rcChild.DeflateRect(0, 10);
		pChild->SetWindowPos(NULL, rcChild.left, rcChild.top, rcChild.Width(), rcChild.Height(), SWP_NOZORDER);
	}
}

void CPhysicsConstraintsDlg::PlaceChildren(int cx, int cy)
{
	for (int i = 0; i < CModelConstraint::eConstraintSize; i++)
		PlaceChild(m_pChildren[i], cx, cy);
}

bool CPhysicsConstraintsDlg::PopulateList()
{
	CPhysicsBaseDlg* pParent = (CPhysicsBaseDlg*)GetParent();
#line 151
	LTASSERT(pParent, __FUNCTION__);
	if (!pParent)
		return false;

	Model* pModel = pParent->GetModel();
#line 156
	LTASSERT(pModel, __FUNCTION__);
	if (!pModel)
		return false;

	m_List.DeleteAllItems();
	ShowChild(-1);
	ClearSortArrow();
	m_eSort = eSortNone;

	int nSelected = -1;
	for (uint32 nConstraint = 0; nConstraint < pModel->m_Physics.m_Constraints.size(); nConstraint++)
	{
		CModelConstraint* pConstraint = pModel->m_Physics.m_Constraints[nConstraint];
#line 171
		LTASSERT(pConstraint, __FUNCTION__);
		if (!pConstraint)
			continue;

		int nItem = m_List.InsertItem(m_List.GetItemCount(), pConstraint->m_sNode1.c_str());
		m_List.SetItemText(nItem, 1, pConstraint->m_sNode2.c_str());
		m_List.SetItemText(nItem, 2, s_aConstraintNames[pConstraint->GetType()]);
		m_List.SetItemData(nItem, (DWORD_PTR)pConstraint);

		if (pConstraint->m_bConstraintFlag)
			nSelected = nItem;
	}

	if (nSelected != -1)
	{
		NMLISTVIEW nmList = { 0 };
		nmList.iItem = nSelected;
		nmList.lParam = m_List.GetItemData(nSelected);
		nmList.uNewState = LVIS_SELECTED;
		LRESULT lResult;
		OnLvnItemchangedList((NMHDR*)&nmList, &lResult);

		m_List.EnsureVisible(nSelected, FALSE);
		m_List.SetItemState(nSelected, LVIS_SELECTED, LVIS_SELECTED);
	}

	return true;
}

int CALLBACK CPhysicsConstraintsDlg::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CPhysicsConstraintsDlg* pDlg = (CPhysicsConstraintsDlg*)lParamSort;
	CModelConstraint* pConstraint1 = (CModelConstraint*)lParam1;
	CModelConstraint* pConstraint2 = (CModelConstraint*)lParam2;

	switch (pDlg->m_eSort)
	{
	case eSortNode1Up:
		return LTStrICmp(pConstraint1->m_sNode1.c_str(), pConstraint2->m_sNode1.c_str());
	case eSortNode1Down:
		return LTStrICmp(pConstraint2->m_sNode1.c_str(), pConstraint1->m_sNode1.c_str());
	case eSortNode2Up:
		return LTStrICmp(pConstraint1->m_sNode2.c_str(), pConstraint2->m_sNode2.c_str());
	case eSortNode2Down:
		return LTStrICmp(pConstraint2->m_sNode2.c_str(), pConstraint1->m_sNode2.c_str());
	case eSortTypeUp:
		return LTStrICmp(s_aConstraintNames[pConstraint1->GetType()], s_aConstraintNames[pConstraint2->GetType()]);
	case eSortTypeDown:
		return LTStrICmp(s_aConstraintNames[pConstraint2->GetType()], s_aConstraintNames[pConstraint1->GetType()]);
	}

	return 0;
}

void CPhysicsConstraintsDlg::ClearSortArrow()
{
	HDITEM hdItem = { 0 };
	hdItem.mask = HDI_FORMAT;
	hdItem.fmt = HDF_STRING;

	switch (m_eSort)
	{
	case eSortNode1Up:
	case eSortNode1Down:
		m_List.GetHeaderCtrl()->SetItem(0, &hdItem);
		break;
	case eSortNode2Up:
	case eSortNode2Down:
		m_List.GetHeaderCtrl()->SetItem(1, &hdItem);
		break;
	case eSortTypeUp:
	case eSortTypeDown:
		m_List.GetHeaderCtrl()->SetItem(2, &hdItem);
		break;
	}
}

void CPhysicsConstraintsDlg::OnHdnItemclickList(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	ClearSortArrow();

	LPNMHEADER pHeader = (LPNMHEADER)pNMHDR;
	HDITEM hdItem = { 0 };
	hdItem.mask = HDI_FORMAT;
	hdItem.fmt = HDF_STRING;

	switch (pHeader->iItem)
	{
	case 0:
		if (m_eSort == eSortNode1Up)
		{
			m_eSort = eSortNode1Down;
			hdItem.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_eSort = eSortNode1Up;
			hdItem.fmt |= HDF_SORTUP;
		}
		break;
	case 1:
		if (m_eSort == eSortNode2Up)
		{
			m_eSort = eSortNode2Down;
			hdItem.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_eSort = eSortNode2Up;
			hdItem.fmt |= HDF_SORTUP;
		}
		break;
	case 2:
		if (m_eSort == eSortTypeUp)
		{
			m_eSort = eSortTypeDown;
			hdItem.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_eSort = eSortTypeUp;
			hdItem.fmt |= HDF_SORTUP;
		}
		break;
	}

	m_List.SortItems(CompareItems, (DWORD_PTR)this);
	m_List.GetHeaderCtrl()->SetItem(pHeader->iItem, &hdItem);
}

void CPhysicsConstraintsDlg::OnLvnItemchangedList(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	LPNMLISTVIEW pNMListView = (LPNMLISTVIEW)pNMHDR;
	if (pNMListView)
	{
		if (pNMListView->iItem == -1)
		{
			ShowChild(-1);
		}
		else if ((pNMListView->uNewState & LVIS_SELECTED) != (pNMListView->uOldState & LVIS_SELECTED))
		{
			CModelConstraint* pConstraint = (CModelConstraint*)pNMListView->lParam;
			if (pConstraint)
			{
				if (pNMListView->uNewState & LVIS_SELECTED)
				{
					pConstraint->m_bConstraintFlag = true;
					if (m_pChildren[pConstraint->GetType()])
					{
						ShowChild(pConstraint->GetType());
						m_pChildren[pConstraint->GetType()]->SendMessage(UM_PHYSICS_UPDATE, (WPARAM)pConstraint, 0);
					}
				}
				else
				{
					pConstraint->m_bConstraintFlag = false;
					ShowChild(-1);
				}
			}
		}
	}
}

void CPhysicsConstraintsDlg::OnNMRclickList(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	POINT ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptList = ptScreen;
	m_List.ScreenToClient(&ptList);

	UINT nFlags;
	int nItem = m_List.HitTest(ptList, &nFlags);
	if (nItem != -1)
	{
		m_List.SetItemState(-1, 0, LVIS_SELECTED);
		m_List.SetItemState(nItem, LVIS_SELECTED, LVIS_SELECTED);
		m_Menu.GetSubMenu(0)->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, this);
	}
}

void CPhysicsConstraintsDlg::OnPopupCenterOn()
{
	int nItem = m_List.GetSelectionMark();
	if (nItem == -1)
		return;

	CModelConstraint* pConstraint = (CModelConstraint*)m_List.GetItemData(nItem);
	if (!pConstraint)
		return;

	CPhysicsBaseDlg* pParent = (CPhysicsBaseDlg*)GetParent();
#line 398
	LTASSERT(pParent, __FUNCTION__);
	if (!pParent)
		return;

	Model* pModel = pParent->GetModel();
#line 403
	LTASSERT(pModel, __FUNCTION__);
	if (!pModel)
		return;

	ModelNode* pNode1 = pModel->FindNode(pConstraint->m_sNode1.c_str());
	if (!pNode1)
		return;

	ModelNode* pNode2 = pModel->FindNode(pConstraint->m_sNode2.c_str());
	if (!pNode2)
		return;

	switch (pConstraint->GetType())
	{
	case CModelConstraint::eConstraint_BallAndSocket:
	case CModelConstraint::eConstraint_StiffSpring:
		{
			CModelPhysicsShape* pShape1 = pNode1->m_Physics.m_Shapes[0];
			CModelPhysicsShape* pShape2 = pNode2->m_Physics.m_Shapes[0];

			LTVector vPos1, vPos2;
			GetShapePosition(pModel, pNode1, pShape1, vPos1);
			GetShapePosition(pModel, pNode2, pShape2, vPos2);

			LTVector vPos = (vPos1 + vPos2) * 0.5f;
			vPos.z = -vPos.z;
			((CModelEditDlg*)AfxGetMainWnd())->m_RenderWnd.m_Camera.LookAtPoint(vPos);
		}
		break;
	case CModelConstraint::eConstraint_LimitedHinge:
		{
			CPhysicsLimitedHinge* pHinge = (CPhysicsLimitedHinge*)pConstraint;
			LTMatrix mNode = *pModel->GetTransform(pNode1->GetNodeIndex());

			LTVector vAxis = pHinge->m_vAxis1;
			vAxis.Normalize();
			LTVector vForward = pHinge->m_vForward1;
			vForward.Normalize();
			LTVector vCross = vForward.Cross(vAxis);

			LTMatrix mLocal;
			mLocal.SetBasisVectors(&vForward, &vCross, &vAxis);
			mLocal.SetTranslation(VEC_EXPAND(pHinge->m_vPosition1));

			LTMatrix mConstraint = mNode * mLocal;
			LTVector vPos;
			mConstraint.GetTranslation(vPos);
			vPos.z = -vPos.z;
			((CModelEditDlg*)AfxGetMainWnd())->m_RenderWnd.m_Camera.LookAtPoint(vPos);
		}
		break;
	case CModelConstraint::eConstraint_Ragdoll:
		{
			CPhysicsRagdoll* pRagdoll = (CPhysicsRagdoll*)pConstraint;
			LTMatrix mNode = *pModel->GetTransform(pNode1->GetNodeIndex());

			LTVector vTwist = pRagdoll->m_vTwistAxis1;
			vTwist.Normalize();
			LTVector vPlane = pRagdoll->m_vPlaneAxis1;
			vPlane.Normalize();
			LTVector vCross = vTwist.Cross(vPlane);

			LTMatrix mLocal;
			mLocal.SetBasisVectors(&vPlane, &vCross, &vTwist);
			mLocal.SetTranslation(VEC_EXPAND(pRagdoll->m_vPosition1));

			LTMatrix mConstraint = mNode * mLocal;
			LTVector vPos;
			mConstraint.GetTranslation(vPos);
			vPos.z = -vPos.z;
			((CModelEditDlg*)AfxGetMainWnd())->m_RenderWnd.m_Camera.LookAtPoint(vPos);
		}
		break;
	}
}
