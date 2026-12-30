// SettingsGeneralDlg.cpp: the page with the general settings
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "SettingsGeneralDlg.h"

IMPLEMENT_DYNAMIC(CSettingsGeneralDlg, CPropertyPage)

CSettingsGeneralDlg::CSettingsGeneralDlg()
	: CPropertyPage(CSettingsGeneralDlg::IDD)
{
	AfxInitRichEdit2();

	m_pPSP->dwFlags &= ~PSP_HASHELP;
	m_BackgroundColor = 0;
}

CSettingsGeneralDlg::~CSettingsGeneralDlg()
{
}

void CSettingsGeneralDlg::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_FOV_SLIDER, m_FOVSlider);
	DDX_Control(pDX, IDC_BACKGROUND_TEXT, m_BackgroundText);
	DDX_Control(pDX, IDC_CONFIRM_LOAD, m_ConfirmLoad);
	DDX_Control(pDX, IDC_LOAD_LAST_MODEL, m_LoadLastModel);
	DDX_Control(pDX, IDC_BACKGROUND_COLOR, m_BackgroundWnd);
}

BEGIN_MESSAGE_MAP(CSettingsGeneralDlg, CPropertyPage)
	ON_WM_CTLCOLOR()
	ON_NOTIFY(TTN_SHOW, 0, OnToolTipShow)
	ON_BN_CLICKED(IDC_BACKGROUND_COLOR, OnStnClickedBackgroundColor)
	ON_CONTROL_RANGE(BN_CLICKED, IDC_CONFIRM_LOAD, IDC_LOAD_LAST_MODEL, OnBnClicked)
	ON_WM_VSCROLL()
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

HBRUSH CSettingsGeneralDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	switch (nCtlColor)
	{
	case CTLCOLOR_STATIC:
		switch (pWnd->GetDlgCtrlID())
		{
		case IDC_BACKGROUND_COLOR:
			return m_BackgroundBrush;
		}
		break;
	}

	return CPropertyPage::OnCtlColor(pDC, pWnd, nCtlColor);
}

BOOL CSettingsGeneralDlg::PreTranslateMessage(MSG* pMsg)
{
	if (::IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMsg);

	return CPropertyPage::PreTranslateMessage(pMsg);
}

void CSettingsGeneralDlg::LoadSettings()
{
	if (theApp.GetProfileInt("Options", "confirm_load", 1))
		m_ConfirmLoad.SetCheck(BST_CHECKED);

	if (theApp.GetProfileInt("Options", "load_last_model", 0))
		m_LoadLastModel.SetCheck(BST_CHECKED);

	BYTE* pData = NULL;
	UINT nSize = 0;
	if (theApp.GetProfileBinary("Render", "bgColor", &pData, &nSize) && (nSize >= sizeof(float) * 3))
	{
		float* pColor = (float*)pData;
		m_BackgroundColor = RGB(pColor[0] * 255.0f, pColor[1] * 255.0f, pColor[2] * 255.0f);
		delete [] pData;
	}

	CString sFOV = theApp.GetProfileString("Render", "FOV", "0.0");

	float fFOV = 0.0f;
	sscanf(sFOV, "%f", &fFOV);
	m_FOVSlider.SetPos((int)fFOV);
}

bool CSettingsGeneralDlg::GetRichEditText(CWnd& Wnd, std::wstring& sText)
{
	GETTEXTLENGTHEX TextLength;
	TextLength.flags = GTL_DEFAULT;
	TextLength.codepage = 1200;
	int nLength = (int)Wnd.SendMessage(EM_GETTEXTLENGTHEX, (WPARAM)&TextLength, 0);

	wchar_t* pszText = new wchar_t[nLength + 1];
	if (!pszText)
		return false;

	GETTEXTEX Text = { 0 };
	Text.cb = (nLength + 1) * sizeof(wchar_t);
	Text.flags = GT_DEFAULT;
	Text.codepage = 1200;
	Wnd.SendMessage(EM_GETTEXTEX, (WPARAM)&Text, (LPARAM)pszText);

	sText = pszText;
	delete [] pszText;
	return true;
}

void CSettingsGeneralDlg::SaveSettings()
{
	theApp.WriteProfileInt("Options", "load_last_model", m_LoadLastModel.GetCheck() == BST_CHECKED);
	theApp.WriteProfileInt("Options", "confirm_load", m_ConfirmLoad.GetCheck() == BST_CHECKED);

	float fColor[3];
	fColor[0] = GetRValue(m_BackgroundColor) / 255.0f;
	fColor[1] = GetGValue(m_BackgroundColor) / 255.0f;
	fColor[2] = GetBValue(m_BackgroundColor) / 255.0f;
	theApp.WriteProfileBinary("Render", "bgColor", (BYTE*)fColor, sizeof(fColor));

	float fFOV = (float)m_FOVSlider.GetPos();
	CString sFOV;
	sFOV.Format("%f", fFOV);
	theApp.WriteProfileString("Render", "FOV", sFOV);
}

void CSettingsGeneralDlg::OnToolTipShow(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	SetForegroundWindow();
}

BOOL CSettingsGeneralDlg::OnInitDialog()
{
	CPropertyPage::OnInitDialog();

	m_FOVSlider.SetRange(0, 90);
	m_FOVSlider.SetTicFreq(9);

	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_ConfirmLoad, "Requires the user to hit the OK button after loading a model");
	m_ToolTip.AddTool(&m_LoadLastModel, "Opens the last model when ModelEdit starts");

	LoadSettings();

	CString sText;
	sText.Format("RGB: %d, %d, %d", GetRValue(m_BackgroundColor), GetGValue(m_BackgroundColor), GetBValue(m_BackgroundColor));
	m_BackgroundText.SetWindowText(sText);

	m_BackgroundBrush.CreateSolidBrush(m_BackgroundColor);

	return TRUE;
}

BOOL CSettingsGeneralDlg::OnApply()
{
	SaveSettings();
	theApp.CallSettingsCallbacks(CModelEditApp::eSettingsMsg_Changed, 0);

	return CPropertyPage::OnApply();
}

void CSettingsGeneralDlg::OnStnClickedBackgroundColor()
{
	CColorDialog dlg(m_BackgroundColor, CC_FULLOPEN);
	if (dlg.DoModal() == IDOK)
	{
		m_BackgroundColor = dlg.GetColor();

		m_BackgroundBrush.DeleteObject();
		m_BackgroundBrush.CreateSolidBrush(m_BackgroundColor);
		m_BackgroundWnd.Invalidate();

		CString sText;
		sText.Format("RGB: %d, %d, %d", GetRValue(m_BackgroundColor), GetGValue(m_BackgroundColor), GetBValue(m_BackgroundColor));
		m_BackgroundText.SetWindowText(sText);

		SetModified();
	}
}

void CSettingsGeneralDlg::OnBnClicked(UINT nID)
{
	SetModified();
}

void CSettingsGeneralDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	SetModified();
}

void CSettingsGeneralDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	SetModified();
}
