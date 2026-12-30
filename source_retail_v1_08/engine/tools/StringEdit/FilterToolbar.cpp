#include "stdafx.h"
#include "resource.h"
#include "FilterToolbar.h"
#include "StringEditDoc.h"
#include "ltassert.h"

IMPLEMENT_DYNAMIC(CFilterToolbar, CComboBoxToolbar)

CFilterToolbar::CFilterToolbar()
{
	m_pDoc = NULL;
}

CFilterToolbar::~CFilterToolbar()
{
}

BEGIN_MESSAGE_MAP(CFilterToolbar, CComboBoxToolbar)
	ON_CBN_SELCHANGE(1000, OnSelChange)
END_MESSAGE_MAP()

bool CFilterToolbar::CreateControls()
{
	GetToolBarCtrl().SetButtonStructSize(sizeof(TBBUTTON));

	if(!CreateComboBox(&m_ComboBox, 1000, 1001, ID_MODIFY_FILTERS, 200))
		return false;

	m_ComboBox.AddString(L"[none]");
	m_ComboBox.SetCurSel(0);
	m_ComboBox.EnableWindow(TRUE);

	m_ToolTip.Create(this, TTS_BALLOON);
	m_ToolTip.SetTitle(1, L"Filter");
	m_ToolTip.Activate(TRUE);
	m_ToolTip.SetMaxTipWidth(200);
	m_ToolTip.SetDelayTime(TTDT_AUTOPOP, 10000);
	m_ToolTip.AddTool(&m_ComboBox, L"Selecting a filter will filter out strings that do not match the filter criteria from the string table.");
	return true;
}

BOOL CFilterToolbar::PreTranslateMessage(MSG* pMsg)
{
	if(IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMsg);

	return CComboBoxToolbar::PreTranslateMessage(pMsg);
}

bool CFilterToolbar::Update(CStringEditDoc* pDoc)
{
	if(!pDoc)
	{
#line 75
		LTASSERT(pDoc, "CFilterToolbar::Update");
		return false;
	}

	m_pDoc = pDoc;

	CString sText;
	m_ComboBox.GetWindowText(sText);
	m_ComboBox.ResetContent();
	m_ComboBox.AddString(L"[none]");

	int nSelection = 0;
	for(uint32 nFilter = 0; nFilter < pDoc->m_Filters.size(); nFilter++)
	{
		int nIndex = m_ComboBox.AddString(pDoc->m_Filters[nFilter].m_sName);
		if(LTStrIEquals((const wchar_t*)sText, (const wchar_t*)pDoc->m_Filters[nFilter].m_sName))
			nSelection = nIndex;
	}

	if(m_ComboBox.GetCount() > 0)
	{
		m_ComboBox.SetCurSel(nSelection);
		m_ComboBox.EnableWindow(TRUE);
	}
	else
	{
		m_ComboBox.EnableWindow(FALSE);
	}

	return true;
}

void CFilterToolbar::OnSelChange()
{
	if(!m_pDoc)
		return;

	CString sText;
	m_ComboBox.GetWindowText(sText);
	m_pDoc->SetFilter(sText);
}
