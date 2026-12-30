// Find and replace of Flags. See GDBEditTypeFlagsFindDlg.h about the names.
#include "stdafx.h"
#include "GDBEditTypeFlagsFindDlg.h"
#include "GDBEditTypeFlagsValueActivateDlg.h"
#include "GDBEditSchema.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFlagsFindDlg, CDialog)
CGDBEditTypeFlagsFindDlg::CGDBEditTypeFlagsFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
}

CGDBEditTypeFlagsFindDlg::~CGDBEditTypeFlagsFindDlg()
{
}

void CGDBEditTypeFlagsFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1244, m_Attribute);
	DDX_Control(pDX, 1245, m_Find);
	DDX_Control(pDX, 1246, m_Replace);
	DDX_Control(pDX, 1202, m_AnyValue);
	DDX_Control(pDX, 1247, m_FindActivate);
	DDX_Control(pDX, 1248, m_ReplaceActivate);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeFlagsFindDlg, CDialog)
	ON_BN_CLICKED(1247, OnFindActivate)
	ON_BN_CLICKED(1248, OnReplaceActivate)
	ON_BN_CLICKED(1202, OnAnyValue)
	ON_WM_SIZE()
	ON_CONTROL_RANGE(EN_KILLFOCUS, 1245, 1246, OnEditKillFocus)
END_MESSAGE_MAP()

void CGDBEditTypeFlagsFindDlg::OnFindActivate()
{
	int nItem = m_Attribute.GetCurSel();
	if (nItem <= 0)
		return;
	CGDBEditTypeFlagsFindItem* pItem = (CGDBEditTypeFlagsFindItem*)m_Attribute.GetItemData(nItem);
	if (!pItem)
		return;
	if (!pItem->m_pAttribData)
		return;
	CString sText;
	m_Find.GetWindowText(sText);
	uint32 nFlags = 0;
	swscanf(sText, L"0x%X", &nFlags);
	CGDBEditTypeFlagsValueActivateDlg Dialog(this);
	CGDBEditSchemaAttribDataFlags* pAttribData = pItem->m_pAttribData;
	if (Dialog.DoModal(pAttribData, nFlags) == IDOK)
	{
		wchar_t szText[30];
		uint32 nNewFlags = Dialog.GetFlags();
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"0x%.8X", nNewFlags);
		m_Find.SetWindowText(szText);
	}
}

void CGDBEditTypeFlagsFindDlg::OnReplaceActivate()
{
	int nItem = m_Attribute.GetCurSel();
	if (nItem <= 0)
		return;
	CGDBEditTypeFlagsFindItem* pItem = (CGDBEditTypeFlagsFindItem*)m_Attribute.GetItemData(nItem);
	if (!pItem)
		return;
	if (!pItem->m_pAttribData)
		return;
	CString sText;
	m_Replace.GetWindowText(sText);
	uint32 nFlags = 0;
	swscanf(sText, L"0x%X", &nFlags);
	CGDBEditTypeFlagsValueActivateDlg Dialog(this);
	CGDBEditSchemaAttribDataFlags* pAttribData = pItem->m_pAttribData;
	if (Dialog.DoModal(pAttribData, nFlags) == IDOK)
	{
		wchar_t szText[30];
		uint32 nNewFlags = Dialog.GetFlags();
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"0x%.8X", nNewFlags);
		m_Replace.SetWindowText(szText);
	}
}

void CGDBEditTypeFlagsFindDlg::OnAnyValue()
{
	BOOL bEnable = m_AnyValue.GetCheck() != BST_CHECKED;
	m_Find.EnableWindow(bEnable);
	m_FindActivate.EnableWindow(bEnable);
}

void CGDBEditTypeFlagsFindDlg::MoveButton(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, nWidth - 20, rc.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CGDBEditTypeFlagsFindDlg::ResizeEdit(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, 0, 0, nWidth - rc.left - 22, rc.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}
}

// Gives the text the form 0x00000000
void CGDBEditTypeFlagsFindDlg::OnEditKillFocus(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	if (pEdit)
	{
		CString sText;
		pEdit->GetWindowText(sText);
		uint32 nFlags = 0;
		swscanf(sText, L"0x%X", &nFlags);
		sText.Format(L"0x%.8X", nFlags);
		pEdit->SetWindowText(sText);
	}
}

uint32 CGDBEditTypeFlagsFindDlg::GetFindValue()
{
	CString sText;
	m_Find.GetWindowText(sText);
	uint32 nFlags = 0;
	swscanf(sText, L"0x%X", &nFlags);
	return nFlags;
}

uint32 CGDBEditTypeFlagsFindDlg::GetReplaceValue()
{
	CString sText;
	m_Replace.GetWindowText(sText);
	uint32 nFlags = 0;
	swscanf(sText, L"0x%X", &nFlags);
	return nFlags;
}

CGDBEditSchemaAttribDataFlags* CGDBEditTypeFlagsFindDlg::GetAttribData()
{
	int nItem = m_Attribute.GetCurSel();
	if (nItem <= 0)
		return NULL;
	CGDBEditTypeFlagsFindItem* pItem = (CGDBEditTypeFlagsFindItem*)m_Attribute.GetItemData(nItem);
	if (!pItem)
		return NULL;
	return pItem->m_pAttribData;
}

bool CGDBEditTypeFlagsFindDlg::IsAnyValue()
{
	return m_AnyValue.GetCheck() == BST_CHECKED;
}

void CGDBEditTypeFlagsFindDlg::EnableControls(bool bEnable)
{
	m_FindActivate.EnableWindow(bEnable);
	m_ReplaceActivate.EnableWindow(bEnable);
	m_AnyValue.EnableWindow(bEnable);
	m_Attribute.EnableWindow(bEnable);
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
	if (bEnable)
		OnAnyValue();
}

bool CGDBEditTypeFlagsFindDlg::RepositionControls(int nWidth, int nHeight)
{
	ResizeControl(&m_Attribute, nWidth, nHeight);
	ResizeEdit(&m_Find, nWidth, nHeight);
	ResizeEdit(&m_Replace, nWidth, nHeight);
	MoveButton(&m_FindActivate, nWidth, nHeight);
	MoveButton(&m_ReplaceActivate, nWidth, nHeight);
	return true;
}

void CGDBEditTypeFlagsFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

// An attribute under its schema
struct SFlagsChoice
{
	SFlagsChoice(const wchar_t* szText, CGDBEditSchemaAttribDataFlags* pValue)
	{
		m_sText = szText;
		m_pValue = pValue;
	}
	bool operator<(const SFlagsChoice& Other) const { return LTStrICmp(m_sText.c_str(), Other.m_sText.c_str()) < 0; }
	const wchar_t* GetText() const { return m_sText.c_str(); }
	CGDBEditSchemaAttribDataFlags* GetValue() const { return m_pValue; }

	std::wstring					m_sText;
	CGDBEditSchemaAttribDataFlags*	m_pValue;
};

void CGDBEditTypeFlagsFindDlg::PopulateAttributes()
{
	CGDBEditSchemaAttribDataFlags::TAttribDataList aAttribData = CGDBEditSchemaAttribDataFlags::GetAttribDataList();
	std::vector<SFlagsChoice> aValues;
	for (uint32 i = 0; i < aAttribData.size(); ++i)
	{
		CString sText;
		sText.Format(L"%s", aAttribData[i]->m_pSchema->GetName());
		aValues.push_back(SFlagsChoice(sText, aAttribData[i]));
	}
	std::sort(aValues.begin(), aValues.end());
	for (uint32 i = 0; i < aValues.size(); ++i)
	{
		if (i <= 0 || !LTStrIEquals(aValues[i].GetText(), aValues[i - 1].GetText()))
			m_Attribute.AddString((LPCTSTR)new CGDBEditTypeFlagsFindItem(aValues[i].GetText(), true, NULL));
		m_Attribute.AddString((LPCTSTR)new CGDBEditTypeFlagsFindItem(aValues[i].GetValue()->GetName(), false, aValues[i].GetValue()));
	}
}

BOOL CGDBEditTypeFlagsFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	COMBOBOXINFO Info;
	Info.cbSize = sizeof(Info);
	::GetComboBoxInfo(m_Attribute.m_hWnd, &Info);
	m_AttributeList.SetComboBox(&m_Attribute);
	m_AttributeList.SubclassWindow(Info.hwndList);
	CRect rc;
	GetClientRect(&rc);
	RepositionControls(rc.Width(), rc.Height());
	m_Find.SetWindowText(L"0x00000000");
	m_Replace.SetWindowText(L"0x00000000");
	PopulateAttributes();
	if (m_Attribute.GetCount() <= 0)
	{
		m_FindActivate.EnableWindow(FALSE);
		m_ReplaceActivate.EnableWindow(FALSE);
		m_AnyValue.EnableWindow(FALSE);
		m_Attribute.EnableWindow(FALSE);
		m_Find.EnableWindow(FALSE);
		m_Replace.EnableWindow(FALSE);
	}
	else
		m_Attribute.SetCurSel(1);
	return TRUE;
}
