// ModelEditCommandLineInfo.h: the command line of the application
//
//////////////////////////////////////////////////////////////////////

#ifndef __MODELEDITCOMMANDLINEINFO_H__
#define __MODELEDITCOMMANDLINEINFO_H__

class CModelEditCommandLineInfo : public CCommandLineInfo
{
public:

	enum ECommand
	{
		eCommand_None,
		eCommand_UpdateModels
	};

	CModelEditCommandLineInfo() : m_eCommand(eCommand_None)		{ }

	virtual void ParseParam(const TCHAR* pszParam, BOOL bFlag, BOOL bLast);

	//what to do instead of showing the editor
	ECommand	m_eCommand;

	//the directory whose models are to be updated
	CString		m_sUpdateModelsDir;

private:

	void		ParseFlag(const char* pszParam);
	void		ParseNotFlag(const char* pszParam);
	void		MakeLongPathName(CString& sFileName);
};

#endif  // __MODELEDITCOMMANDLINEINFO_H__
