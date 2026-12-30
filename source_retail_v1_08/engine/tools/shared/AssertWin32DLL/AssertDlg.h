// The window that shows a failed assertion. (All names in this file are ours.)
#ifndef __ASSERTDLG_H__
#define __ASSERTDLG_H__

#include <windows.h>

#define WM_SHOW_CURSOR	0x829a	// shows the cursor when the window has become active

class CAssertDlg
{
public:
	CAssertDlg(HWND hParent);

	int		DoModal(const char* pszMessage, const char* pszStackTrace);

private:
	BOOL	OnInitDialog();
	static INT_PTR CALLBACK DialogProc(HWND hDlg, UINT nMsg, WPARAM wParam, LPARAM lParam);

	int			m_nUnused;			// never set
	HWND		m_hParent;
	HWND		m_hDlg;
	const char*	m_pszMessage;
	const char*	m_pszStackTrace;
};

extern HINSTANCE g_hInstance;

#endif
