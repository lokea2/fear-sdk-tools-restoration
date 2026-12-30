// The options of the command line. (File, class and member names reconstructed.)
#ifndef __COMMANDLINE_H__
#define __COMMANDLINE_H__

class CCommandLine
{
public:
	CCommandLine();
	~CCommandLine();

	// Returns false if there is not enough to build without the options dialog
	bool Parse(uint32 nNumArgs, const char* const* ppszArgs);

	CString	m_sProjectFile;
	CString	m_sLogFile;
	CString	m_sExtensions;
	CString	m_sPlatforms;
	bool	m_bFullRebuild;
	bool	m_bSourceControl;
	bool	m_bLogStream;
};

#endif
