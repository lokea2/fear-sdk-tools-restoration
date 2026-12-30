#include "stdafx.h"
#include "AssetFileList.h"

CAssetFileList::CAssetFileList()
{
}

CAssetFileList::~CAssetFileList()
{
	FreeFiles();
}

void CAssetFileList::FreeFiles()
{
	for(TFileList::iterator it = m_Files.begin(); it != m_Files.end(); it++)
		delete *it;
	m_Files.clear();
}

bool CAssetFileList::AddFile(const char* pszFilename, const char* pszPlatform)
{
	SFile* pFile = new SFile;
	if(!pFile)
		return false;

	pFile->m_sFilename = pszFilename;
	pFile->m_sPlatform = pszPlatform;
	m_Files.push_back(pFile);
	return true;
}

const char* CAssetFileList::GetFilename(uint32 nFile) const
{
	if(nFile >= m_Files.size())
		return NULL;
	return m_Files[nFile]->m_sFilename.c_str();
}

const char* CAssetFileList::GetPlatform(uint32 nFile) const
{
	if(nFile >= m_Files.size())
		return NULL;
	return m_Files[nFile]->m_sPlatform.c_str();
}
