//------------------------------------------------------------------
// MPColorDialog.cpp
//
// The color dialog of the Monolith tools
// (File name and members reconstructed.)
//------------------------------------------------------------------
// The tooltip structures are the longer ones of Windows 2000 in every tool (the define is found, its place here is our guess)
#define _WIN32_WINNT 0x0500

#include "bdefs.h"
#include "resource.h"
#include "mpcolordialog.h"
#include "ltinteger.h"
#include "ltstrutils.h"

//the template of the dialog, a changed copy of the one from Windows, and its controls
#define IDD_MPCOLORDIALOG				151

//the controls of the dialog from Windows, see colordlg.h
#define COLOR_RED						706
#define COLOR_GREEN						707
#define COLOR_BLUE						708
#define COLOR_ADD						712

#define IDC_COLOR_ALPHA					1006
#define IDC_LOAD_COLORS					9003
#define IDC_SAVE_COLORS					9005
#define IDC_CUSTOM_PALETTE				9039
#define IDC_COLOR_DESCRIPTION			9040

//IDI_LOAD_COLORS and IDI_SAVE_COLORS have other numbers in every tool, see its resource.h

IMPLEMENT_DYNAMIC(CMPColorDialog, CColorDialog)

BEGIN_MESSAGE_MAP(CMPColorDialog, CColorDialog)
END_MESSAGE_MAP()

//the dialog that is open
static HWND				g_hDialog = NULL;
static HWND				g_hToolTip = NULL;
static HHOOK			g_hMessageHook = NULL;
static UINT				g_nColorOKMsg;
static CMPColorDialog*	g_pDialog;

IMPLEMENT_DYNAMIC(CCustomColorPalette, CStatic)

BEGIN_MESSAGE_MAP(CCustomColorPalette, CStatic)
	ON_WM_LBUTTONDOWN()
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	ON_WM_KILLFOCUS()
	ON_WM_SETFOCUS()
	ON_WM_KEYDOWN()
END_MESSAGE_MAP()

CCustomColorPalette::CCustomColorPalette() :
	m_nNumColors(MPCC_NUMCOLORS),
	m_nNumColumns(8),
	m_nSelected(0),
	m_nFocus(0)
{
	m_ShadowPen.CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DSHADOW));
	m_DarkShadowPen.CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DDKSHADOW));
	m_HilightPen.CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DHILIGHT));
	m_LightPen.CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DLIGHT));

	for(int nColor = 0; nColor < m_nNumColors; nColor++)
	{
		m_Colors[nColor] = CMPColor(255, 255, 255, 255);
	}
}

CCustomColorPalette::~CCustomColorPalette()
{
}

bool CCustomColorPalette::GetColorRect(int nColor, RECT& rcColor) const
{
	if((nColor < m_nNumColors) && (nColor >= 0))
	{
		rcColor.left	= (nColor % m_nNumColumns) * 25 + 3;
		rcColor.top		= (nColor / m_nNumColumns) * 22 + 3;
		rcColor.right	= rcColor.left + 20;
		rcColor.bottom	= rcColor.top + 17;
		return true;
	}

	return false;
}

void CCustomColorPalette::OnLButtonDown(UINT nFlags, CPoint point)
{
	for(int nColor = 0; nColor < m_nNumColors; nColor++)
	{
		RECT rcColor;
		GetColorRect(nColor, rcColor);

		if(PtInRect(&rcColor, point))
		{
			bool bRedraw = false;

			SetFocus();

			if(m_nFocus != nColor)
			{
				m_nFocus = nColor;
				if(GetParent())
					GetParent()->SendMessage(MPCPM_FOCUSCHANGED, m_nFocus);
				bRedraw = true;
			}

			if(m_nSelected != nColor)
			{
				m_nSelected = nColor;
				bRedraw = true;
				if(GetParent())
					GetParent()->SendMessage(MPCPM_SELCHANGED, m_nSelected);
			}

			//with the control key only the selection changes
			if(!(GetAsyncKeyState(VK_CONTROL) & 0x8000))
				NotifyColor();

			if(bRedraw)
				Invalidate();

			break;
		}
	}

	CStatic::OnLButtonDown(nFlags, point);
}

void CCustomColorPalette::DrawColor(HDC hDC, int nColor)
{
	RECT rcColor;
	GetColorRect(nColor, rcColor);

	//the border
	HGDIOBJ hOldPen = SelectObject(hDC, (HPEN)m_ShadowPen);
	MoveToEx(hDC, rcColor.left, rcColor.top, NULL);
	LineTo(hDC, rcColor.right - 1, rcColor.top);
	MoveToEx(hDC, rcColor.left, rcColor.top, NULL);
	LineTo(hDC, rcColor.left, rcColor.bottom - 1);

	SelectObject(hDC, (HPEN)m_DarkShadowPen);
	MoveToEx(hDC, rcColor.left + 1, rcColor.top + 1, NULL);
	LineTo(hDC, rcColor.right - 2, rcColor.top + 1);
	MoveToEx(hDC, rcColor.left + 1, rcColor.top + 1, NULL);
	LineTo(hDC, rcColor.left + 1, rcColor.bottom - 2);

	SelectObject(hDC, (HPEN)m_HilightPen);
	MoveToEx(hDC, rcColor.right - 1, rcColor.bottom - 1, NULL);
	LineTo(hDC, rcColor.left - 1, rcColor.bottom - 1);
	MoveToEx(hDC, rcColor.right - 1, rcColor.bottom - 1, NULL);
	LineTo(hDC, rcColor.right - 1, rcColor.top - 1);

	SelectObject(hDC, (HPEN)m_LightPen);
	MoveToEx(hDC, rcColor.right - 2, rcColor.bottom - 2, NULL);
	LineTo(hDC, rcColor.left + 2, rcColor.bottom - 2);
	MoveToEx(hDC, rcColor.right - 2, rcColor.bottom - 2, NULL);
	LineTo(hDC, rcColor.right - 2, rcColor.top + 2);

	SelectObject(hDC, hOldPen);

	//the color
	RECT rcFill = rcColor;
	InflateRect(&rcFill, -2, -2);

	CBrush Brush(m_Colors[nColor].GetColorRef());
	FillRect(hDC, &rcFill, Brush);

	//the frame of the selected one
	if(m_nSelected == nColor)
	{
		HGDIOBJ hPrevPen	= SelectObject(hDC, GetStockObject(BLACK_PEN));
		HGDIOBJ hPrevBrush	= SelectObject(hDC, GetStockObject(NULL_BRUSH));

		Rectangle(hDC, rcColor.left - 1, rcColor.top - 1, rcColor.right + 1, rcColor.bottom + 1);

		SelectObject(hDC, hPrevBrush);
		SelectObject(hDC, hPrevPen);
	}

	HWND hWnd = m_hWnd;
	if((::GetFocus() == hWnd) && (m_nFocus == nColor))
	{
		RECT rcFocus = rcColor;
		InflateRect(&rcFocus, 3, 3);
		DrawFocusRect(hDC, &rcFocus);
	}
}

BOOL CCustomColorPalette::OnEraseBkgnd(CDC* pDC)
{
	return TRUE;
}

void CCustomColorPalette::OnPaint()
{
	CPaintDC dc(this);

	HDC hDC = m_Surface.GetDC();

	CRect rcClient(0, 0, m_Surface.GetBitmap().bmWidth, m_Surface.GetBitmap().bmHeight);
	FillRect(hDC, &rcClient, GetSysColorBrush(COLOR_3DFACE));

	for(int nColor = 0; nColor < m_nNumColors; nColor++)
	{
		DrawColor(hDC, nColor);
	}

	BitBlt(dc.m_hDC, 0, 0, rcClient.Width(), rcClient.Height(), m_Surface.GetDC(), 0, 0, SRCCOPY);
}

void CCustomColorPalette::OnKillFocus(CWnd* pNewWnd)
{
	CStatic::OnKillFocus(pNewWnd);
	Invalidate();
}

void CCustomColorPalette::OnSetFocus(CWnd* pOldWnd)
{
	CStatic::OnSetFocus(pOldWnd);
	Invalidate();
}

void CCustomColorPalette::NotifyColor()
{
	HWND hParent = ::GetParent(GetSafeHwnd());
	::SendMessage(hParent, MPCPM_COLORCHANGED, 0, (LPARAM)&m_Colors[m_nSelected]);
}

void CCustomColorPalette::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	switch(nChar)
	{
	case VK_UP:
		if((m_nFocus / m_nNumColumns) > 0)
		{
			m_nFocus -= m_nNumColumns;
			if(GetParent())
				GetParent()->SendMessage(MPCPM_FOCUSCHANGED, m_nFocus);
			Invalidate();
		}
		break;

	case VK_DOWN:
		if((m_nFocus / m_nNumColumns) + 1 < (m_nNumColors / m_nNumColumns))
		{
			m_nFocus += m_nNumColumns;
			if(GetParent())
				GetParent()->SendMessage(MPCPM_FOCUSCHANGED, m_nFocus);
			Invalidate();
		}
		break;

	case VK_LEFT:
		if((m_nFocus % m_nNumColumns) > 0)
		{
			m_nFocus--;
			if(GetParent())
				GetParent()->SendMessage(MPCPM_FOCUSCHANGED, m_nFocus);
			Invalidate();
		}
		break;

	case VK_RIGHT:
		if((m_nFocus % m_nNumColumns) + 1 < m_nNumColumns)
		{
			m_nFocus++;
			if(GetParent())
				GetParent()->SendMessage(MPCPM_FOCUSCHANGED, m_nFocus);
			Invalidate();
		}
		break;

	case VK_SPACE:
		if(m_nFocus != m_nSelected)
		{
			m_nSelected = m_nFocus;
			if(GetParent())
				GetParent()->SendMessage(MPCPM_SELCHANGED, m_nSelected);
			Invalidate();

			if(!(GetAsyncKeyState(VK_CONTROL) & 0x8000))
				NotifyColor();
		}
		break;

	case VK_DELETE:
		m_Colors[m_nFocus] = CMPColor(255, 255, 255, 255);
		if(m_nFocus == m_nSelected)
			NotifyColor();
		if(GetParent())
			GetParent()->SendMessage(MPCPM_COLORDELETED, m_nFocus);
		Invalidate();
		break;
	}

	CStatic::OnKeyDown(nChar, nRepCnt, nFlags);
}

void CCustomColorPalette::SetCurrentColor(const CMPColor& Color)
{
	m_Colors[m_nSelected] = Color;
	Invalidate();
}

void CCustomColorPalette::SaveToFile(LPCTSTR pszFilename)
{
	CString sKey;
	CString sValue;

	for(int nColor = 0; nColor < MPCC_NUMCOLORS; nColor++)
	{
		sKey.Format(_T("Color%.2d"), nColor);

		CMPColor Color = m_Colors[nColor];
		sValue.Format(_T("%3d, %3d, %3d, %3d"), Color.GetR(), Color.GetG(), Color.GetB(), Color.GetA());

		WritePrivateProfileString(_T("Colors"), sKey, sValue, pszFilename);
	}
}

void CCustomColorPalette::LoadFromFile(LPCTSTR pszFilename)
{
	CString sKey;

	for(int nColor = 0; nColor < MPCC_NUMCOLORS; nColor++)
	{
		sKey.Format(_T("Color%.2d"), nColor);

		TCHAR szValue[128];
		GetPrivateProfileString(_T("Colors"), sKey, _T("255, 255, 255, 255"), szValue, LTARRAYSIZE(szValue), pszFilename);

		int nR = 255, nG = 255, nB = 255, nA = 255;
		_stscanf(szValue, _T("%d, %d, %d, %d"), &nR, &nG, &nB, &nA);

		m_Colors[nColor] = CMPColor(nR, nG, nB, nA);
	}

	Invalidate();
	NotifyColor();
}

void CCustomColorPalette::SaveToRegistry()
{
	if(!AfxGetApp())
		return;

	for(uint32 nColor = 0; nColor < MPCC_NUMCOLORS; nColor++)
	{
		CMPColor Color = m_Colors[nColor];

		TCHAR szKey[32];
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), _T("Color%.2d"), nColor);

		TCHAR szValue[128];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), _T("%3d, %3d, %3d, %3d"), Color.GetR(), Color.GetG(), Color.GetB(), Color.GetA());

		AfxGetApp()->WriteProfileString(_T("Custom Colors"), szKey, szValue);
	}
}

void CCustomColorPalette::LoadFromRegistry()
{
	if(!AfxGetApp())
		return;

	for(uint32 nColor = 0; nColor < MPCC_NUMCOLORS; nColor++)
	{
		int nR = 255, nG = 255, nB = 255, nA = 255;

		TCHAR szKey[32];
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), _T("Color%.2d"), nColor);

		CString sValue = AfxGetApp()->GetProfileString(_T("Custom Colors"), szKey);
		_stscanf(sValue, _T("%d, %d, %d, %d"), &nR, &nG, &nB, &nA);

		m_Colors[nColor] = CMPColor(nR, nG, nB, nA);
	}
}

void CCustomColorPalette::PreSubclassWindow()
{
	RECT rcClient;
	GetClientRect(&rcClient);
	m_Surface.Create(rcClient.right - rcClient.left, rcClient.bottom - rcClient.top, 32);

	CStatic::PreSubclassWindow();
}

CMPColorDialog::CMPColorDialog(CMPColor clrInit, DWORD dwFlags, CWnd* pParentWnd) :
	CColorDialog(clrInit.GetColorRef(), dwFlags & ~MPCC_USEALPHA, pParentWnd)
{
	m_cc.lpfnHook		= DialogHook;
	m_cc.hInstance		= (HWND)AfxGetResourceHandle();
	m_cc.lpTemplateName	= MAKEINTRESOURCE(IDD_MPCOLORDIALOG);
	m_cc.lCustData		= (LPARAM)this;
	m_cc.Flags			|= CC_ENABLEHOOK | CC_ENABLETEMPLATE;

	m_nCurrColor		= 0;
	m_Color				= clrInit;

	if(!(dwFlags & MPCC_USEALPHA))
		m_Color.SetA(255);
}

CMPColorDialog::~CMPColorDialog()
{
}

bool CMPColorDialog::LoadCustomColors()
{
	if(AfxGetApp())
	{
		m_Palette.LoadFromRegistry();

		CString sKey;
		CString sDescription;
		for(uint32 nColor = 0; nColor < MPCC_NUMCOLORS; nColor++)
		{
			sKey.Format(_T("DescriptionColor%.2d"), nColor);
			sDescription = AfxGetApp()->GetProfileString(_T("Custom Colors"), sKey, _T(""));
			m_sDescriptions[nColor] = sDescription;
		}

		if(g_hDialog)
			::SetDlgItemText(g_hDialog, IDC_COLOR_DESCRIPTION, m_sDescriptions[m_nCurrColor]);
	}

	return true;
}

bool CMPColorDialog::SaveCustomColors()
{
	if(AfxGetApp())
	{
		m_Palette.SaveToRegistry();

		CString sKey;
		for(uint32 nColor = 0; nColor < MPCC_NUMCOLORS; nColor++)
		{
			sKey.Format(_T("DescriptionColor%.2d"), nColor);
			AfxGetApp()->WriteProfileString(_T("Custom Colors"), sKey, m_sDescriptions[nColor]);
		}
	}

	return true;
}

//Passes the messages of the controls to the tooltip, and the arrow keys to the palette
static LRESULT CALLBACK GetMessageHook(int nCode, WPARAM wParam, LPARAM lParam)
{
	MSG* pMsg = (MSG*)lParam;

	if((nCode < 0) || !::IsChild(g_hDialog, pMsg->hwnd))
		return CallNextHookEx(g_hMessageHook, nCode, wParam, lParam);

	switch(pMsg->message)
	{
	case WM_MOUSEMOVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
		if(g_hToolTip)
		{
			MSG Msg = { 0 };
			Msg.lParam	= pMsg->lParam;
			Msg.wParam	= pMsg->wParam;
			Msg.message	= pMsg->message;
			Msg.hwnd	= pMsg->hwnd;
			::SendMessage(g_hToolTip, TTM_RELAYEVENT, 0, (LPARAM)&Msg);
		}
		break;

	case WM_KEYDOWN:
		if((pMsg->wParam >= VK_LEFT) && (pMsg->wParam <= VK_DOWN))
		{
			if(g_hDialog && (GetFocus() == ::GetDlgItem(g_hDialog, IDC_CUSTOM_PALETTE)))
				::SendDlgItemMessage(g_hDialog, IDC_CUSTOM_PALETTE, WM_KEYDOWN, pMsg->wParam, pMsg->lParam);
		}
		break;
	}

	return CallNextHookEx(g_hMessageHook, nCode, wParam, lParam);
}

static const TCHAR g_szFilter[] = _T("Custom Color Palettes (*.ccp)|*.ccp|All Files (*.*)|*.*||");

void CMPColorDialog::OnLoadColors()
{
	CFileDialog Dlg(TRUE, _T(".ccp"), NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_EXPLORER | OFN_ENABLESIZING, g_szFilter, NULL);
	if(Dlg.DoModal() == IDOK)
	{
		m_Palette.LoadFromFile(Dlg.GetPathName());

		CString sKey;
		for(uint32 nColor = 0; nColor < MPCC_NUMCOLORS; nColor++)
		{
			sKey.Format(_T("Color%.2d"), nColor);

			TCHAR szDescription[256];
			GetPrivateProfileString(_T("Description"), sKey, _T(""), szDescription, LTARRAYSIZE(szDescription), Dlg.GetPathName());
			m_sDescriptions[nColor] = szDescription;
		}

		::SetDlgItemText(g_hDialog, IDC_COLOR_DESCRIPTION, m_sDescriptions[m_nCurrColor]);
	}
}

void CMPColorDialog::OnSaveColors()
{
	CFileDialog Dlg(FALSE, _T(".ccp"), NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_EXPLORER | OFN_ENABLESIZING, g_szFilter, NULL);
	if(Dlg.DoModal() == IDOK)
	{
		m_Palette.SaveToFile(Dlg.GetPathName());

		CString sKey;
		for(uint32 nColor = 0; nColor < MPCC_NUMCOLORS; nColor++)
		{
			sKey.Format(_T("Color%.2d"), nColor);
			WritePrivateProfileString(_T("Description"), sKey, m_sDescriptions[nColor], Dlg.GetPathName());
		}
	}
}

UINT_PTR CALLBACK CMPColorDialog::DialogHook(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch(uMsg)
	{
	case WM_INITDIALOG:
		{
			g_pDialog = (CMPColorDialog*)((CHOOSECOLOR*)lParam)->lCustData;
			g_hDialog = hDlg;

			g_pDialog->LoadCustomColors();
			g_pDialog->m_Palette.SubclassDlgItem(IDC_CUSTOM_PALETTE, CWnd::FromHandle(hDlg));

			g_hToolTip = CreateWindowEx(0, TOOLTIPS_CLASS, NULL, TTS_ALWAYSTIP, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
										hDlg, NULL, AfxGetResourceHandle(), NULL);

			HWND hDescription = ::GetDlgItem(hDlg, IDC_COLOR_DESCRIPTION);
			if(hDescription)
			{
				RECT rcDescription;
				::GetWindowRect(hDescription, &rcDescription);
				::ScreenToClient(hDlg, (POINT*)&rcDescription.left);
				::ScreenToClient(hDlg, (POINT*)&rcDescription.right);
				::SetWindowPos(hDescription, NULL, 9, rcDescription.top, 195, rcDescription.bottom - rcDescription.top, SWP_NOZORDER);
			}

			TOOLINFO Info = { 0 };
			Info.cbSize		= sizeof(Info);
			Info.uFlags		= TTF_IDISHWND;
			Info.hwnd		= hDlg;
			Info.hinst		= NULL;

			Info.uId		= (UINT_PTR)::GetDlgItem(hDlg, IDC_LOAD_COLORS);
			Info.lpszText	= _T("Load Custom Colors");
			::SendMessage(g_hToolTip, TTM_ADDTOOL, 0, (LPARAM)&Info);

			Info.uId		= (UINT_PTR)::GetDlgItem(hDlg, IDC_SAVE_COLORS);
			Info.lpszText	= _T("Save Custom Colors");
			::SendMessage(g_hToolTip, TTM_ADDTOOL, 0, (LPARAM)&Info);

			g_hMessageHook = SetWindowsHookEx(WH_GETMESSAGE, GetMessageHook, NULL, GetCurrentThreadId());

			//center the dialog
			CRect rcDialog;
			CRect rcParent;
			::GetWindowRect(hDlg, &rcDialog);
			::GetWindowRect(::GetParent(hDlg), &rcParent);
			::SetWindowPos(hDlg, NULL,
						rcParent.left + ((rcParent.right - rcParent.left) - (rcDialog.right - rcDialog.left)) / 2,
						rcParent.top + ((rcParent.bottom - rcParent.top) - (rcDialog.bottom - rcDialog.top)) / 2,
						0, 0, SWP_NOSIZE | SWP_NOZORDER);

			g_nColorOKMsg = RegisterWindowMessage(COLOROKSTRING);

			::SendDlgItemMessage(hDlg, IDC_LOAD_COLORS, BM_SETIMAGE, IMAGE_ICON, (LPARAM)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_LOAD_COLORS), IMAGE_ICON, 16, 16, 0));
			::SendDlgItemMessage(hDlg, IDC_SAVE_COLORS, BM_SETIMAGE, IMAGE_ICON, (LPARAM)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_SAVE_COLORS), IMAGE_ICON, 16, 16, 0));

			::SetDlgItemText(hDlg, IDC_COLOR_DESCRIPTION, g_pDialog->m_sDescriptions[g_pDialog->m_nCurrColor]);

			TCHAR szAlpha[32];
			LTSNPrintF(szAlpha, LTARRAYSIZE(szAlpha), _T("%d"), g_pDialog->GetMPColor().GetA());
			::SetDlgItemText(hDlg, IDC_COLOR_ALPHA, szAlpha);
			::SendDlgItemMessage(hDlg, IDC_COLOR_ALPHA, EM_LIMITTEXT, 3, 0);
		}
		break;

	case WM_DESTROY:
		if(g_hToolTip)
		{
			::DestroyWindow(g_hToolTip);
			g_hToolTip = NULL;
		}
		if(g_hMessageHook)
		{
			UnhookWindowsHookEx(g_hMessageHook);
			g_hMessageHook = NULL;
		}
		break;

	case WM_CTLCOLOREDIT:
		if((HWND)lParam == ::GetDlgItem(hDlg, IDC_COLOR_DESCRIPTION))
		{
			SetBkColor((HDC)wParam, GetSysColor(COLOR_INFOBK));
			SetTextColor((HDC)wParam, GetSysColor(COLOR_INFOTEXT));
			return (UINT_PTR)GetSysColorBrush(COLOR_INFOBK);
		}
		break;

	case WM_COMMAND:
		switch(LOWORD(wParam))
		{
		case IDC_COLOR_ALPHA:
			if(HIWORD(wParam) == EN_KILLFOCUS)
			{
				TCHAR szAlpha[32];
				::GetDlgItemText(hDlg, LOWORD(wParam), szAlpha, LTARRAYSIZE(szAlpha));
				szAlpha[LTARRAYSIZE(szAlpha) - 1] = '\0';

				int nAlpha = _ttoi(szAlpha);
				if((nAlpha < 0) || (nAlpha > 255))
				{
					nAlpha = min(255, max(0, nAlpha));
					LTSNPrintF(szAlpha, LTARRAYSIZE(szAlpha), _T("%d"), nAlpha);
					::SetDlgItemText(hDlg, LOWORD(wParam), szAlpha);
				}
			}
			break;

		case COLOR_ADD:
			{
				TCHAR szValue[64];
				CMPColor Color;

				szValue[0] = '\0';
				::GetDlgItemText(hDlg, COLOR_RED, szValue, LTARRAYSIZE(szValue));
				Color.SetR(_ttoi(szValue));

				szValue[0] = '\0';
				::GetDlgItemText(hDlg, COLOR_GREEN, szValue, LTARRAYSIZE(szValue));
				Color.SetG(_ttoi(szValue));

				szValue[0] = '\0';
				::GetDlgItemText(hDlg, COLOR_BLUE, szValue, LTARRAYSIZE(szValue));
				Color.SetB(_ttoi(szValue));

				szValue[0] = '\0';
				::GetDlgItemText(hDlg, IDC_COLOR_ALPHA, szValue, LTARRAYSIZE(szValue));
				Color.SetA(_ttoi(szValue));

				g_pDialog->m_Palette.SetCurrentColor(Color);
			}
			break;

		case IDC_LOAD_COLORS:
			if(g_pDialog)
				g_pDialog->OnLoadColors();
			break;

		case IDC_SAVE_COLORS:
			if(g_pDialog)
				g_pDialog->OnSaveColors();
			break;

		case IDC_COLOR_DESCRIPTION:
			if(HIWORD(wParam) == EN_KILLFOCUS)
			{
				TCHAR szDescription[256];
				::GetDlgItemText(hDlg, LOWORD(wParam), szDescription, LTARRAYSIZE(szDescription));
				szDescription[LTARRAYSIZE(szDescription) - 1] = '\0';
				g_pDialog->m_sDescriptions[g_pDialog->m_nCurrColor] = szDescription;
			}
			break;
		}
		break;

	case MPCPM_COLORCHANGED:
		{
			static UINT s_nSetRGBMsg = RegisterWindowMessage(SETRGBSTRING);

			const CMPColor* pColor = (const CMPColor*)lParam;
			if(pColor)
			{
				::SendMessage(hDlg, s_nSetRGBMsg, 0, pColor->GetColorRef());

				TCHAR szAlpha[32];
				int nAlpha = pColor->GetA();
				LTSNPrintF(szAlpha, LTARRAYSIZE(szAlpha), _T("%d"), min(255, nAlpha));
				::SetDlgItemText(hDlg, IDC_COLOR_ALPHA, szAlpha);
			}
		}
		break;

	case MPCPM_SELCHANGED:
		if(((int)wParam >= 0) && (wParam < MPCC_NUMCOLORS))
		{
			g_pDialog->m_nCurrColor = wParam;
			::SetDlgItemText(hDlg, IDC_COLOR_DESCRIPTION, g_pDialog->m_sDescriptions[g_pDialog->m_nCurrColor]);
		}
		break;

	case MPCPM_COLORDELETED:
		if(((int)wParam >= 0) && (wParam < MPCC_NUMCOLORS))
		{
			g_pDialog->m_sDescriptions[wParam].Empty();
			if(g_pDialog->m_nCurrColor == wParam)
				::SetDlgItemText(hDlg, IDC_COLOR_DESCRIPTION, g_pDialog->m_sDescriptions[g_pDialog->m_nCurrColor]);
		}
		break;
	}

	//the user closed the dialog with a color
	if(uMsg == g_nColorOKMsg)
	{
		TCHAR szValue[32];

		::GetDlgItemText(hDlg, COLOR_RED, szValue, LTARRAYSIZE(szValue) - 1);
		g_pDialog->m_Color.SetR((uint8)_ttoi(szValue));
		::GetDlgItemText(hDlg, COLOR_GREEN, szValue, LTARRAYSIZE(szValue) - 1);
		g_pDialog->m_Color.SetG((uint8)_ttoi(szValue));
		::GetDlgItemText(hDlg, COLOR_BLUE, szValue, LTARRAYSIZE(szValue) - 1);
		g_pDialog->m_Color.SetB((uint8)_ttoi(szValue));
		::GetDlgItemText(hDlg, IDC_COLOR_ALPHA, szValue, LTARRAYSIZE(szValue) - 1);
		g_pDialog->m_Color.SetA((uint8)_ttoi(szValue));

		g_pDialog->SaveCustomColors();
	}

	return 0;
}
