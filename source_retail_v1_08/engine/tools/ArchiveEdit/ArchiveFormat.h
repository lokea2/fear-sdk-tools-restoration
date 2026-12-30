// The .Arch00 file: header, strings, folders, files, data. MPArchiveFolder is named in an assertion of the build of 2007, the other names are ours
#ifndef __ARCHIVEFORMAT_H__
#define __ARCHIVEFORMAT_H__

#define ARCHIVE_MAGIC		0x5241544C	// "LTAR"
#define ARCHIVE_VERSION		3

struct MPArchiveHeader
{
	uint32	m_nMagic;
	uint32	m_nVersion;
	uint32	m_nStringTableSize;
	uint32	m_nFolders;
	uint32	m_nFiles;
	uint32	m_bRetail;
	uint32	m_bDownload;
	uint32	m_bCRC;
	GUID	m_Guid;
};

struct MPArchiveFolder
{
	uint32	m_nName;
	// -1 when there is none
	uint32	m_nFirstFolder;
	uint32	m_nNextFolder;
	uint32	m_nFiles;
};

#pragma warning(push)
#pragma warning(disable:4103)
#include <pshpack4.h>
struct MPArchiveFile
{
	uint32	m_nName;
	uint64	m_nOffset;
	uint64	m_nCompressedSize;
	uint64	m_nSize;
	int		m_nCompression;
};
#include <poppack.h>
#pragma warning(pop)

#endif
