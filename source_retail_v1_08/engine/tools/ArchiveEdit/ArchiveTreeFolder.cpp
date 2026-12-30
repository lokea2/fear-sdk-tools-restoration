//------------------------------------------------------------------
// ArchiveTreeFolder.cpp
//
// A folder of the archive with its files and folders
//------------------------------------------------------------------
#include "stdafx.h"
#include "ArchiveTreeFolder.h"
#include <algorithm>

CArchiveTreeFolder::~CArchiveTreeFolder()
{
	for(uint32 nFolder = 0; nFolder < m_Folders.size(); ++nFolder)
	{
		m_Folders[nFolder]->m_pParent = NULL;
		m_Folders[nFolder]->Release();
	}
	m_Folders.resize(0);

	RemoveAllFiles();
}

CArchiveTreeFolder* CArchiveTreeFolder::FindFolder(const char* szFolder)
{
	bool bFound;
	uint32 nIndex = GetIndexForFolder(szFolder, &bFound);
	return bFound ? m_Folders[nIndex] : NULL;
}

CArchiveTreeFile* CArchiveTreeFolder::FindFile(const char* szFile)
{
	bool bFound;
	uint32 nIndex = GetIndexForFile(szFile, &bFound);
	return bFound ? m_Files[nIndex] : NULL;
}

bool CArchiveTreeFolder::AddFile(CArchiveTreeFile* pFile)
{
	if(!pFile)
		return false;

	bool bFound = false;
	uint32 nIndex = GetIndexForFile(pFile->GetName(), &bFound);
	if(!bFound)
	{
		pFile->AddRef();
		m_Files.insert(m_Files.begin() + nIndex, pFile);
		pFile->SetParent(this);
	}
	return true;
}

bool CArchiveTreeFolder::RemoveFile(CArchiveTreeFile* pFile)
{
	if(!pFile)
		return false;

	TFileList::iterator it = std::find(m_Files.begin(), m_Files.end(), pFile);
	if(it == m_Files.end())
		return false;

	m_Files.erase(it);
	pFile->SetParent(NULL);
	pFile->Release();
	return true;
}

bool CArchiveTreeFolder::AddFolder(CArchiveTreeFolder* pFolder)
{
	if(!pFolder)
		return false;

	bool bFound = false;
	uint32 nIndex = GetIndexForFolder(pFolder->GetName(), &bFound);
	if(!bFound)
	{
		pFolder->AddRef();
		pFolder->m_pParent = this;
		m_Folders.insert(m_Folders.begin() + nIndex, pFolder);
	}
	return true;
}

// unlike RemoveFile this leaves the parent in the folder
bool CArchiveTreeFolder::RemoveFolder(CArchiveTreeFolder* pFolder)
{
	if(!pFolder)
		return false;

	TFolderList::iterator it = std::find(m_Folders.begin(), m_Folders.end(), pFolder);
	if(it == m_Folders.end())
		return false;

	m_Folders.erase(it);
	pFolder->Release();
	return true;
}

void CArchiveTreeFolder::RemoveAllFiles()
{
	for(uint32 nFile = 0; nFile < m_Files.size(); ++nFile)
	{
		m_Files[nFile]->SetParent(NULL);
		m_Files[nFile]->Release();
	}
	m_Files.resize(0);
}

void CArchiveTreeFolder::GetFolderPaths(CComSafeArray<BSTR>& Paths, std::string sPath)
{
	sPath += m_sName.c_str();
	sPath += "\\";
	Paths.Add(CComBSTR(sPath.c_str()));

	for(uint32 nFolder = 0; nFolder < m_Folders.size(); ++nFolder)
		m_Folders[nFolder]->GetFolderPaths(Paths, sPath);
}

void CArchiveTreeFolder::GetFolderNames(CComSafeArray<BSTR>& Names)
{
	for(uint32 nFolder = 0; nFolder < m_Folders.size(); ++nFolder)
		Names.Add(CComBSTR(m_Folders[nFolder]->GetName()));
}

void CArchiveTreeFolder::GetFileNames(CComSafeArray<BSTR>& Names)
{
	for(uint32 nFile = 0; nFile < m_Files.size(); ++nFile)
		Names.Add(CComBSTR(m_Files[nFile]->GetName()));
}
