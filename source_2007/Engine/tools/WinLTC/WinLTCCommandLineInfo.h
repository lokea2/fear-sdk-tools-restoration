// WinLTCCommandLineInfo.h : the command line of the application
// (the names of this file, of the class and of its members are ours)

#ifndef __WINLTCCOMMANDLINEINFO_H__
#define __WINLTCCOMMANDLINEINFO_H__

class CWinLTCCommandLineInfo : public CCommandLineInfo
{
public:

	CWinLTCCommandLineInfo() : m_bViewFloats(false) {}

	virtual void ParseParam(const char* pszParam, BOOL bFlag, BOOL bLast);

	//set by -vf: show the numbers of the file as floats
	bool IsViewFloats() const		{ return m_bViewFloats; }

private:

	bool	m_bViewFloats;

	void MakeLongPathName(CString& sFileName);
	void ParseFlag(const char* pszParam);
	void ParseNotFlag(const char* pszParam);
};

#endif  // __WINLTCCOMMANDLINEINFO_H__
