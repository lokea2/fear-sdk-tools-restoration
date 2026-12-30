// Writes the messages to a log file and to the console. (File, class and member names reconstructed.)
#ifndef __BUILDERLOG_H__
#define __BUILDERLOG_H__

#include <fstream>

class CBuilderLog
{
public:
	static CBuilderLog&	GetSingleton();

	bool	Open(const char* pszFilename);
	void	SetStreams(bool bStdOut, bool bStdErr);

	void	LogMessage(const char* pszFilename, const char* pszPlatform, const char* pszMessage);
	void	LogWarning(const char* pszFilename, const char* pszPlatform, const char* pszMessage);
	void	LogError(const char* pszFilename, const char* pszPlatform, const char* pszMessage);

private:
	CBuilderLog();
	~CBuilderLog();

	std::ofstream	m_File;
	bool			m_bStdOut;
	bool			m_bStdErr;
};

#endif
