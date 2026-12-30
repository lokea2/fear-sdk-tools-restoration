//------------------------------------------------------------------
// ArchiveTreeFile.cpp
//
// A file of the archive
//------------------------------------------------------------------
#include "stdafx.h"
#include "ArchiveTreeFile.h"
#include "ArchiveTreeFolder.h"

CArchiveTreeFile::CArchiveTreeFile()
{
	m_pParent = NULL;
	m_nOffset = 0;
	m_nCompressedSize = 0;
	m_nSize = 0;
	m_nPackedCompression = 0;
	m_nCompression = 0;
	m_nCRC = 0;
}

CArchiveTreeFile::~CArchiveTreeFile()
{
}

// the checksum is not copied
CArchiveTreeFile* CArchiveTreeFile::Clone()
{
	CArchiveTreeFile* pFile = new CArchiveTreeFile;
	if(!pFile)
		return NULL;

	pFile->m_eType = m_eType;
	pFile->m_sName = m_sName;
	pFile->m_sSourceFile = m_sSourceFile;
	pFile->m_nOffset = m_nOffset;
	pFile->m_nCompressedSize = m_nCompressedSize;
	pFile->m_nSize = m_nSize;
	pFile->m_nPackedCompression = m_nPackedCompression;
	pFile->m_nCompression = m_nCompression;
	return pFile;
}

void CArchiveTreeFile::SetParent(CArchiveTreeFolder* pParent)
{
	m_pParent = pParent;
	if(!pParent)
		return;

	m_sPath = m_sName;
	while(pParent)
	{
		m_sPath.insert(0, pParent->GetName() + std::string("\\"));
		pParent = pParent->m_pParent;
	}
}
