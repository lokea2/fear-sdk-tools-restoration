// The window that is shown while the crash report is made. (All names in this file are ours.)
#ifndef __PROGRESSDLG_H__
#define __PROGRESSDLG_H__

#include <windows.h>

class CProgressDlg
{
public:
	CProgressDlg(HWND hParent);
	~CProgressDlg();

	HWND	Create(const char* pszAppPath, const char* pszDumpPath, const void* pVersionInfo, int nCmdShow);
	void	EnableButtons(BOOL bEnable);

private:
	BOOL	OnInitDialog();
	void	ShowDump();
	static INT_PTR CALLBACK DialogProc(HWND hDlg, UINT nMsg, WPARAM wParam, LPARAM lParam);

	int				m_nUnused;			// never set
	HWND			m_hParent;
public:
	HWND			m_hDlg;
private:
	HFONT			m_hFont;
	HICON			m_hIcon;
	const char*		m_pszDumpPath;
	const char*		m_pszAppPath;
	const void*		m_pVersionInfo;
public:
	int				m_nResult;			// -1 while the window is open
};

#endif
