// DEditCommandLineInfo.h: the command line of the application
//
//////////////////////////////////////////////////////////////////////

#ifndef __DEDITCOMMANDLINEINFO_H__
#define __DEDITCOMMANDLINEINFO_H__

class CDEditCommandLineInfo : public CCommandLineInfo
{
public:

	enum ECommand
	{
		eCommand_None,
		eCommand_UpdateWorlds,
		eCommand_CreateMaterialDependencies,
		eCommand_CreateTextureAnimationDependencies
	};

	CDEditCommandLineInfo() : m_eCommand(eCommand_None)		{ }

	virtual void ParseParam(const TCHAR* pszParam, BOOL bFlag, BOOL bLast);

	//what to do instead of showing the editor
	ECommand	m_eCommand;

	//the file for each of the commands: any file of the project, or the library file to create
	CString		m_sUpdateWorldsProject;
	CString		m_sMaterialDependenciesFile;
	CString		m_sTextureAnimationDependenciesFile;

private:

	void		ParseFlag(const char* pszParam);
	void		ParseNotFlag(const char* pszParam);
	void		MakeLongPathName(CString& sFileName);
};

#endif  // __DEDITCOMMANDLINEINFO_H__
