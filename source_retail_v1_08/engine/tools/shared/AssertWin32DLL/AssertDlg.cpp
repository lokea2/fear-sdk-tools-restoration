#include "stdafx.h"
#include "AssertDlg.h"
#include "resource.h"

static CAssertDlg* s_pDlg;

CAssertDlg::CAssertDlg(HWND hParent)
{
	m_hParent = hParent;
	m_pszMessage = NULL;
	m_pszStackTrace = NULL;
}

BOOL CAssertDlg::OnInitDialog()
{
	SetDlgItemTextA(m_hDlg, IDC_MESSAGE, m_pszMessage);
	SetDlgItemTextA(m_hDlg, IDC_CONTINUE, "Continue (F1)");
	SetDlgItemTextA(m_hDlg, IDC_DEBUG, "Debug (F2)");
	SetDlgItemTextA(m_hDlg, IDC_IGNORE, "Ignore (F3)");
	SetDlgItemTextA(m_hDlg, IDC_ABORT, "Abort (F4)");
	SetDlgItemTextA(m_hDlg, IDC_ASSERT_MESSAGE, "Assert Message (F5)");
	SetDlgItemTextA(m_hDlg, IDC_STACK_TRACE, "Stack Trace (F6)");
	MessageBeep(MB_ICONEXCLAMATION);

	RegisterHotKey(m_hDlg, IDC_ASSERT_MESSAGE, 0, VK_F5);
	RegisterHotKey(m_hDlg, IDC_STACK_TRACE, 0, VK_F6);
	RegisterHotKey(m_hDlg, IDC_CONTINUE, 0, VK_F1);
	RegisterHotKey(m_hDlg, IDC_ABORT, 0, VK_F4);
	RegisterHotKey(m_hDlg, IDC_IGNORE, 0, VK_F3);
	RegisterHotKey(m_hDlg, IDC_DEBUG, 0, VK_F2);
	return TRUE;
}

INT_PTR CALLBACK CAssertDlg::DialogProc(HWND hDlg, UINT nMsg, WPARAM wParam, LPARAM lParam)
{
	switch (nMsg)
	{
	case WM_INITDIALOG:
		s_pDlg = (CAssertDlg*)lParam;
		s_pDlg->m_hDlg = hDlg;
		return s_pDlg->OnInitDialog();

	case WM_ACTIVATE:
		switch ((UINT)LOWORD(wParam))
		{
		case WA_ACTIVE:
		case WA_CLICKACTIVE:
			PostMessage(s_pDlg->m_hDlg, WM_SHOW_CURSOR, 0, 0);
			break;
		}
		break;

	case WM_SHOW_CURSOR:
		{
			CURSORINFO Info;
			Info.cbSize = sizeof(Info);
			GetCursorInfo(&Info);
			if (!(Info.flags & CURSOR_SHOWING))
			{
				ShowCursor(TRUE);
				return FALSE;
			}
		}
		break;

	case WM_HOTKEY:
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_DEBUG:
		case IDC_ABORT:
		case IDC_IGNORE:
		case IDC_CONTINUE:
			EndDialog(hDlg, LOWORD(wParam));
			return TRUE;
		case IDC_ASSERT_MESSAGE:
			SetDlgItemTextA(hDlg, IDC_MESSAGE, s_pDlg->m_pszMessage);
			break;
		case IDC_STACK_TRACE:
			SetDlgItemTextA(hDlg, IDC_MESSAGE, s_pDlg->m_pszStackTrace);
			break;
		}
		break;
	}
	return FALSE;
}

int CAssertDlg::DoModal(const char* pszMessage, const char* pszStackTrace)
{
	m_pszMessage = pszMessage;
	m_pszStackTrace = pszStackTrace;
	return DialogBoxParam(g_hInstance, MAKEINTRESOURCE(IDD_ASSERT), m_hParent, DialogProc, (LPARAM)this);
}
