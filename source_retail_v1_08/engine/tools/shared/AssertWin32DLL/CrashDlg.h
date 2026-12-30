// The window after a crash: description, comment and the parts of the dump. (All names in this file are ours.)
#ifndef __CRASHDLG_H__
#define __CRASHDLG_H__

#include <windows.h>
#include <commctrl.h>

class CCrashDlg
{
public:
	CCrashDlg(HWND hParent);

	HWND	Create(const char* pszException, const char* pszStackTrace, const char* pszAppPath, const void* pVersionInfo,
				DWORD dwDumpFlags, char* pszComment, unsigned int nCommentSize, int nCmdShow);

private:
	void	OnDestroy();
	void	OnActivate(UINT nState, HWND hOther, BOOL bMinimized);
	void	OnGetInfoTip(NMLVGETINFOTIPA* pInfoTip);
	void	ShowAdvanced(bool bShow);
	BOOL	OnInitDialog();
	static INT_PTR CALLBACK DialogProc(HWND hDlg, UINT nMsg, WPARAM wParam, LPARAM lParam);

	int				m_nUnused;			// never set
	HWND			m_hParent;
public:
	HWND			m_hDlg;
private:
	HFONT			m_hFont;
	HICON			m_hIcon;
	const char*		m_pszException;
	const char*		m_pszStackTrace;
	const char*		m_pszAppPath;
	char*			m_pszComment;
	unsigned int	m_nCommentSize;
	const void*		m_pVersionInfo;
public:
	DWORD			m_dwDumpFlags;		// MINIDUMP_TYPE
	int				m_nResult;			// -1 while the window is open
private:
	RECT			m_rcAdvanced;
	RECT			m_rcSimple;
	bool			m_bAdvanced;
};

#endif
