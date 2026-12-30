#ifndef __ARCHIVEEDIT_H__
#define __ARCHIVEEDIT_H__

// version of a system DLL as MAKELONG(minor, major), 0 when it has none
DWORD GetDllVersion(LPCTSTR pszDll);

class CArchiveEditDoc;

// what the command line asks for (names of the class and its members are ours, those of the switches are the exe's)
class CArchiveEditCommandLineInfo : public CCommandLineInfo
{
public:
	enum
	{
		PARAM_NONE,
		PARAM_DECOMPRESS,
		PARAM_TARGET,
		PARAM_CONFIG,
		PARAM_PACKED,
		PARAM_WINDOW
	};

	CArchiveEditCommandLineInfo();

	virtual void ParseParam(LPCWSTR pszParam, BOOL bFlag, BOOL bLast);
	virtual void ParseParam(LPCSTR pszParam, BOOL bFlag, BOOL bLast);

	int		m_nParam;		// the switch that waits for its argument
	CString	m_sDecompress;	// folder for the files of the archive
	CString	m_sTarget;		// not used
	CString	m_sConfig;		// script of the archive to build
	CString	m_sPacked;		// not used
	CString	m_sWindow;		// handle of the window that owns the messages
	bool	m_bSilent;

protected:
	void	ParseSwitch(const char* pszSwitch);
	void	ParseArgument(LPCWSTR pszArgument);
	void	ParseArgument(LPCSTR pszArgument);

	// makes the full path, relative paths start at the folder of the program
	void	ResolvePath(CString& sPath);
};

class CArchiveEditApp : public CWinApp
{
public:
	CArchiveEditApp();
	virtual ~CArchiveEditApp();

	virtual BOOL InitInstance();
	virtual int ExitInstance();
	virtual BOOL OnIdle(LONG lCount);

	// handles the messages that wait, so that a closed dialog disappears
	void PumpMessages();

	// 1234567 -> 1,234,567
	void InsertSeparators(CString& sNumber);
	// "1.23 MB"
	void FormatSize(uint64 nSize, CString& sSize);

	// called when a document is gone. It is empty in this version, the name is ours
	static int OnDocumentDeleted();

	// 0 = only when nothing else owns them (ours: bForce)
	void RegisterFileTypes(bool bForce);

	BOOL WriteProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fValue);
	float GetProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fDefault);

	CArchiveEditDoc*	m_pDocument;		// of the command line
	CWnd				m_wndParent;		// window of the command line
	bool				m_bSilent;
	HRESULT				m_hResult;			// the exit code
	bool				m_bCommandLine;		// only the command line was done

protected:
	HWND GetParentWindow(CArchiveEditCommandLineInfo& Info);
	BOOL ProcessShellCommand(CCommandLineInfo& rCmdInfo);
	// true when there is nothing left to do
	bool ProcessCommandLine(CArchiveEditCommandLineInfo& Info);

	afx_msg void OnAppAbout();
	DECLARE_MESSAGE_MAP()
};

extern CArchiveEditApp theApp;

// an icon of the shell
inline HICON LoadShellIcon(UINT nIcon, int nSize)
{
	HMODULE hShell = LoadLibrary(_T("shell32.dll"));
	if(!hShell)
		return NULL;

	HICON hIcon = (HICON)LoadImage(hShell, MAKEINTRESOURCE(nIcon), IMAGE_ICON, nSize, nSize, LR_DEFAULTCOLOR);
	FreeLibrary(hShell);
	return hIcon;
}

#endif
