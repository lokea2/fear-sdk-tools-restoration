#ifndef __STRINGEDIT_H__
#define __STRINGEDIT_H__

#include <string>

class CStringEditCommandLineInfo;
class CStringEditDoc;

// CStringEditApp, ProcessShellCommand and OpenDocumentFile are the authors' names, the other names are reconstructed.
class CStringEditApp : public CWinApp
{
public:
	CStringEditApp();

	virtual BOOL InitInstance();
	virtual int ExitInstance();
	virtual void OnFinalRelease();
	virtual CDocument* OpenDocumentFile(LPCTSTR lpszFileName);

	// Handles the messages that are waiting
	virtual void PumpMessages();

	BOOL ProcessShellCommand(CCommandLineInfo& rCmdInfo);

	// The directory of the tools
	std::wstring	m_sToolsDirectory;

	// The application ends after the command line operation
	bool			m_bExit;

	// The result of a command line operation
	HRESULT			m_hResult;

	// Running from the command line, no message can be shown
	bool			m_bSilent;

	// The current database cannot be changed
	bool			m_bReadOnly;

	// The database from the command line
	CDocument*		m_pDocument;

protected:
	void FindToolsDirectory();
	bool RegisterFileTypes(bool bOverwrite);
	bool ProcessCommandLine(CStringEditCommandLineInfo& CommandLine);

	afx_msg void OnAppAbout();
	afx_msg void OnRegisterFileTypes();
	DECLARE_MESSAGE_MAP()
};

extern CStringEditApp theApp;

#endif
