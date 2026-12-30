// The dialog that edits a Boolean inside the list. See GDBEditTypeBooleanValueDlg.h about the names.
#include "stdafx.h"
#include "GDBEditTypeBooleanValueDlg.h"
#include "GDBEditListViewList.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeBooleanValueDlg, CGDBEditListTypeDlg)

CGDBEditTypeBooleanValueDlg::CGDBEditTypeBooleanValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(CGDBEditTypeBooleanValueDlg::IDD, pParent)
{
}

CGDBEditTypeBooleanValueDlg::~CGDBEditTypeBooleanValueDlg()
{
}

void CGDBEditTypeBooleanValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1008, m_Combo);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeBooleanValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
	ON_CBN_SELCHANGE(1008, OnSelChange)
	ON_CBN_DROPDOWN(1008, OnDropDown)
	ON_CBN_CLOSEUP(1008, OnCloseUp)
END_MESSAGE_MAP()

BOOL CGDBEditTypeBooleanValueDlg::CreateValueDlg(IGDBEditTypeView* pView, bool bValue, CWnd* pParent)
{
	m_bValue = bValue;
	if (m_bValue)
		m_sText = L"True";
	else
		m_sText = L"False";
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeBooleanValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	if (m_bValue)
		m_Combo.SetCurSel(0);
	else
		m_Combo.SetCurSel(1);
	return TRUE;
}

void CGDBEditTypeBooleanValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
	if (::IsWindow(m_Combo.GetSafeHwnd()))
		m_Combo.SetWindowPos(NULL, -1, -1, cx + 1, cy, SWP_NOZORDER);
}

void CGDBEditTypeBooleanValueDlg::UpdateValue()
{
	switch (m_Combo.GetCurSel())
	{
	case 0:
		m_sText = L"True";
		break;
	case 1:
		m_sText = L"False";
		break;
	}
}

void CGDBEditTypeBooleanValueDlg::OnSelChange()
{
}

void CGDBEditTypeBooleanValueDlg::OnDropDown()
{
	((CGDBEditListViewList*)GetParent())->m_bDropDownOpen = true;
}

void CGDBEditTypeBooleanValueDlg::OnCloseUp()
{
	((CGDBEditListViewList*)GetParent())->m_bDropDownOpen = false;
}
