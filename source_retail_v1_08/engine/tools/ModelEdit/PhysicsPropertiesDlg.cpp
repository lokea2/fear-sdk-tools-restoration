// PhysicsPropertiesDlg.cpp: the tree with the physics properties of the model, its nodes and shapes
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "ModelEditDlg.h"
#include "gl_physicsrender.h"
#include "physicsshapes.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsBaseDlg.h"
#include "PhysicsPropertiesDlg.h"

static const char* s_aShapeNames[] = { "Sphere", "Box", "Capsule" };

// what an item of the tree stands for
struct SPhysicsTreeData
{
	enum EType { eModel, eNode, eShape };

	SPhysicsTreeData(Model* pModel) { m_pModel = pModel; m_eType = eModel; }
	SPhysicsTreeData(ModelNode* pNode) { m_pNode = pNode; m_eType = eNode; }
	SPhysicsTreeData(ModelNode* pNode, CModelPhysicsShape* pShape) { m_pNode = pNode; m_pShape = pShape; m_eType = eShape; }

	EType	m_eType;
	union
	{
		Model*				m_pModel;
		CModelPhysicsShape*	m_pShape;
	};
	ModelNode*	m_pNode;
};

IMPLEMENT_DYNAMIC(CPhysicsPropertiesDlg, CTabbedDialog)

BEGIN_MESSAGE_MAP(CPhysicsPropertiesDlg, CTabbedDialog)
	ON_REGISTERED_MESSAGE(UM_PHYSICS_UPDATE, OnUmPhysicsUpdate)
	ON_NOTIFY(TVN_DELETEITEM, IDC_PHYSICS_PROPTREE, OnTvnDeleteItemPhyPropTree)
	ON_NOTIFY(TVN_SELCHANGED, IDC_PHYSICS_PROPTREE, OnTvnSelChangedPhyPropTree)
	ON_NOTIFY(NM_RCLICK, IDC_PHYSICS_PROPTREE, OnNMRclickPhyPropTree)
	ON_NOTIFY(NM_CLICK, IDC_PHYSICS_PROPTREE, OnNMClickPhyPropTree)
	ON_COMMAND(ID_PHYSICSPOPUP_CENTERON, OnPopupCenterOn)
END_MESSAGE_MAP()

CPhysicsPropertiesDlg::CPhysicsPropertiesDlg(CWnd* pParent /*=NULL*/)
	: CTabbedDialog(CPhysicsPropertiesDlg::IDD, pParent)
{
}

CPhysicsPropertiesDlg::~CPhysicsPropertiesDlg()
{
}

void CPhysicsPropertiesDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_PHYSICS_PROPTREE, m_Tree);
	CTabbedDialog::DoDataExchange(pDX);
}

BOOL CPhysicsPropertiesDlg::OnInitDialog()
{
	CTabbedDialog::OnInitDialog();

	m_ImageList.Create(IDB_PHYSICS_TREE, 16, 0, RGB(255, 255, 255));
	m_Tree.SetImageList(&m_ImageList, TVSIL_NORMAL);

	m_ModelDlg.Create(IDD_PHYSICS_PROP_MODEL, this);
	m_pChildren[ePhysPropModel] = &m_ModelDlg;
	m_NodeDlg.Create(IDD_PHYSICS_PROP_NODE, this);
	m_pChildren[ePhysPropNode] = &m_NodeDlg;
	m_BoxDlg.Create(IDD_PHYSICS_PROP_BOX, this);
	m_pChildren[ePhysPropBox] = &m_BoxDlg;
	m_SphereDlg.Create(IDD_PHYSICS_PROP_SPHERE, this);
	m_pChildren[ePhysPropSphere] = &m_SphereDlg;
	m_CapsuleDlg.Create(IDD_PHYSICS_PROP_CAPSULE, this);
	m_pChildren[ePhysPropCapsule] = &m_CapsuleDlg;

	CRect rcClient;
	GetClientRect(&rcClient);
	PlaceChildren(rcClient.Width(), rcClient.Height());

	m_Menu.LoadMenu(IDR_PHYSICS_TREE_POPUP);

	return TRUE;
}

LRESULT CPhysicsPropertiesDlg::OnUmPhysicsUpdate(WPARAM wParam, LPARAM lParam)
{
	PopulateTree();
	return 0;
}

void CPhysicsPropertiesDlg::ShowChild(int iChild)
{
#line 87
	LTASSERT(iChild < ePhysPropSize, __FUNCTION__);
	if (iChild >= ePhysPropSize)
		return;

	if (iChild >= 0 && m_pChildren[iChild] && ::IsWindow(m_pChildren[iChild]->GetSafeHwnd()))
		m_pChildren[iChild]->ShowWindow(SW_SHOW);

	for (int i = 0; i < ePhysPropSize; i++)
	{
		if (i != iChild && m_pChildren[i] && ::IsWindow(m_pChildren[i]->GetSafeHwnd()))
			m_pChildren[i]->ShowWindow(SW_HIDE);
	}
}

// places a page in the right half of the dialog
void CPhysicsPropertiesDlg::PlaceChild(CWnd* pChild, int cx, int cy)
{
	if (pChild && ::IsWindow(pChild->m_hWnd))
	{
		CRect rcChild(0, 0, cx, cy);
		rcChild.left = rcChild.Width() / 2 + 20;
		rcChild.right -= 20;
		rcChild.top = 10;
		rcChild.DeflateRect(0, 20);
		pChild->SetWindowPos(NULL, rcChild.left, rcChild.top, rcChild.Width(), rcChild.Height(), SWP_NOZORDER);
	}
}

void CPhysicsPropertiesDlg::PlaceChildren(int cx, int cy)
{
	for (int i = 0; i < ePhysPropSize; i++)
		PlaceChild(m_pChildren[i], cx, cy);
}

bool CPhysicsPropertiesDlg::PopulateTree()
{
	CPhysicsBaseDlg* pParent = (CPhysicsBaseDlg*)GetParent();
#line 139
	LTASSERT(pParent, __FUNCTION__);
	if (!pParent)
		return false;

	Model* pModel = pParent->GetModel();
#line 144
	LTASSERT(pModel, __FUNCTION__);
	if (!pModel)
		return false;

	m_Tree.DeleteAllItems();

	HTREEITEM hModel = m_Tree.InsertItem("Model", 0, 0);
	m_Tree.SetItemData(hModel, (DWORD_PTR)new SPhysicsTreeData(pModel));
	HTREEITEM hSelected = hModel;

	for (uint32 nNode = 0; nNode < pModel->NumNodes(); nNode++)
	{
		ModelNode* pNode = pModel->GetNode(nNode);
		HTREEITEM hNode = m_Tree.InsertItem(pNode->GetName(), 1, 1, hModel, TVI_SORT);
		m_Tree.SetItemData(hNode, (DWORD_PTR)new SPhysicsTreeData(pNode));

		for (uint32 nShape = 0; nShape < pNode->m_Physics.m_Shapes.size(); nShape++)
		{
			CModelPhysicsShape* pShape = pNode->m_Physics.m_Shapes[nShape];

			CString sName;
			sName.Format("%s%.2d", s_aShapeNames[pShape->GetType()], nShape + 1);

			int nImage = -1;
			switch (pShape->GetType())
			{
			case CModelPhysicsShape::eShape_Sphere:
				nImage = 3;
				break;
			case CModelPhysicsShape::eShape_Box:
				nImage = 2;
				break;
			case CModelPhysicsShape::eShape_Capsule:
				nImage = 4;
				break;
			}

			HTREEITEM hShape = m_Tree.InsertItem(sName, nImage, nImage, hNode, TVI_SORT);
			m_Tree.SetItemData(hShape, (DWORD_PTR)new SPhysicsTreeData(pNode, pShape));
			if (pShape->m_bShapeFlag)
				hSelected = hShape;
		}
	}

	m_Tree.Expand(hModel, TVE_EXPAND);
	m_ModelDlg.SendMessage(UM_PHYSICS_UPDATE, (WPARAM)pModel, 0);
	m_Tree.SelectSetFirstVisible(hSelected);

	// The original calls the handler of the deletion here, it does nothing without an old item.
	// The selection below sends the right message.
	NMTREEVIEW nmTree = { 0 };
	nmTree.itemNew.hItem = hSelected;
	nmTree.itemNew.lParam = m_Tree.GetItemData(hSelected);
	LRESULT lResult;
	OnTvnDeleteItemPhyPropTree((NMHDR*)&nmTree, &lResult);
	m_Tree.SelectItem(hSelected);

	return true;
}

void CPhysicsPropertiesDlg::OnTvnDeleteItemPhyPropTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	LPNMTREEVIEW pNMTreeView = (LPNMTREEVIEW)pNMHDR;
	SPhysicsTreeData* pPhysData = (SPhysicsTreeData*)pNMTreeView->itemOld.lParam;
	if (pPhysData)
		delete pPhysData;
}

void CPhysicsPropertiesDlg::OnTvnSelChangedPhyPropTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	LPNMTREEVIEW pNMTreeView = (LPNMTREEVIEW)pNMHDR;
	SPhysicsTreeData* pPhysDataOld = (SPhysicsTreeData*)pNMTreeView->itemOld.lParam;
	if (pPhysDataOld)
	{
		switch (pPhysDataOld->m_eType)
		{
		case SPhysicsTreeData::eNode:
			if (pPhysDataOld->m_pNode)
				((CModelEditDlg*)AfxGetMainWnd())->m_RenderWnd.m_SelectedNodes[pPhysDataOld->m_pNode->GetNodeIndex()] &= ~2;
			break;
		case SPhysicsTreeData::eShape:
			if (pPhysDataOld->m_pShape)
				pPhysDataOld->m_pShape->m_bShapeFlag = false;
			break;
		}
	}

	SPhysicsTreeData* pPhysDataNew = (SPhysicsTreeData*)pNMTreeView->itemNew.lParam;
	if (!pPhysDataNew)
	{
		ShowChild(-1);
		return;
	}

	switch (pPhysDataNew->m_eType)
	{
	case SPhysicsTreeData::eModel:
		ShowChild(ePhysPropModel);
		m_ModelDlg.SendMessage(UM_PHYSICS_UPDATE, (WPARAM)pPhysDataNew->m_pModel, 1);
		break;
	case SPhysicsTreeData::eNode:
		ShowChild(ePhysPropNode);
		((CModelEditDlg*)AfxGetMainWnd())->m_RenderWnd.m_SelectedNodes[pPhysDataNew->m_pNode->GetNodeIndex()] |= 2;
		m_NodeDlg.SendMessage(UM_PHYSICS_UPDATE, (WPARAM)pPhysDataNew->m_pNode, 0);
		break;
	case SPhysicsTreeData::eShape:
#line 282
		LTASSERT(pPhysDataNew->m_pShape, __FUNCTION__);
		if (pPhysDataNew->m_pShape)
		{
			pPhysDataNew->m_pShape->m_bShapeFlag = true;
			switch (pPhysDataNew->m_pShape->GetType())
			{
			case CModelPhysicsShape::eShape_Sphere:
				ShowChild(ePhysPropSphere);
				m_SphereDlg.SendMessage(UM_PHYSICS_UPDATE, (WPARAM)pPhysDataNew->m_pShape, 0);
				break;
			case CModelPhysicsShape::eShape_Box:
				ShowChild(ePhysPropBox);
				m_BoxDlg.SendMessage(UM_PHYSICS_UPDATE, (WPARAM)pPhysDataNew->m_pShape, 0);
				break;
			case CModelPhysicsShape::eShape_Capsule:
				ShowChild(ePhysPropCapsule);
				m_CapsuleDlg.SendMessage(UM_PHYSICS_UPDATE, (WPARAM)pPhysDataNew->m_pShape, 0);
				break;
			}
		}
		break;
	}
}

void CPhysicsPropertiesDlg::OnNMRclickPhyPropTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	POINT ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptTree = ptScreen;
	m_Tree.ScreenToClient(&ptTree);

	UINT nFlags;
	HTREEITEM hItem = m_Tree.HitTest(ptTree, &nFlags);
	if (hItem)
	{
		if (m_Tree.GetSelectedItem() != hItem)
		{
			m_Tree.SelectItem(NULL);
			m_Tree.SelectItem(hItem);
		}

		SPhysicsTreeData* pPhysData = (SPhysicsTreeData*)m_Tree.GetItemData(hItem);
		UINT nEnable = pPhysData ? MF_ENABLED : MF_GRAYED;
		m_Menu.GetSubMenu(0)->EnableMenuItem(ID_PHYSICSPOPUP_CENTERON, nEnable);
		m_Menu.GetSubMenu(0)->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, this);
	}
}

// a click beside the items takes the selection away
void CPhysicsPropertiesDlg::OnNMClickPhyPropTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	POINT ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptTree = ptScreen;
	m_Tree.ScreenToClient(&ptTree);

	UINT nFlags = 0;
	m_Tree.HitTest(ptTree, &nFlags);
	if (!(nFlags & (TVHT_ONITEM | TVHT_ONITEMBUTTON)))
		m_Tree.SelectItem(NULL);
}

void CPhysicsPropertiesDlg::OnPopupCenterOn()
{
	HTREEITEM hItem = m_Tree.GetSelectedItem();
	if (!hItem)
		return;

	SPhysicsTreeData* pPhysData = (SPhysicsTreeData*)m_Tree.GetItemData(hItem);
	if (!pPhysData)
		return;

	CPhysicsBaseDlg* pParent = (CPhysicsBaseDlg*)GetParent();
#line 368
	LTASSERT(pParent, __FUNCTION__);
	if (!pParent)
		return;

	Model* pModel = pParent->GetModel();
#line 373
	LTASSERT(pModel, __FUNCTION__);
	if (!pModel)
		return;

	switch (pPhysData->m_eType)
	{
	case SPhysicsTreeData::eModel:
		((CModelEditDlg*)AfxGetMainWnd())->m_RenderWnd.m_Camera.LookAtPoint(LTVector(0.0f, 0.0f, 0.0f));
		break;
	case SPhysicsTreeData::eNode:
		if (pPhysData->m_pNode)
		{
			LTMatrix mNode = *pModel->GetTransform(pPhysData->m_pNode->GetNodeIndex());
			LTVector vPos;
			mNode.GetTranslation(vPos);
			vPos.z = -vPos.z;
			((CModelEditDlg*)AfxGetMainWnd())->m_RenderWnd.m_Camera.LookAtPoint(vPos);
		}
		break;
	case SPhysicsTreeData::eShape:
		if (pPhysData->m_pShape)
		{
			LTVector vPos;
			GetShapePosition(pModel, pPhysData->m_pNode, pPhysData->m_pShape, vPos);
			vPos.z = -vPos.z;
			((CModelEditDlg*)AfxGetMainWnd())->m_RenderWnd.m_Camera.LookAtPoint(vPos);
		}
		break;
	}
}
