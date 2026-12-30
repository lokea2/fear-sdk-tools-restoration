// Directories, binaries and launch settings of a project, read from its locator file (*.proj00).
#ifndef __PROJECTDIRINFO_H__
#define __PROJECTDIRINFO_H__

#include <tchar.h>
#include <string>

class CProjectDirInfo
{
public:
	CProjectDirInfo();
	~CProjectDirInfo();

	bool LoadProjectFile(const TCHAR* pszProjectFile);
	bool MakeRelativePath(const TCHAR* pszSrc, TCHAR* pszDest, uint32 nDestLen) const;
	bool GetPlatformPath(const TCHAR* pszPlatform, const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const;
	void GetPCPath(const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const;
	void GetXenonPath(const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const;
	void GetResourcePath(const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const;
	void GetToolsPath(const TCHAR* pszPath, TCHAR* pszDest, uint32 nDestLen) const;
	const TCHAR* GetResourceRoot() const { return m_sResourceRoot.c_str(); }
	const TCHAR* GetGameServer() const { return m_sGameServer.c_str(); }
	const TCHAR* GetSourceControlProvider() const { return m_sSourceControlProvider.c_str(); }
	const TCHAR* GetSourceControlDatabase() const { return m_sSourceControlDatabase.c_str(); }
	const TCHAR* GetPCBinary() const { return m_sPCBinary.c_str(); }
	const TCHAR* GetPCWorking() const { return m_sPCWorking.c_str(); }
	const TCHAR* GetXenonBinary() const { return m_sXenonBinary.c_str(); }
	const TCHAR* GetXenonWorking() const { return m_sXenonWorking.c_str(); }

private:
	void BuildProjectPath(const TCHAR* pszBaseDir, const TCHAR* pszPath, bool bDirectory, std::basic_string<TCHAR>& sResult) const;

public:
	std::basic_string<TCHAR>		m_sGame;
	std::basic_string<TCHAR>		m_sProjectFileDir;
	std::basic_string<TCHAR>		m_sResourceRoot;
	std::basic_string<TCHAR>		m_sToolsRoot;
	std::basic_string<TCHAR>		m_sPCDir;
	std::basic_string<TCHAR>		m_sXenonDir;
	std::basic_string<TCHAR>		m_sClientFx;
	std::basic_string<TCHAR>		m_sGameServer;
	std::basic_string<TCHAR>		m_sGameDatabase;
	std::basic_string<TCHAR>		m_sSourceControlProvider;
	std::basic_string<TCHAR>		m_sSourceControlDatabase;
	std::basic_string<TCHAR>		m_sPCBinary;
	std::basic_string<TCHAR>		m_sPCWorking;
	std::basic_string<TCHAR>		m_sXenonBinary;
	std::basic_string<TCHAR>		m_sXenonWorking;
};

// Finds the locator file of the project that holds the given file and loads it
bool LocateProject(const TCHAR* pszInputFile, CProjectDirInfo& ProjectDir, bool bFindProj00);

#endif // __PROJECTDIRINFO_H__
