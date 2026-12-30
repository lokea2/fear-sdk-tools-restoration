// MainToolbar.cpp : implementation of the CMainToolbar class
//

#include "stdafx.h"
#include "resource.h"
#include "MainToolbar.h"
#include "MainFrm.h"
#include "ToolsPlatform.h"

IMPLEMENT_DYNAMIC(CMainToolbar, CComboBoxToolbar)

CMainToolbar::CMainToolbar()
{
}

CMainToolbar::~CMainToolbar()
{
}

BEGIN_MESSAGE_MAP(CMainToolbar, CComboBoxToolbar)
	ON_CBN_SELCHANGE(IDC_PLATFORM, OnSelChange)
END_MESSAGE_MAP()

bool CMainToolbar::CreateControls()
{
	GetToolBarCtrl().SetButtonStructSize(sizeof(TBBUTTON));

	if(!CreateComboBox(&m_ComboBox, IDC_PLATFORM, IDC_PLATFORM_SEPARATOR, ID_EDIT_PASTE, 100))
		return false;

	for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; ++nPlatform)
		m_ComboBox.AddString(GetToolsPlatformName(nPlatform));
	m_ComboBox.SetCurSel(0);
	m_ComboBox.EnableWindow(TRUE);

	m_ToolTip.Create(this, TTS_BALLOON);
	m_ToolTip.SetTitle(1, "Platform");
	m_ToolTip.Activate(TRUE);
	m_ToolTip.SetMaxTipWidth(200);
	m_ToolTip.SetDelayTime(TTDT_AUTOPOP, 10000);
	m_ToolTip.AddTool(&m_ComboBox, "Selecting a platform will cause the views to be refreshed to reflect the resources on that platform.");
	return true;
}

BOOL CMainToolbar::PreTranslateMessage(MSG* pMsg)
{
	if(IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMsg);

	return CComboBoxToolbar::PreTranslateMessage(pMsg);
}

void CMainToolbar::OnSelChange()
{
	CString sText;
	m_ComboBox.GetWindowText(sText);
	((CMainFrame*)AfxGetMainWnd())->SetPlatform(sText);
}
