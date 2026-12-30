#ifndef __STRINGEDITCOMMANDLINEINFO_H__
#define __STRINGEDITCOMMANDLINEINFO_H__

// The command line of the application. (Reconstructed file and names.)
class CStringEditCommandLineInfo : public CCommandLineInfo
{
public:
	enum ECommand
	{
		eCommand_None,
		eCommand_Output,
		eCommand_UpdateDependency
	};

	CStringEditCommandLineInfo();

	virtual void ParseParam(const TCHAR* pszParam, BOOL bFlag, BOOL bLast);
	virtual void ParseParam(const char* pszParam, BOOL bFlag, BOOL bLast);

	// The parameter that is expected next
	ECommand	m_eCommand;

	bool		m_bSilent;
	bool		m_bPack;

	CString		m_sOutputFile;
	CString		m_sDependencyDir;

private:
	void MakeLongPathName(CString& sFileName);
	void ParseFlag(const char* pszParam);
	void ParseNotFlag(const TCHAR* pszParam);
	void ParseNotFlag(const char* pszParam);
};

#endif
