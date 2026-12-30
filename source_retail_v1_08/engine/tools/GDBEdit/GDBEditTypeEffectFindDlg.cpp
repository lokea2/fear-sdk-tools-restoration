// Find and replace of effects. See GDBEditTypeEffectFindDlg.h about the names.
#include "stdafx.h"
#include "GDBEditTypeEffectFindDlg.h"
#include "GDBEditTypeEffect.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeEffectFindDlg, CDialog)
CGDBEditTypeEffectFindDlg::CGDBEditTypeEffectFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
}

CGDBEditTypeEffectFindDlg::~CGDBEditTypeEffectFindDlg()
{
}

void CGDBEditTypeEffectFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1137, m_Find);
	DDX_Control(pDX, 1138, m_Replace);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeEffectFindDlg, CDialog)
	ON_WM_SIZE()
END_MESSAGE_MAP()

void CGDBEditTypeEffectFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

bool CGDBEditTypeEffectFindDlg::PopulateEffects()
{
	CWaitCursor Wait;
	for (uint32 i = 0; i < CGDBEditSchemaAttribDataEffect::s_aEffects.size(); ++i)
	{
		int nItem = m_Find.AddString(CGDBEditSchemaAttribDataEffect::s_aEffects[i].c_str());
		m_Find.SetItemData(nItem, i);
		nItem = m_Replace.AddString(CGDBEditSchemaAttribDataEffect::s_aEffects[i].c_str());
		m_Replace.SetItemData(nItem, i);
	}
	m_Find.SetCurSel(0);
	m_Replace.SetCurSel(0);
	return true;
}

void CGDBEditTypeEffectFindDlg::EnableControls(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
}

void CGDBEditTypeEffectFindDlg::GetFindValue(std::wstring& sValue)
{
	int nItem = m_Find.GetCurSel();
	if (nItem == CB_ERR)
		return;
	uint32 nEffect = m_Find.GetItemData(nItem);
	if (nEffect < CGDBEditSchemaAttribDataEffect::s_aEffects.size())
		sValue = CGDBEditSchemaAttribDataEffect::s_aEffects[nEffect].c_str();
}

void CGDBEditTypeEffectFindDlg::GetReplaceValue(std::wstring& sValue)
{
	int nItem = m_Replace.GetCurSel();
	if (nItem == CB_ERR)
		return;
	uint32 nEffect = m_Replace.GetItemData(nItem);
	if (nEffect < CGDBEditSchemaAttribDataEffect::s_aEffects.size())
		sValue = CGDBEditSchemaAttribDataEffect::s_aEffects[nEffect].c_str();
}

BOOL CGDBEditTypeEffectFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	CRect rc;
	GetClientRect(&rc);
	RepositionControls(rc.Width(), rc.Height());
	PopulateEffects();
	return TRUE;
}
