// CArchiveTree: the archive library behind IArchiveTree.
// File name, class name, AddFolderEx, AddFileFromArchive, FindSubFolder, Get*InternalPath, Extract*_*, Save_* and m_pRootFolder, m_hFile
// come from the assertions of the build of 2007, the other names are ours
#ifndef __ARCHIVETREE_H__
#define __ARCHIVETREE_H__

#include <string>
#include <vector>
#include "Archive.h"
#include "ArchiveTreeEventHandler.h"
#include "ArchiveTreeFile.h"
#include "ArchiveTreeFolder.h"
#include "ArchiveFormat.h"
#include "StringTable.h"
#include "memblockallocator.h"	// its place here is our guess: Progress_ExtractFiles shows that a few more names stood in front of it

// folder and extension of the file with the checksums
extern const char* g_pszCRCFolder;
extern const char* g_pszCRCExtension;

typedef CStringTableTemplate<char, CStringTableHashCompare<char> > CStringTable;

class CArchiveTree : public IArchiveTree, public CArchiveTreeEventHandler
{
public:
	CArchiveTree();
	virtual ~CArchiveTree();

	virtual HRESULT	Advise(IArchiveEvents* pProgress, DWORD* pdwCookie);
	virtual HRESULT	Unadvise(DWORD dwCookie);
	virtual HRESULT	New();
	virtual HRESULT	Open(const wchar_t* pszFile);
	virtual HRESULT	Extract(const wchar_t* pszFolder, const wchar_t* pszDestination, VARIANT_BOOL bRecursive);
	virtual HRESULT	Save(const wchar_t* pszFile);
	virtual HRESULT	CreateFolder(const wchar_t* pszFolder);
	virtual HRESULT	DeleteFolder(const wchar_t* pszFolder);
	virtual HRESULT	AddFile(const wchar_t* pszFile, const wchar_t* pszSourceFile);
	virtual HRESULT	DeleteFile(const wchar_t* pszFile);
	virtual HRESULT	MoveFile(const wchar_t* pszFile, const wchar_t* pszNewFile);
	virtual HRESULT	CopyFile(const wchar_t* pszFile, const wchar_t* pszNewFile);
	virtual HRESULT	MoveFolder(const wchar_t* pszFolder, const wchar_t* pszNewName);
	virtual HRESULT	Unused1(const wchar_t* pszFile);
	virtual HRESULT	Unused2(const wchar_t* pszFile);
	virtual HRESULT	GetCompression(const wchar_t* pszFile, int* pnLevel);
	virtual HRESULT	SetCompression(const wchar_t* pszFile, int nLevel);
	virtual HRESULT	GetRootFolders(SAFEARRAY** ppFolders);
	virtual HRESULT	GetFolders(const wchar_t* pszFolder, SAFEARRAY** ppFolders);
	virtual HRESULT	GetFiles(const wchar_t* pszFolder, SAFEARRAY** ppFiles);
	virtual HRESULT	ExtractFileToMemory(const wchar_t* pszFile, char* pBuffer, DWORD nSize, int* pnRead);
	virtual HRESULT	ExtractFileToDisk(const wchar_t* pszFile, const wchar_t* pszDestination);
	virtual HRESULT	ExtractFileToStream(const wchar_t* pszFile, IStream** ppStream);
	virtual HRESULT	GetCompressedFileSize(const wchar_t* pszFile, uint32* pnHigh, uint32* pnLow);
	virtual HRESULT	GetUncompressedFileSize(const wchar_t* pszFile, uint32* pnHigh, uint32* pnLow);
	virtual HRESULT	SetCancel(VARIANT_BOOL bCancel);
	virtual HRESULT	ClearCancel();
	virtual HRESULT	GetSourceFile(const wchar_t* pszFile, BSTR* pbstrSourceFile);
	virtual HRESULT	FolderExists(const wchar_t* pszFolder);
	virtual HRESULT	FileExists(const wchar_t* pszFile);
	virtual HRESULT	IsRetail();
	virtual HRESULT	IsDownload();
	virtual HRESULT	HasCRC();
	virtual HRESULT	SetRetail(VARIANT_BOOL bRetail);
	virtual HRESULT	SetDownload(VARIANT_BOOL bDownload);
	virtual HRESULT	SetCRC(VARIANT_BOOL bCRC);
	virtual HRESULT	SetGUID(GUID Guid);
	virtual HRESULT	SetSort(VARIANT_BOOL bSort);

	bool			IsCancelled() const { return m_bCancel; }

protected:
	enum
	{
		FLAG_SAVED		= 1,	// the tree belongs to a file
		FLAG_CHANGED	= 2,	// files were changed since
	};

	enum { BUFFER_SIZE = 0x10000 };

	bool			Clear();
	HRESULT			Load(const wchar_t* pszFile);

	HRESULT			ExtractFileToMemory_Packed(CArchiveTreeFile* pFile, char* pBuffer, DWORD nSize, int* pnRead);
	HRESULT			ExtractFileToMemory_Disk(CArchiveTreeFile* pFile, char* pBuffer, DWORD nSize, int* pnRead);
	HRESULT			ExtractFileToDisk_Packed(CArchiveTreeFile* pFile, HANDLE hFile);
	HRESULT			ExtractFileToDisk_Disk(CArchiveTreeFile* pFile, HANDLE hFile);

	HRESULT			Save_UpdateHeader(const wchar_t* pszFile);
	HRESULT			Save_FileHeader(HANDLE hFile, const GUID& Guid, uint32 nStringTableSize, uint32 nFiles, uint32 nFolders);
	uint32			GetIndexForFolder(MPArchiveFolder* pFolderArray, uint32 nFolders, uint32 nFolderTotal, CStringTable& Strings, const char* szFolder, bool* pbFound);
	HRESULT			Save_CreateCoreHeader1(CArchiveTreeFolder* pFolder, MPArchiveFile* pFiles, MPArchiveFolder* pFolderArray, uint32& nFileAdded, uint32& nFolderAdded, uint32& nPathSize, uint32 nFileTotal, uint32 nFolderTotal, CStringTable& Strings, CArchiveTreeFolder::TFolderList& Folders);
	HRESULT			Save_ConnectFolders(CArchiveTreeFolder* pFolder, MPArchiveFolder* pFolderArray, uint32 nFolders, CStringTable& Strings, uint32* pnIndex);
	HRESULT			Save_BinaryData(HANDLE hFile, uint64& nOffset, CArchiveTreeFolder* pFolder, MPArchiveFile* pFiles, uint32& nFile, bool bRecursive);
	HRESULT			Save_BinaryData_Disk(HANDLE hFile, CArchiveTreeFile* pFile, MPArchiveFile* pEntry);
	HRESULT			Save_BinaryData_Packed(HANDLE hFile, CArchiveTreeFile* pFile, MPArchiveFile* pEntry);
	HRESULT			Save_UpdateFiles(CArchiveTreeFolder* pFolder, MPArchiveFile* pFiles, uint32& nFile);

	HRESULT			AddCRCFile(const GUID& Guid, CArchiveTreeFile** ppFile);
	HRESULT			RemoveCRCFile(const GUID& Guid);
	HRESULT			CreateCRCFile(const GUID& Guid, uint32 nFiles, uint32 nPathSize);
	HRESULT			WriteCRCData(HANDLE hFile, CArchiveTreeFolder* pFolder);
	HRESULT			Save_CRCFile(HANDLE hFile, const GUID& Guid, uint32 nFiles, CStringTable& Strings, CArchiveTreeFile* pFile, MPArchiveFile* pFiles, uint64& nOffset);

	HRESULT			AddFolder(const char* szFolder, CArchiveTreeFolder** ppFolder);
	HRESULT			AddFolderEx(const std::vector<std::string>& TokenizedList, uint32 nTokenCount, CArchiveTreeFolder** ppFolder);
	HRESULT			AddFileFromArchive(CArchiveTreeFolder* pParent, const char* szFileName, uint64 nOffset, uint64 nCompressedSize, uint64 nSize, int nCompression);
	HRESULT			FindFile(const char* szFile, CArchiveTreeFile** ppFile);
	HRESULT			FindSubFolder(const char* szFolder, CArchiveTreeFolder** ppFolder);

	HRESULT			GetFileInternalPath(CArchiveTreeFile* pFile, std::wstring& sPath);
	HRESULT			GetFolderInternalPath(CArchiveTreeFolder* pFolder, std::string& sPath);

	HRESULT			GetCRCFileName(const GUID& Guid, char* szFile, uint32 nSize);
	HRESULT			FindCRCFile(const GUID& Guid, CArchiveTreeFile** ppFile);

	bool			IsFolderEmpty(CArchiveTreeFolder* pFolder);
	HRESULT			CountFiles(uint32& nFiles, uint32& nFolders, CArchiveTreeFolder* pFolder);

	CArchiveTreeFolder*	m_pRootFolder;
	bool				m_bCancel;
	// progress of Save
	uint32				m_nTotalFiles;
	uint32				m_nProgressRange;
	uint32				m_nProgressStart;
	// the archive that the packed files are read from
	HANDLE				m_hFile;
	std::wstring		m_sFile;
	uint64				m_nFileSize;
	uint8*				m_pBuffer;
	uint32				m_nBufferSize;
	uint8*				m_pOutBuffer;
	uint32				m_nOutBufferSize;
	uint8*				m_pTempBuffer;
	uint32				m_nTempBufferSize;
	GUID				m_FileGuid;
	bool				m_bRetail;
	bool				m_bDownload;
	bool				m_bCRC;
	// m_Guid was set by SetGUID
	bool				m_bGuid;
	GUID				m_Guid;
	bool				m_bSort;
	uint32				m_nFlags;
};

#endif
