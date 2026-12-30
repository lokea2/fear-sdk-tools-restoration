// The library of the .Arch00 files. File name, class and method names are ours; the order and the arguments of the methods are those of the exe
#ifndef __ARCHIVE_H__
#define __ARCHIVE_H__

// Sink for the progress of the long operations. A sink returns E_NOTIMPL for what it cannot show.
class IArchiveEvents
{
public:
	virtual ~IArchiveEvents() {}

	virtual HRESULT	SetTitle(const wchar_t* pszTitle) = 0;
	virtual HRESULT	SetStatus(const wchar_t* pszStatus) = 0;
	virtual HRESULT	SetOperation(const wchar_t* pszStatus) = 0;
	virtual HRESULT	SetRangeStatus(int nMin, int nMax) = 0;
	virtual HRESULT	SetPositionStatus(int nPos) = 0;
	virtual HRESULT	SetRangeOperation(int nMin, int nMax) = 0;
	virtual HRESULT	SetPositionOperation(int nPos) = 0;
	// S_FALSE when nobody was asked
	virtual HRESULT	ShowMessage(const wchar_t* pszText, const wchar_t* pszTitle, UINT nType, int* pnResult) = 0;
};

class IArchiveTree
{
public:
	virtual ~IArchiveTree() {}

	virtual HRESULT	Advise(IArchiveEvents* pProgress, DWORD* pdwCookie) = 0;
	virtual HRESULT	Unadvise(DWORD dwCookie) = 0;

	virtual HRESULT	New() = 0;
	virtual HRESULT	Open(const wchar_t* pszFile) = 0;
	virtual HRESULT	Extract(const wchar_t* pszFolder, const wchar_t* pszDestination, VARIANT_BOOL bRecursive) = 0;
	virtual HRESULT	Save(const wchar_t* pszFile) = 0;

	virtual HRESULT	CreateFolder(const wchar_t* pszFolder) = 0;
	virtual HRESULT	DeleteFolder(const wchar_t* pszFolder) = 0;
	virtual HRESULT	AddFile(const wchar_t* pszFile, const wchar_t* pszSourceFile) = 0;
	virtual HRESULT	DeleteFile(const wchar_t* pszFile) = 0;
	virtual HRESULT	MoveFile(const wchar_t* pszFile, const wchar_t* pszNewFile) = 0;
	virtual HRESULT	CopyFile(const wchar_t* pszFile, const wchar_t* pszNewFile) = 0;
	virtual HRESULT	MoveFolder(const wchar_t* pszFolder, const wchar_t* pszNewName) = 0;

	// not implemented
	virtual HRESULT	Unused1(const wchar_t* pszFile) = 0;
	virtual HRESULT	Unused2(const wchar_t* pszFile) = 0;

	virtual HRESULT	GetCompression(const wchar_t* pszFile, int* pnLevel) = 0;
	virtual HRESULT	SetCompression(const wchar_t* pszFile, int nLevel) = 0;

	virtual HRESULT	GetRootFolders(SAFEARRAY** ppFolders) = 0;
	virtual HRESULT	GetFolders(const wchar_t* pszFolder, SAFEARRAY** ppFolders) = 0;
	virtual HRESULT	GetFiles(const wchar_t* pszFolder, SAFEARRAY** ppFiles) = 0;

	virtual HRESULT	ExtractFileToMemory(const wchar_t* pszFile, char* pBuffer, DWORD nSize, int* pnRead) = 0;
	virtual HRESULT	ExtractFileToDisk(const wchar_t* pszFile, const wchar_t* pszDestination) = 0;
	virtual HRESULT	ExtractFileToStream(const wchar_t* pszFile, IStream** ppStream) = 0;

	virtual HRESULT	GetCompressedFileSize(const wchar_t* pszFile, uint32* pnHigh, uint32* pnLow) = 0;
	virtual HRESULT	GetUncompressedFileSize(const wchar_t* pszFile, uint32* pnHigh, uint32* pnLow) = 0;

	virtual HRESULT	SetCancel(VARIANT_BOOL bCancel) = 0;
	virtual HRESULT	ClearCancel() = 0;

	virtual HRESULT	GetSourceFile(const wchar_t* pszFile, BSTR* pbstrSourceFile) = 0;
	// S_OK or E_FAIL
	virtual HRESULT	FolderExists(const wchar_t* pszFolder) = 0;
	virtual HRESULT	FileExists(const wchar_t* pszFile) = 0;

	virtual HRESULT	IsRetail() = 0;
	virtual HRESULT	IsDownload() = 0;
	virtual HRESULT	HasCRC() = 0;
	virtual HRESULT	SetRetail(VARIANT_BOOL bRetail) = 0;
	virtual HRESULT	SetDownload(VARIANT_BOOL bDownload) = 0;
	virtual HRESULT	SetCRC(VARIANT_BOOL bCRC) = 0;
	virtual HRESULT	SetGUID(GUID Guid) = 0;
	virtual HRESULT	SetSort(VARIANT_BOOL bSort) = 0;
};

#endif
