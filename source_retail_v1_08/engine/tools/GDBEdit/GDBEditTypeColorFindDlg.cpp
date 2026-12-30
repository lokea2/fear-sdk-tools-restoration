#include "stdafx.h"
#include "GDBEditTypeColorFindDlg.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeColorFindDlg, CDialog)
BEGIN_MESSAGE_MAP(CGDBEditTypeColorFindDlg, CDialog)
	ON_WM_SIZE()
	ON_BN_CLICKED(1109, OnFindColor)
	ON_BN_CLICKED(1110, OnReplaceColor)
END_MESSAGE_MAP()

CGDBEditTypeColorFindDlg::CGDBEditTypeColorFindDlg(CWnd* pParent)
	: CDialog(IDD, pParent)
{
}

CGDBEditTypeColorFindDlg::~CGDBEditTypeColorFindDlg()
{
}

BOOL CGDBEditTypeColorFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_FindColor = CMPColor(0, 0, 0, 255);
	m_ReplaceColor = CMPColor(0, 0, 0, 255);
	m_Find.SetWindowText(L"255, 0, 0, 0");
	m_Replace.SetWindowText(L"255, 0, 0, 0");
	return TRUE;
}

void CGDBEditTypeColorFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1109, m_Find);
	DDX_Control(pDX, 1110, m_Replace);
	DDX_Control(pDX, 1111, m_IgnoreAlpha);
}

void CGDBEditTypeColorFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
}

void CGDBEditTypeColorFindDlg::EnableValue(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
	m_IgnoreAlpha.EnableWindow(bEnable);
}

// The find dialog uses the colour dialog of Windows with a template of its own that has
// a field for the alpha value. (The names of the hook and of the statics are ours.)
static UINT s_nColorOK = 0;
static CGDBEditTypeColorFindDlg* s_pColorDlg = NULL;

UINT_PTR CALLBACK CGDBEditTypeColorFindDlg::ColorHook(HWND hDlg, UINT nMsg, WPARAM wParam, LPARAM lParam)
{
	switch (nMsg)
	{
	case WM_INITDIALOG:
	{
		wchar_t szText[30];
		s_pColorDlg = (CGDBEditTypeColorFindDlg*)((CHOOSECOLOR*)lParam)->lCustData;
		s_nColorOK = RegisterWindowMessage(COLOROKSTRING);
		CMPColor Color = s_pColorDlg->m_PickColor;
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%d", Color.GetA());
		::SetDlgItemText(hDlg, 1006, szText);
		::SendDlgItemMessage(hDlg, 1006, EM_LIMITTEXT, 3, 0);
		break;
	}
	case WM_COMMAND:
		if (LOWORD(wParam) == 1006 && HIWORD(wParam) == EN_KILLFOCUS)
		{
			wchar_t szText[30] = { 0 };
			::GetDlgItemText(hDlg, 1006, szText, LTARRAYSIZE(szText) - 1);
			int nAlpha = _wtoi(szText);
			if (nAlpha < 0 || nAlpha > 255)
			{
				nAlpha = min(255, max(0, nAlpha));
				LTSNPrintF(szText, LTARRAYSIZE(szText), L"%d", nAlpha);
				::SetDlgItemText(hDlg, 1006, szText);
			}
		}
		break;
	}
	if (nMsg == s_nColorOK)
	{
		wchar_t szText[30];
		// the fields of the standard dialog: red, green, blue
		::GetDlgItemText(hDlg, 706, szText, LTARRAYSIZE(szText) - 1);
		uint8 nR = (uint8)_wtoi(szText);
		::GetDlgItemText(hDlg, 707, szText, LTARRAYSIZE(szText) - 1);
		uint8 nG = (uint8)_wtoi(szText);
		::GetDlgItemText(hDlg, 708, szText, LTARRAYSIZE(szText) - 1);
		uint8 nB = (uint8)_wtoi(szText);
		::GetDlgItemText(hDlg, 1006, szText, LTARRAYSIZE(szText) - 1);
		uint8 nA = (uint8)_wtoi(szText);
		s_pColorDlg->m_PickColor = CMPColor(nR, nG, nB, nA);
	}
	return 0;
}

void CGDBEditTypeColorFindDlg::OnFindColor()
{
	m_PickColor = m_FindColor;
	CColorDialog dlg(m_PickColor.GetColorRef(), CC_RGBINIT | CC_FULLOPEN | CC_ENABLEHOOK | CC_ENABLETEMPLATE, this);
	dlg.m_cc.lpfnHook = ColorHook;
	dlg.m_cc.hInstance = (HWND)GetModuleHandle(NULL);
	dlg.m_cc.lpTemplateName = MAKEINTRESOURCE(151);
	dlg.m_cc.lCustData = (LPARAM)this;
	if (dlg.DoModal() == IDOK)
	{
		m_FindColor = m_PickColor;
		wchar_t szValue[100];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d, %d, %d, %d", m_PickColor.GetA(), m_PickColor.GetR(), m_PickColor.GetG(), m_PickColor.GetB());
		m_Find.SetWindowText(szValue);
	}
}

void CGDBEditTypeColorFindDlg::OnReplaceColor()
{
	m_PickColor = m_ReplaceColor;
	CColorDialog dlg(m_PickColor.GetColorRef(), CC_RGBINIT | CC_FULLOPEN | CC_ENABLEHOOK | CC_ENABLETEMPLATE, this);
	dlg.m_cc.lpfnHook = ColorHook;
	dlg.m_cc.hInstance = (HWND)GetModuleHandle(NULL);
	dlg.m_cc.lpTemplateName = MAKEINTRESOURCE(151);
	dlg.m_cc.lCustData = (LPARAM)this;
	if (dlg.DoModal() == IDOK)
	{
		m_ReplaceColor = m_PickColor;
		wchar_t szValue[100];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d, %d, %d, %d", m_PickColor.GetA(), m_PickColor.GetR(), m_PickColor.GetG(), m_PickColor.GetB());
		m_Replace.SetWindowText(szValue);
	}
}
