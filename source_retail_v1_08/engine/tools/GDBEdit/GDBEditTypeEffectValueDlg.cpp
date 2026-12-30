// The dialog that edits an effect inside the list. See GDBEditTypeEffectValueDlg.h about the names.
#include "stdafx.h"
#include "GDBEditTypeEffectValueDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditTypeView.h"
#include "GDBEditTypeEffect.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeEffectValueDlg, CGDBEditListTypeDlg)

CGDBEditTypeEffectValueDlg::CGDBEditTypeEffectValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(CGDBEditTypeEffectValueDlg::IDD, pParent)
{
}

CGDBEditTypeEffectValueDlg::~CGDBEditTypeEffectValueDlg()
{
}

void CGDBEditTypeEffectValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1033, m_Combo);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeEffectValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
	ON_CBN_DROPDOWN(1033, OnDropDown)
	ON_CBN_CLOSEUP(1033, OnCloseUp)
END_MESSAGE_MAP()

BOOL CGDBEditTypeEffectValueDlg::CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent)
{
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

bool CGDBEditTypeEffectValueDlg::PopulateEffects()
{
	bool bSelected = false;
	for (uint32 i = 0; i < CGDBEditSchemaAttribDataEffect::s_aEffects.size(); ++i)
	{
		int nItem = m_Combo.AddString(CGDBEditSchemaAttribDataEffect::s_aEffects[i].c_str());
		m_Combo.SetItemData(nItem, i);
		const wchar_t* szEffect = CGDBEditSchemaAttribDataEffect::s_aEffects[i].c_str();
		if (LTStrIEquals(m_sText.c_str(), szEffect))
		{
			bSelected = true;
			m_Combo.SetCurSel(nItem);
		}
	}
	if (!bSelected)
		m_Combo.SetCurSel(0);
	return true;
}

BOOL CGDBEditTypeEffectValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	PopulateEffects();
	return TRUE;
}

void CGDBEditTypeEffectValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
	if (::IsWindow(m_Combo.GetSafeHwnd()))
		m_Combo.SetWindowPos(NULL, -1, -1, cx + 1, cy, SWP_NOZORDER);
}

void CGDBEditTypeEffectValueDlg::UpdateValue()
{
	int nItem = m_Combo.GetCurSel();
	if (nItem != CB_ERR)
		m_sText = CGDBEditSchemaAttribDataEffect::s_aEffects[m_Combo.GetItemData(nItem)].c_str();
}

void CGDBEditTypeEffectValueDlg::OnDropDown()
{
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	if (pList)
		pList->m_bDropDownOpen = true;
}

void CGDBEditTypeEffectValueDlg::OnCloseUp()
{
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	if (pList)
		pList->m_bDropDownOpen = false;
}
