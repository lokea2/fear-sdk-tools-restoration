// CArchiveTreeFolder: a folder of the archive. File, class and method names come from the assertions of the build of 2007, the members are ours
#ifndef __ARCHIVETREEFOLDER_H__
#define __ARCHIVETREEFOLDER_H__

#include <string>
#include <vector>
#include <atlsafe.h>
#include "ArchiveRef.h"
#include "ArchiveTreeFile.h"
#include "ltstrutils.h"

class CArchiveTreeFolder : public CArchiveRef
{
public:
	typedef std::vector<CArchiveTreeFile*>		TFileList;
	typedef std::vector<CArchiveTreeFolder*>	TFolderList;

	CArchiveTreeFolder(const char* szName) : m_sName(szName), m_pParent(NULL) {}
	virtual ~CArchiveTreeFolder();

	const char*			GetName() const { return m_sName.c_str(); }

	// both lists are sorted by name
	bool				AddFile(CArchiveTreeFile* pFile);
	bool				RemoveFile(CArchiveTreeFile* pFile);
	bool				AddFolder(CArchiveTreeFolder* pFolder);
	bool				RemoveFolder(CArchiveTreeFolder* pFolder);
	void				RemoveAllFiles();

	CArchiveTreeFile*	FindFile(const char* szFile);
	CArchiveTreeFolder*	FindFolder(const char* szFolder);

	void				GetFolderNames(CComSafeArray<BSTR>& Names);
	void				GetFileNames(CComSafeArray<BSTR>& Names);
	// the paths of the folder and of everything below
	void				GetFolderPaths(CComSafeArray<BSTR>& Paths, std::string sPath);

	std::string			m_sName;
	TFileList			m_Files;
	TFolderList			m_Folders;
	CArchiveTreeFolder*	m_pParent;

protected:
	// the place of the name or, when it is missing, the place to insert it
	uint32				GetIndexForFile(const char* szFile, bool* pbFound);
	uint32				GetIndexForFolder(const char* szFolder, bool* pbFound);
};

inline uint32 CArchiveTreeFolder::GetIndexForFile(const char* szFile, bool* pbFound)
{
	if(pbFound)
		*pbFound = false;
	if(!szFile)
		return (uint32)-1;
	if(m_Files.empty())
		return 0;

	uint32 nLow = 0;
	uint32 nHigh = m_Files.size();
	uint32 nIndex = nHigh / 2;
	int nCompare;
	while(1)
	{
		nCompare = LTStrICmp(szFile, m_Files[nIndex]->GetName());
		if(nCompare == 0)
		{
			if(pbFound)
				*pbFound = true;
			return nIndex;
		}
		if(nCompare < 0)
			nHigh = nIndex;
		else
			nLow = nIndex;

		uint32 nNext = nLow + (nHigh - nLow) / 2;
		if(nIndex == nNext)
			break;
		nIndex = nNext;
	}
	return (nCompare > 0) ? nIndex + 1 : nIndex;
}

inline uint32 CArchiveTreeFolder::GetIndexForFolder(const char* szFolder, bool* pbFound)
{
	if(pbFound)
		*pbFound = false;
	if(!szFolder)
		return (uint32)-1;
	if(m_Folders.empty())
		return 0;

	uint32 nLow = 0;
	uint32 nHigh = m_Folders.size();
	uint32 nIndex = nHigh / 2;
	int nCompare;
	while(1)
	{
		nCompare = LTStrICmp(szFolder, m_Folders[nIndex]->GetName());
		if(nCompare == 0)
		{
			if(pbFound)
				*pbFound = true;
			return nIndex;
		}
		if(nCompare < 0)
			nHigh = nIndex;
		else
			nLow = nIndex;

		uint32 nNext = nLow + (nHigh - nLow) / 2;
		if(nIndex == nNext)
			break;
		nIndex = nNext;
	}
	return (nCompare > 0) ? nIndex + 1 : nIndex;
}

#endif
