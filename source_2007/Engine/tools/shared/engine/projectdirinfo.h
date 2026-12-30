// Directories, binaries and launch settings of a project, read from its locator file (*.proj00).
#ifndef __PROJECTDIRINFO_H__
#define __PROJECTDIRINFO_H__

#include <string>

class CProjectDirInfo
{
public:
	CProjectDirInfo();
	~CProjectDirInfo();

	bool LoadProjectFile(const char* pszProjectFile);
	bool MakeRelativePath(const char* pszSrc, char* pszDest, uint32 nDestLen) const;
	bool GetPlatformPath(const char* pszPlatform, const char* pszPath, char* pszDest, uint32 nDestLen) const;
	void GetPCPath(const char* pszPath, char* pszDest, uint32 nDestLen) const;
	void GetXenonPath(const char* pszPath, char* pszDest, uint32 nDestLen) const;
	void GetResourcePath(const char* pszPath, char* pszDest, uint32 nDestLen) const;
	void GetToolsPath(const char* pszPath, char* pszDest, uint32 nDestLen) const;
	const char* GetResourceRoot() const { return m_sResourceRoot.c_str(); }
	const char* GetGameServer() const { return m_sGameServer.c_str(); }
	const char* GetSourceControlProvider() const { return m_sSourceControlProvider.c_str(); }
	const char* GetSourceControlDatabase() const { return m_sSourceControlDatabase.c_str(); }
	const char* GetPCBinary() const { return m_sPCBinary.c_str(); }
	const char* GetPCWorking() const { return m_sPCWorking.c_str(); }
	const char* GetXenonBinary() const { return m_sXenonBinary.c_str(); }
	const char* GetXenonWorking() const { return m_sXenonWorking.c_str(); }

private:
	void BuildProjectPath(const char* pszBaseDir, const char* pszPath, bool bDirectory, std::string& sResult) const;

public:
	std::string		m_sGame;
	std::string		m_sProjectFileDir;
	std::string		m_sResourceRoot;
	std::string		m_sToolsRoot;
	std::string		m_sPCDir;
	std::string		m_sXenonDir;
	std::string		m_sClientFx;
	std::string		m_sGameServer;
	std::string		m_sGameDatabase;
	std::string		m_sSourceControlProvider;
	std::string		m_sSourceControlDatabase;
	std::string		m_sPCBinary;
	std::string		m_sPCWorking;
	std::string		m_sXenonBinary;
	std::string		m_sXenonWorking;
};

// Finds the locator file of the project that holds the given file and loads it
bool LocateProject(const char* pszInputFile, CProjectDirInfo& ProjectDir, bool bOnlyFirst);

#endif // __PROJECTDIRINFO_H__
