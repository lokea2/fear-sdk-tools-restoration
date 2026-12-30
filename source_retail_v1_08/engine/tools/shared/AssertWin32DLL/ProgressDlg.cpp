#include "stdafx.h"
#include <stdio.h>
#include <shlwapi.h>
#include <shellapi.h>
#include "ProgressDlg.h"
#include "AssertDlg.h"
#include "resource.h"

CProgressDlg::CProgressDlg(HWND hParent)
	: m_hParent(hParent), m_hFont(NULL), m_hIcon(NULL), m_nResult(-1)
{
	InitCommonControls();
}

CProgressDlg::~CProgressDlg()
{
	if (IsWindow(m_hDlg))
		DestroyWindow(m_hDlg);
}

BOOL CProgressDlg::OnInitDialog()
{
	SetWindowLong(GetDlgItem(m_hDlg, IDC_BACKGROUND), GWL_STYLE, GetWindowLong(GetDlgItem(m_hDlg, IDC_BACKGROUND), GWL_STYLE) | WS_CLIPSIBLINGS);
	SetWindowPos(GetDlgItem(m_hDlg, IDC_BACKGROUND), HWND_BOTTOM, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	SetDlgItemText(m_hDlg, IDC_DUMP_PATH, m_pszDumpPath);

	static char* pszProduct = NULL;
	UINT nLen;
	if (m_pVersionInfo && !VerQueryValue(m_pVersionInfo, "\\StringFileInfo\\040904b0\\ProductName", (void**)&pszProduct, &nLen))
		VerQueryValue(m_pVersionInfo, "\\StringFileInfo\\040904e4\\ProductName", (void**)&pszProduct, &nLen);
	if (!pszProduct)
		pszProduct = PathFindFileName(m_pszAppPath);
	SetWindowText(m_hDlg, pszProduct);

	static NONCLIENTMETRICSA Metrics;
	Metrics.cbSize = sizeof(Metrics);
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(Metrics), &Metrics, 0);
	Metrics.lfStatusFont.lfWeight = FW_BOLD;
	m_hFont = CreateFontIndirect(&Metrics.lfStatusFont);
	SendDlgItemMessage(m_hDlg, IDC_CAPTION, WM_SETFONT, (WPARAM)m_hFont, TRUE);

	static WORD nIcon = 0;
	m_hIcon = ExtractAssociatedIcon(GetModuleHandle(NULL), (char*)m_pszAppPath, &nIcon);
	SendDlgItemMessage(m_hDlg, IDC_APP_ICON, STM_SETICON, (WPARAM)m_hIcon, 0);
	SetDlgItemText(m_hDlg, IDC_CAPTION, "Please wait as we attempt to generate a crash report.  This operation may take several minutes.");
	return TRUE;
}

void CProgressDlg::ShowDump()
{
	static char szParams[256];
	_snprintf(szParams, sizeof(szParams), "/n,/select,\"%s\"", m_pszDumpPath);
	ShellExecute(NULL, NULL, "explorer.exe", szParams, NULL, SW_SHOWNORMAL);
}

void CProgressDlg::EnableButtons(BOOL bEnable)
{
	EnableWindow(GetDlgItem(m_hDlg, IDC_SHOW_DUMP), bEnable);
	EnableWindow(GetDlgItem(m_hDlg, IDC_SEND), bEnable);
	SetFocus(GetDlgItem(m_hDlg, IDC_SEND));
}

INT_PTR CALLBACK CProgressDlg::DialogProc(HWND hDlg, UINT nMsg, WPARAM wParam, LPARAM lParam)
{
	static CProgressDlg* pDlg;

	switch (nMsg)
	{
	case WM_INITDIALOG:
		pDlg = (CProgressDlg*)lParam;
		pDlg->m_hDlg = hDlg;
		return pDlg->OnInitDialog();

	case WM_ACTIVATE:
		switch ((UINT)LOWORD(wParam))
		{
		case WA_ACTIVE:
		case WA_CLICKACTIVE:
			PostMessage(pDlg->m_hDlg, WM_SHOW_CURSOR, 0, 0);
			break;
		}
		break;

	case WM_SETCURSOR:
		SetCursor(LoadCursor(NULL, IDC_WAIT));
		break;

	case WM_CTLCOLORSTATIC:
		switch (GetDlgCtrlID((HWND)lParam))
		{
		case IDC_BACKGROUND:
		case IDC_APP_ICON:
		case IDC_CAPTION:
			{
				static HBRUSH hBrush;
				hBrush = GetSysColorBrush(COLOR_WINDOW);
				return (INT_PTR)hBrush;
			}
		}
		break;

	case WM_SHOW_CURSOR:
		{
			static CURSORINFO Info;
			Info.cbSize = sizeof(Info);
			GetCursorInfo(&Info);
			if (!(Info.flags & CURSOR_SHOWING))
				ShowCursor(TRUE);
		}
		break;

	case WM_HOTKEY:
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_SEND:
			pDlg->m_nResult = IDC_SEND;
			DestroyWindow(hDlg);
			PostQuitMessage(0);
			return TRUE;
		case IDC_SHOW_DUMP:
			pDlg->ShowDump();
			break;
		}
		break;
	}
	return FALSE;
}

HWND CProgressDlg::Create(const char* pszAppPath, const char* pszDumpPath, const void* pVersionInfo, int nCmdShow)
{
	m_pszAppPath = pszAppPath;
	m_pVersionInfo = pVersionInfo;
	m_pszDumpPath = pszDumpPath;

	static HWND hDlg = CreateDialogParam(g_hInstance, MAKEINTRESOURCE(IDD_PROGRESS), m_hParent, DialogProc, (LPARAM)this);
	if (!hDlg)
		return NULL;
	UpdateWindow(hDlg);
	ShowWindow(hDlg, nCmdShow);
	return hDlg;
}
