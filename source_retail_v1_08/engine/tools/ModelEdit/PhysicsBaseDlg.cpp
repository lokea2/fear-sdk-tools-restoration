// PhysicsBaseDlg.cpp: the dialog that holds the pages for the physics data of the model
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "UmPhysicsUpdate.h"
#include "PhysicsBaseDlg.h"

IMPLEMENT_DYNAMIC(CPhysicsBaseDlg, CDialog)

BEGIN_MESSAGE_MAP(CPhysicsBaseDlg, CDialog)
	ON_WM_SIZE()
	ON_NOTIFY(TCN_SELCHANGE, IDC_PHYSICS_TAB, OnTcnSelchangePhysicsTab)
	ON_BN_CLICKED(IDC_PHYSICS_OK, OnPhysicsOK)
END_MESSAGE_MAP()

CPhysicsBaseDlg::CPhysicsBaseDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPhysicsBaseDlg::IDD, pParent)
{
	m_pModel = NULL;
}

CPhysicsBaseDlg::~CPhysicsBaseDlg()
{
}

void CPhysicsBaseDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_PHYSICS_TAB, m_Tab);
}

BOOL CPhysicsBaseDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_Tab.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_Tab.InsertItem(0, "Properties");
	m_Tab.InsertItem(1, "Constraints");
	m_Tab.InsertItem(2, "Weight Sets");

	m_PropertiesDlg.Create(IDD_PHYSICS_PROPERTIES, this);
	m_TabList.push_back(&m_PropertiesDlg);
	m_ConstraintsDlg.Create(IDD_PHYSICS_CONSTRAINTS, this);
	m_TabList.push_back(&m_ConstraintsDlg);
	m_WeightEditDlg.Create(IDD_PHYSICS_WEIGHTEDIT, this);
	m_TabList.push_back(&m_WeightEditDlg);

	ShowTab(0);

	CRect rcClient;
	GetClientRect(&rcClient);
	ResizeTabs(rcClient.Width(), rcClient.Height());

	CenterWindow();

	return TRUE;
}

void CPhysicsBaseDlg::SetModel(Model* pModel)
{
	m_pModel = pModel;
	for (uint32 nTab = 0; nTab < m_TabList.size(); nTab++)
		m_TabList[nTab]->SendMessage(UM_PHYSICS_UPDATE);
}

void CPhysicsBaseDlg::SetCurrentTab(uint32 dwTab)
{
#line 94
	LTASSERT(dwTab < m_TabList.size(), "CPhysicsBaseDlg::ShowTab");
	if (dwTab < m_TabList.size())
	{
		m_Tab.SetCurSel(dwTab);
		m_TabList[dwTab]->ShowWindow(SW_SHOW);
		for (uint32 nTab = 0; nTab < m_TabList.size(); nTab++)
		{
			if (nTab != dwTab)
				m_TabList[nTab]->ShowWindow(SW_HIDE);
		}
	}
}

void CPhysicsBaseDlg::ShowTab(uint32 dwTab)
{
#line 114
	LTASSERT(dwTab < m_TabList.size(), "CPhysicsBaseDlg::ShowTab");
	if (dwTab < m_TabList.size())
	{
		m_TabList[dwTab]->ShowWindow(SW_SHOW);
		for (uint32 nTab = 0; nTab < m_TabList.size(); nTab++)
		{
			if (nTab != dwTab)
				m_TabList[nTab]->ShowWindow(SW_HIDE);
		}
	}
}

// places a page in the display area of the tab control
void CPhysicsBaseDlg::PlaceTab(CWnd* pTab, int cx, int cy)
{
	CRect rcTab;
	m_Tab.GetWindowRect(&rcTab);
	ScreenToClient(&rcTab);
	m_Tab.AdjustRect(FALSE, &rcTab);
	pTab->SetWindowPos(&wndTop, rcTab.left, rcTab.top, rcTab.Width() + 1, rcTab.Height() + 1, 0);
}

void CPhysicsBaseDlg::ResizeTabs(int cx, int cy)
{
	if (::IsWindow(m_Tab.GetSafeHwnd()))
	{
		m_Tab.SetWindowPos(&wndBottom, 10, 10, cx - 20, cy - 55, 0);
		for (uint32 nTab = 0; nTab < m_TabList.size(); nTab++)
			PlaceTab(m_TabList[nTab], cx, cy);
	}
}

void CPhysicsBaseDlg::OnSize(UINT nType, int cx, int cy)
{
	ResizeTabs(cx, cy);
}

void CPhysicsBaseDlg::OnTcnSelchangePhysicsTab(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	ShowTab(m_Tab.GetCurSel());
}

void CPhysicsBaseDlg::OnPhysicsOK()
{
	EndDialog(IDOK);
}
