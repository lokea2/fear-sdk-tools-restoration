#include "stdafx.h"
#include <stdio.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <richedit.h>
#include "CrashDlg.h"
#include "AssertDlg.h"
#include "resource.h"

#define NUM_DUMP_FLAGS	10

// the bits of MINIDUMP_TYPE
static const char* s_pszDumpFlagTips[NUM_DUMP_FLAGS] =
{
	"Include the data sections from all loaded modules. This results in the inclusion of global variables, which can make the minidump file significantly larger.",
	"Include all accessible memory in the process. The raw memory data is included at the end, so that the initial structures can be mapped directly without the raw memory information. This option can result in a very large file.",
	"Include high-level information about the operating system handles that are active when the minidump is made.",
	"Stack and backing store memory written to the minidump file should be filtered to remove all but the pointer values necessary to reconstruct a stack trace. Typically, this removes any private information.",
	"Stack and backing store memory should be scanned for pointer references to modules in the module list.",
	"Include information from the list of modules that were recently unloaded, if this information is maintained by the operating system.",
	"Include pages with data referenced by locals or other stack memory. This option can increase the size of the minidump file significantly.",
	"Filter module paths for information such as user names or important directories. This option may prevent the system from locating the image file and should be used only in special situations.",
	"Include complete per-process and per-thread information from the operating system.",
	"Scan the virtual address space for other types of memory to be included.",
};

static const char* s_pszDumpFlagNames[NUM_DUMP_FLAGS] =
{
	"Data Segments",
	"Full Memory",
	"Handle Data",
	"Filter Memory",
	"Scan Memory",
	"Unloaded Modules",
	"Indirectly Referenced Memory",
	"Filter Module Paths",
	"Process Thread Data",
	"Private Read Write Memory",
};

CCrashDlg::CCrashDlg(HWND hParent)
	: m_hParent(hParent), m_hFont(NULL), m_hIcon(NULL), m_pszAppPath(NULL), m_pszComment(NULL), m_nCommentSize(0),
	m_pVersionInfo(NULL), m_nResult(-1), m_bAdvanced(true)
{
	InitCommonControls();
	LoadLibrary("RICHED20.DLL");
}

void CCrashDlg::OnDestroy()
{
	if (m_hFont)
		DeleteObject(m_hFont);
	m_hFont = NULL;
	if (m_hIcon)
		DestroyIcon(m_hIcon);
	m_hIcon = NULL;

	if (m_pszComment && m_nCommentSize)
		GetDlgItemText(m_hDlg, IDC_COMMENT, m_pszComment, m_nCommentSize);

	static HWND hList = GetDlgItem(m_hDlg, IDC_DUMP_FLAGS);
	static int nCount = ListView_GetItemCount(hList);
	static int i = 0;
	for (; i < nCount; i++)
	{
		if (ListView_GetCheckState(hList, i))
			m_dwDumpFlags |= 1 << i;
		else
			m_dwDumpFlags &= ~(1 << i);
	}
}

void CCrashDlg::OnActivate(UINT nState, HWND hOther, BOOL bMinimized)
{
	switch (nState)
	{
	case WA_ACTIVE:
	case WA_CLICKACTIVE:
		PostMessage(m_hDlg, WM_SHOW_CURSOR, 0, 0);
		break;
	}
}

void CCrashDlg::OnGetInfoTip(NMLVGETINFOTIPA* pInfoTip)
{
	if (pInfoTip && pInfoTip->hdr.idFrom == IDC_DUMP_FLAGS && pInfoTip->pszText &&
		pInfoTip->iItem >= 0 && pInfoTip->iItem < sizeof(s_pszDumpFlagTips) / sizeof(s_pszDumpFlagTips[0]))
		strncpy(pInfoTip->pszText, s_pszDumpFlagTips[pInfoTip->iItem], pInfoTip->cchTextMax);
}

void CCrashDlg::ShowAdvanced(bool bShow)
{
	ShowWindow(GetDlgItem(m_hDlg, IDC_DUMP_FLAGS), bShow);
	ShowWindow(GetDlgItem(m_hDlg, IDC_DEBUG_CRASH), bShow);
	if (bShow)
	{
		SetDlgItemText(m_hDlg, IDC_ADVANCED, "&Hide <");
		SetWindowPos(m_hDlg, NULL, 0, 0, m_rcAdvanced.right, m_rcAdvanced.bottom, SWP_NOMOVE | SWP_NOZORDER);
	}
	else
	{
		SetDlgItemText(m_hDlg, IDC_ADVANCED, "&Advanced >");
		SetWindowPos(m_hDlg, NULL, 0, 0, m_rcSimple.right, m_rcSimple.bottom, SWP_NOMOVE | SWP_NOZORDER);
	}
	m_bAdvanced = bShow;
}

BOOL CCrashDlg::OnInitDialog()
{
	PostMessage(m_hDlg, WM_SHOW_CURSOR, 0, 0);

	// the simple window ends at the line above the dump flags
	GetWindowRect(m_hDlg, &m_rcAdvanced);
	static RECT rcLine;
	GetWindowRect(GetDlgItem(m_hDlg, IDC_LINE), &rcLine);
	m_rcSimple.bottom = rcLine.top - m_rcAdvanced.top;
	OffsetRect(&m_rcAdvanced, -m_rcAdvanced.left, -m_rcAdvanced.top);
	m_rcSimple.left = m_rcAdvanced.left;
	m_rcSimple.right = m_rcAdvanced.right;
	m_rcSimple.top = m_rcAdvanced.top;
	ShowWindow(GetDlgItem(m_hDlg, IDC_LINE), SW_HIDE);

	SetDlgItemText(m_hDlg, IDC_EXCEPTION, m_pszException);
	int nEnd = SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_GETLIMITTEXT, 0, 0);
	SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_SETSEL, nEnd, nEnd);
	SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_REPLACESEL, FALSE, (LPARAM)"\r\n\r\n");
	nEnd = SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_GETLIMITTEXT, 0, 0);
	SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_SETSEL, nEnd, nEnd);
	SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_REPLACESEL, FALSE, (LPARAM)m_pszStackTrace);

	static CHARFORMATA Format;
	Format.cbSize = sizeof(Format);
	Format.dwMask = CFM_BOLD;
	Format.dwEffects = CFE_BOLD;
	int nLength = SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_LINELENGTH, 0, 0);
	SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_SETSEL, 0, nLength);
	SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&Format);
	SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_SETSEL, (WPARAM)-1, -1);
	SendDlgItemMessage(m_hDlg, IDC_EXCEPTION, EM_SETBKGNDCOLOR, 0, GetSysColor(COLOR_BTNFACE));

	SetDlgItemText(m_hDlg, IDC_SEND, "&Send Error Report (F1)");
	SetDlgItemText(m_hDlg, IDC_DONT_SEND, "&Don't Send (F2)");
	MessageBeep(MB_ICONHAND);
	RegisterHotKey(m_hDlg, IDC_SEND, 0, VK_F1);
	RegisterHotKey(m_hDlg, IDC_DONT_SEND, 0, VK_F2);

	if (m_pszComment && m_nCommentSize > 1)
		SendDlgItemMessage(m_hDlg, IDC_COMMENT, EM_LIMITTEXT, m_nCommentSize - 1, 0);
	else
		EnableWindow(GetDlgItem(m_hDlg, IDC_COMMENT), FALSE);

	static NONCLIENTMETRICSA Metrics;
	Metrics.cbSize = sizeof(Metrics);
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(Metrics), &Metrics, 0);
	Metrics.lfStatusFont.lfWeight = FW_BOLD;
	m_hFont = CreateFontIndirect(&Metrics.lfStatusFont);
	SendDlgItemMessage(m_hDlg, IDC_CAPTION, WM_SETFONT, (WPARAM)m_hFont, TRUE);

	SendDlgItemMessage(m_hDlg, IDC_DUMP_FLAGS, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_CHECKBOXES | LVS_EX_INFOTIP, LVS_EX_CHECKBOXES | LVS_EX_INFOTIP);
	static LVITEMA Item;
	Item.mask = LVIF_TEXT;
	static unsigned int i = 0;
	for (; i < NUM_DUMP_FLAGS; i++)
	{
		Item.iItem = i;
		Item.pszText = (char*)s_pszDumpFlagNames[i];
		SendDlgItemMessage(m_hDlg, IDC_DUMP_FLAGS, LVM_INSERTITEMA, 0, (LPARAM)&Item);
		if (m_dwDumpFlags & (1 << i))
			ListView_SetCheckState(GetDlgItem(m_hDlg, IDC_DUMP_FLAGS), i, TRUE);
	}
	static HWND hToolTips = (HWND)SendDlgItemMessage(m_hDlg, IDC_DUMP_FLAGS, LVM_GETTOOLTIPS, 0, 0);
	SetWindowPos(hToolTips, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);

	static char* pszProduct = NULL;
	static UINT nLen;
	if (m_pVersionInfo && !VerQueryValue(m_pVersionInfo, "\\StringFileInfo\\040904b0\\ProductName", (void**)&pszProduct, &nLen))
		VerQueryValue(m_pVersionInfo, "\\StringFileInfo\\040904e4\\ProductName", (void**)&pszProduct, &nLen);
	if (!pszProduct)
		pszProduct = PathFindFileName(m_pszAppPath);
	SetWindowText(m_hDlg, pszProduct);

	static char szCaption[128];
	_snprintf(szCaption, sizeof(szCaption), "%s has encountered a problem and needs to close.  We are sorry for the inconvenience.", pszProduct);
	SetDlgItemText(m_hDlg, IDC_CAPTION, szCaption);

	static WORD nIcon = 0;
	m_hIcon = ExtractAssociatedIcon(GetModuleHandle(NULL), (char*)m_pszAppPath, &nIcon);
	SendDlgItemMessage(m_hDlg, IDC_APP_ICON, STM_SETICON, (WPARAM)m_hIcon, 0);

	ShowAdvanced(false);
	SetDlgItemText(m_hDlg, IDC_COMMENT, m_pszComment);
	SendDlgItemMessage(m_hDlg, IDC_COMMENT, EM_SETSEL, 0, -1);
	return TRUE;
}

INT_PTR CALLBACK CCrashDlg::DialogProc(HWND hDlg, UINT nMsg, WPARAM wParam, LPARAM lParam)
{
	static CCrashDlg* pDlg;

	switch (nMsg)
	{
	case WM_INITDIALOG:
		pDlg = (CCrashDlg*)lParam;
		pDlg->m_hDlg = hDlg;
		return pDlg->OnInitDialog();

	case WM_DESTROY:
		pDlg->OnDestroy();
		break;

	case WM_ACTIVATE:
		pDlg->OnActivate(LOWORD(wParam), (HWND)lParam, HIWORD(wParam) != 0);
		break;

	case WM_NOTIFY:
		{
			static NMHDR* pHeader = (NMHDR*)lParam;		// (static: keeps the first one)
			if (pHeader && pHeader->code == LVN_GETINFOTIPA)
				pDlg->OnGetInfoTip((NMLVGETINFOTIPA*)pHeader);
		}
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
		case IDC_DEBUG_CRASH:
		case IDC_DONT_SEND:
			pDlg->m_nResult = LOWORD(wParam);
			DestroyWindow(hDlg);
			PostQuitMessage(0);
			return TRUE;
		case IDC_ADVANCED:
			pDlg->ShowAdvanced(!pDlg->m_bAdvanced);
			break;
		}
		break;
	}
	return FALSE;
}

HWND CCrashDlg::Create(const char* pszException, const char* pszStackTrace, const char* pszAppPath, const void* pVersionInfo,
	DWORD dwDumpFlags, char* pszComment, unsigned int nCommentSize, int nCmdShow)
{
	m_pszException = pszException;
	m_pszStackTrace = pszStackTrace;
	m_pszAppPath = pszAppPath;
	m_pVersionInfo = pVersionInfo;
	m_dwDumpFlags = dwDumpFlags;
	m_pszComment = pszComment;
	m_nCommentSize = nCommentSize;

	static HWND hDlg = CreateDialogParam(g_hInstance, MAKEINTRESOURCE(IDD_CRASH), m_hParent, DialogProc, (LPARAM)this);
	if (!hDlg)
		return NULL;
	UpdateWindow(hDlg);
	ShowWindow(hDlg, nCmdShow);
	return hDlg;
}
