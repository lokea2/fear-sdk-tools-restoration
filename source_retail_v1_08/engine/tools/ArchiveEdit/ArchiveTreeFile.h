// CArchiveTreeFile: a file of the archive. File and class names follow those of the build of 2007, the member names are ours
#ifndef __ARCHIVETREEFILE_H__
#define __ARCHIVETREEFILE_H__

#include <string>
#include "ArchiveRef.h"

class CArchiveTreeFolder;

class CArchiveTreeFile : public CArchiveRef
{
public:
	// where the data of the file are
	enum EType
	{
		TYPE_DISK,		// in m_sSourceFile
		TYPE_PACKED,	// in the archive that was loaded
		TYPE_CRC,		// the file with the checksums, written last
	};

	CArchiveTreeFile();
	CArchiveTreeFile(const char* szName);
	virtual ~CArchiveTreeFile();

	const char*			GetName() const { return m_sName.c_str(); }
	// the exe shows that the sizes were read and set through functions (their names are ours)
	uint64				GetOffset() const { return m_nOffset; }
	uint64				GetCompressedSize() const { return m_nCompressedSize; }
	void				SetSize(uint64 nSize) { m_nSize = nSize; }

	CArchiveTreeFile*	Clone();
	void				SetParent(CArchiveTreeFolder* pParent);

	EType				m_eType;
	std::string			m_sName;
	std::wstring		m_sSourceFile;
	// with all folders, starts with a backslash
	std::string			m_sPath;
	uint64				m_nOffset;
	uint64				m_nCompressedSize;
	uint64				m_nSize;
	// compression level of the packed data and the one asked for
	int					m_nPackedCompression;
	int					m_nCompression;
	uint32				m_nCRC;
	CArchiveTreeFolder*	m_pParent;
};

inline CArchiveTreeFile::CArchiveTreeFile(const char* szName) :
	m_sName(szName)
{
	m_pParent = NULL;
	m_nOffset = 0;
	m_nCompressedSize = 0;
	m_nSize = 0;
	m_nPackedCompression = 0;
	m_nCompression = 0;
	m_nCRC = 0;
}

#endif
