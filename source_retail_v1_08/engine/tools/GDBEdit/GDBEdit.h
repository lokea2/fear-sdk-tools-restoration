// The application object. (Class and file names are the authors'; most members are reconstructed.)
#ifndef __GDBEDIT_H__
#define __GDBEDIT_H__

#include <string>
#include <vector>
#include "GDBEditMgr.h"

class CGDBEditCommandLineInfo;

// The options of the program (our names)
enum
{
	OPTION_QUIET_CLOSE		= 0x01,
	OPTION_OPEN_LAST		= 0x02,
	OPTION_EXPAND_VIEWS		= 0x04,
	OPTION_REFRESHING		= 0x08,
	OPTION_SOURCE_CONTROL	= 0x10,
	OPTION_ALL_BUILDS		= 0x20,
	OPTION_IN_SETTINGS		= 0x40,	// the settings are open (our name)
	OPTION_MOVING			= 0x80,
	OPTION_LOADING			= 0x100
};

// CGDBEditApp, LoadBinaryFile, ProcessShellCommand and OpenDocumentFile are the authors' names
class CGDBEditApp : public CWinApp
{
public:
	typedef int (*NotifyFn)(uint32 nMsg, void* pData, void* pUser);

	// Who hears about changes of the settings
	struct SNotify
	{
		SNotify(NotifyFn pFn, void* pUser) : m_pFn(pFn), m_pUser(pUser) {}
		bool operator==(const SNotify& Other) const { return m_pFn == Other.m_pFn && m_pUser == Other.m_pUser; }

		NotifyFn	m_pFn;
		void*		m_pUser;
	};

	CGDBEditApp();
	virtual ~CGDBEditApp();

	virtual BOOL InitInstance();
	virtual int ExitInstance();
	virtual CDocument* OpenDocumentFile(LPCTSTR lpszFileName);

	BOOL	ProcessShellCommand(CCommandLineInfo& rCmdInfo);

	void	Notify(uint32 nMsg, void* pData);
	bool	AddNotify(NotifyFn pFn, void* pUser);
	bool	RemoveNotify(NotifyFn pFn, void* pUser);

	bool	LoadSettings();
	bool	LoadBuildSettings();
	bool	SaveSettings();
	void	SetRuntimeDir(const wchar_t* szDir);
	float	GetProfileFloat(LPCTSTR szSection, LPCTSTR szKey, float fDefault);
	BOOL	WriteProfileFloat(LPCTSTR szSection, LPCTSTR szKey, float fValue);

	bool	LoadHtmlResource(UINT nID, CString& sHTML);
	bool	LoadBinaryFile(UINT nID, void** ppBinaryData, DWORD* pSize);
	bool	ExtractIcon(const wchar_t* szName, UINT nID, std::wstring& sFileName);

	// The help pages of the attributes
	CString	GetAttribHtml() const { return m_sAttribHtml; }
	CString	GetStructHtml() const { return m_sStructHtml; }
	bool	EscapeText(std::wstring& sText);
	bool	UnescapeText(std::wstring& sText);
	bool	FormatHelpText(CString& sText);
	bool	FormatColors(CString& sHTML);
	bool	FormatIcons(CString& sHTML);
	bool	FormatAttribHtml(CString& sHTML, const wchar_t* szName, const wchar_t* szHelp, const wchar_t* szComment, const wchar_t* szRecordComment);
	bool	FormatStructHtml(CString& sHTML, const wchar_t* szStructHelp, const wchar_t* szName, const wchar_t* szHelp, const wchar_t* szComment);

	uint32			m_dwFlags;
	bool			m_bExit;		// ends after the command line operation
	bool			m_bSilent;		// no questions
	HRESULT			m_hResult;		// the exit code of a command line operation
	CWnd			m_Window;		// the window from the command line
	CString			m_sLogFile;		// also write the errors to this file
	std::wstring	m_sIconError;	// the files of the pictures in the help pages
	std::wstring	m_sIconExclamation;
	std::wstring	m_sIconInformation;
	std::wstring	m_sIconQuestion;
	CString			m_sAttribHtml;
	CString			m_sStructHtml;
	CString			m_sRuntimeDirSlash;	// with a slash at the end
	CString			m_sRuntimeDir;
	CSingleDocTemplate*	m_pMainTemplate;
	CMultiDocTemplate*	m_pRecordTemplate;
	CDocument*		m_pDocument;	// the database from the command line
	std::vector<SNotify>	m_aNotify;
	CGDBEditMgr		m_GDBEditMgr;

protected:
	HWND	GetCommandLineWindow(CGDBEditCommandLineInfo& CommandLine);
	void	RegisterFileTypes(bool bOverwrite);
	bool	ProcessCommandLine(CGDBEditCommandLineInfo& CommandLine);

	afx_msg void OnAppAbout();
	afx_msg void OnRegisterFileTypes();
	DECLARE_MESSAGE_MAP()
};

extern CGDBEditApp theApp;

#endif
