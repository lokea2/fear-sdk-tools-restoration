// The dialog that edits a Enum inside the list. See GDBEditTypeEnumValueDlg.h about the names.
#include "stdafx.h"
#include "GDBEditTypeEnumValueDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditTypeView.h"
#include "GDBEditTypeEnum.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeEnumValueDlg, CGDBEditListTypeDlg)

CGDBEditTypeEnumValueDlg::CGDBEditTypeEnumValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(CGDBEditTypeEnumValueDlg::IDD, pParent)
{
}

CGDBEditTypeEnumValueDlg::~CGDBEditTypeEnumValueDlg()
{
}

void CGDBEditTypeEnumValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1024, m_Combo);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeEnumValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
	ON_CBN_SELCHANGE(1024, OnSelChange)
	ON_CBN_DROPDOWN(1024, OnDropDown)
	ON_CBN_CLOSEUP(1024, OnCloseUp)
END_MESSAGE_MAP()

BOOL CGDBEditTypeEnumValueDlg::CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent)
{
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeEnumValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	const CGDBEditSchemaAttribDataEnum::TValues& aValues = static_cast<CGDBEditTypeEnum*>(m_pView->GetParentType())->GetEnumAttribData()->m_aValues;
	bool bSelected = false;
	for (uint32 i = 0; i < aValues.size(); ++i)
	{
		int nItem = m_Combo.AddString(aValues[i].c_str());
		if (LTStrIEquals(m_sText.c_str(), aValues[i].c_str()))
		{
			m_Combo.SetCurSel(nItem);
			bSelected = true;
		}
	}
	if (!bSelected)
	{
		std::wstring sDefault(static_cast<CGDBEditTypeEnum*>(m_pView->GetParentType()->GetDefault())->GetValue(0));
		for (uint32 i = 0; i < aValues.size(); ++i)
		{
			if (LTStrIEquals(sDefault.c_str(), aValues[i].c_str()))
			{
				m_Combo.SetCurSel(i);
				bSelected = true;
				break;
			}
		}
	}
	if (!bSelected)
		m_Combo.SetCurSel(0);
	return TRUE;
}

void CGDBEditTypeEnumValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
	if (::IsWindow(m_Combo.GetSafeHwnd()))
		m_Combo.SetWindowPos(NULL, -1, -1, cx + 1, cy, SWP_NOZORDER);
}

void CGDBEditTypeEnumValueDlg::UpdateValue()
{
	int nItem = m_Combo.GetCurSel();
	if (nItem != CB_ERR)
	{
		CGDBEditTypeEnum* pType = static_cast<CGDBEditTypeEnum*>(m_pView->m_pParentType);
		m_sText = pType->GetEnumAttribData()->m_aValues[nItem].c_str();
	}
}

void CGDBEditTypeEnumValueDlg::OnSelChange()
{
}

void CGDBEditTypeEnumValueDlg::OnDropDown()
{
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	if (pList)
		pList->m_bDropDownOpen = true;
}

void CGDBEditTypeEnumValueDlg::OnCloseUp()
{
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	if (pList)
		pList->m_bDropDownOpen = false;
}
