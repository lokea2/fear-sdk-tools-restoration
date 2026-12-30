// CArchiveConfig: the settings of an archive, read from a script (.Arch00s).
// The keys are those of the exe; file name, class and member names are ours
#ifndef __ARCHIVECONFIG_H__
#define __ARCHIVECONFIG_H__

#include "ltstrutils.h"

class CArchiveConfig
{
public:
	// what decides on the compression of a file that is not listed itself
	enum
	{
		PRIORITY_FOLDER,
		PRIORITY_EXTENSION
	};

	// what is taken from a folder of "Folder Include"
	enum
	{
		INCLUDE_FILES	= 1,
		INCLUDE_FOLDERS	= 2
	};

	// a file, a folder or an extension and what is set for it
	struct SEntry
	{
		SEntry() {}
		SEntry(LPCTSTR pszName, int nValue) : m_sName(pszName), m_nValue(nValue) {}

		bool operator==(LPCTSTR pszName) const { return LTStrIEquals(m_sName, pszName); }

		CString	m_sName;
		int		m_nValue;
	};
	typedef std::vector<SEntry> TEntryList;

	CArchiveConfig();

	void	Clear();
	bool	Load(LPCTSTR pszFile);

	void	AddFolderInclude(LPCTSTR pszFolder, int nInclude) { m_FolderInclude.push_back(SEntry(pszFolder, nInclude)); }
	void	AddFileInclude(LPCTSTR pszFile, bool bInclude) { m_FileInclude.push_back(SEntry(pszFile, bInclude)); }

	// fills m_RootFolders with the included folders that are not inside of another one
	void	BuildRootFolders();

	bool	GetFolderInclude(LPCTSTR pszFolder, int& nInclude);
	bool	IsExtensionIncluded(LPCTSTR pszFile);

	// a full path; bFound tells whether the folder or one above it is listed
	int		GetFolderCompression(LPCTSTR pszFolder, bool& bFound);
	int		GetFileCompression(LPCTSTR pszFile, int nFolderCompression, bool bFolderFound);
	// a path in the archive
	int		GetCompression(LPCTSTR pszFile);

	CString		m_sFolder;				// of the script, ends with a backslash
	CString		m_sPacked;				// the archive to write
	int			m_nCompression;			// of everything that is not listed
	int			m_nPriority;
	bool		m_bDefaultInclude;		// extensions that are not listed
	bool		m_bDownload;
	bool		m_bRetail;
	bool		m_bCRC;
	bool		m_bHasGUID;
	GUID		m_GUID;
	bool		m_bCRCFile;
	bool		m_bSort;

	std::vector<CString>	m_RootFolders;
	TEntryList	m_FolderInclude;
	TEntryList	m_ExtensionInclude;
	TEntryList	m_FileInclude;
	TEntryList	m_FolderCompression;
	TEntryList	m_ExtensionCompression;
	TEntryList	m_FileCompression;
};

#endif
