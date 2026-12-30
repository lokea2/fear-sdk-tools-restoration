// CArchiveEditDoc: the document, an archive.
// The class name is from the exe. Function names that are also in the assertions of the build of 2007 are from there, the others are ours
#ifndef __ARCHIVEEDITDOC_H__
#define __ARCHIVEEDITDOC_H__

#include "Archive.h"
#include "ProgressDlg.h"
#include "ProgressExDlg.h"
#include "ArchiveStringUtils.h"
#include "ltstrutils.h"
#include <string>

class CArchiveConfig;
struct SInProcInfo;

// What the document tells its views. The paths are LPCTSTR and start with a backslash, those of folders end with one
#define WM_ARCHIVE_FILE_ADDED			(WM_APP + 30)	// wParam is a SArchiveFileInfo*
#define WM_ARCHIVE_FOLDER_ADDED			(WM_APP + 31)	// wParam is the folder
#define WM_ARCHIVE_FOLDER_CHANGED		(WM_APP + 32)	// wParam is the new current folder
#define WM_ARCHIVE_COMPRESSION_CHANGED	(WM_APP + 33)	// wParam is the file, lParam the level
#define WM_ARCHIVE_FILE_MOVED			(WM_APP + 34)	// wParam is the old, lParam the new path
#define WM_ARCHIVE_FILE_COPIED			(WM_APP + 35)	// wParam is the old, lParam the new path
#define WM_ARCHIVE_FOLDER_RENAMED		(WM_APP + 36)	// wParam is the old, lParam the new name
#define WM_ARCHIVE_FOLDER_COPIED		(WM_APP + 37)	// wParam is the old, lParam the new path
#define WM_ARCHIVE_FILE_DELETED			(WM_APP + 38)	// wParam is the file
#define WM_ARCHIVE_FOLDER_DELETED		(WM_APP + 39)	// wParam is the folder
#define WM_ARCHIVE_CHANGED				(WM_APP + 40)	// read everything again
#define WM_ARCHIVE_FILE_CUT				(WM_APP + 41)	// wParam is the file
#define WM_ARCHIVE_FILE_UNCUT			(WM_APP + 42)	// wParam is the file
#define WM_ARCHIVE_FOLDER_CUT			(WM_APP + 43)	// wParam is the folder
#define WM_ARCHIVE_FOLDER_UNCUT			(WM_APP + 44)	// wParam is the folder

struct SArchiveFileInfo
{
	SArchiveFileInfo(LPCTSTR pszFile, uint64 nPackedSize, uint64 nSize, int nCompression) :
		m_pszFile(pszFile), m_nPackedSize(nPackedSize), m_nSize(nSize), m_nCompression(nCompression) {}

	LPCTSTR	m_pszFile;
	uint64	m_nPackedSize;
	uint64	m_nSize;
	int		m_nCompression;
};

class CArchiveEditDoc : public CDocument
{
	DECLARE_DYNCREATE(CArchiveEditDoc)

protected:
	CArchiveEditDoc();

public:
	virtual ~CArchiveEditDoc();

	// called for the files and folders of a folder; the names are without the folder
	typedef void (*TFileFn)(const char* pszName, uint64 nPackedSize, uint64 nSize, int nCompression, bool bCut, void* pUser);
	typedef void (*TFolderFn)(const char* pszName, bool bCut, void* pUser);

	// a file of the archive and where it is written to
	typedef std::pair<std::wstring, std::wstring>	TExtractFile;
	typedef std::vector<TExtractFile>				TExtractFileList;

	// the document of the main window
	static CArchiveEditDoc* GetActive();

	virtual BOOL	OnNewDocument();
	virtual BOOL	OnOpenDocument(LPCTSTR lpszPathName);
	virtual BOOL	OnSaveDocument(LPCTSTR lpszPathName);
	virtual void	OnCloseDocument();
	virtual BOOL	IsModified();
	virtual void	SetModifiedFlag(BOOL bModified = TRUE);

	virtual void	OnIdle();

	// adds the files that the script lists to pszFolder of the archive
	virtual HRESULT	AddFiles(LPCTSTR pszFolder, CArchiveConfig& Config, CWnd* pWnd);
	virtual HRESULT	AddFiles(LPCTSTR pszFolder, LPCTSTR pszSourceFolder, CArchiveConfig* pConfig);
	// takes over the settings of a script
	virtual void	SetConfig(const CArchiveConfig& Config);

	HRESULT			SaveArchive(LPCTSTR pszFile, CWnd* pWnd);

	IArchiveTree*		GetArchiveTree() { return m_pArchiveTree; }

	// sends a message to all views
	LRESULT			NotifyViews(UINT nMessage, WPARAM wParam, LPARAM lParam);

	// the current folder
	LPCTSTR			GetActiveFolder() { return m_sFolder; }
	void			SetFolder(LPCTSTR pszFolder);
	bool			GoBack();
	bool			GoForward();
	bool			GoUp();
	bool			CanGoBack() { return m_Back.size() != 0; }
	bool			CanGoForward() { return m_Forward.size() != 0; }
	bool			IsInCurrentFolder(LPCTSTR pszFile);

	bool			RemoveCurrentFolder(CString& sPath);

	bool			EnumerateFilesInActiveFolder(TFileFn pfnCallback, void* pUser);
	bool			EnumerateFoldersInActiveFolder(TFolderFn pfnCallback, void* pUser);
	bool			EnumerateFolders(TFolderFn pfnCallback, void* pUser);

	bool			AddFilesWithinFolderToList(std::vector<CString>& Files, LPCTSTR pszFolder, LPCTSTR pszRoot, int* pnFolders);
	bool			CreateFullFileList(std::vector<CString>& Files);

	bool			SetCompressState(LPCTSTR pszFile, int nLevel);
	bool			CreateFolder(CString& sName, LPCTSTR pszFolder);
	bool			MoveFolder(LPCTSTR pszFolder, LPCTSTR pszNewName);
	bool			MoveFile(LPCTSTR pszFile, LPCTSTR pszNewFile);
	// pszFiles are the names one after the other, each one starts at a multiple of four bytes
	bool			CopyFilesFromInProcData(const SInProcInfo* pInfo, LPCTSTR pszSourceFolder, LPCTSTR pszFolder, LPCTSTR pszFiles, DROPEFFECT nEffect);

	// removes the files and folders from the archive
	bool			Delete(const std::vector<std::wstring>& Files, const std::vector<std::wstring>& Folders);

	// the views show the files and folders of a cut as ghosts
	void			SetCut(const std::vector<std::wstring>& Files, const std::vector<std::wstring>& Folders);
	void			ClearCut(const std::vector<std::wstring>& Files, const std::vector<std::wstring>& Folders);
	bool			IsFileCut(LPCTSTR pszFile);
	bool			IsFolderCut(LPCTSTR pszFolder);

	// asks for the destination
	HRESULT			Extract(std::vector<CString>& Files, LPCTSTR pszFolder);
	HRESULT			Extract(std::vector<CString>& Files, LPCTSTR pszDestination, LPCTSTR pszFolder, CWnd* pWnd, bool bAll);

	// extracts the file and opens it with its program
	HRESULT			ExecuteFileInActiveFolder(LPCTSTR pszName);

	// the functions of the progress dialogs
	static HRESULT	Progress_Load(CProgressEvents* pContext, void* pUser);
	static HRESULT	Progress_Save(CProgressExEvents* pContext, void* pUser);
	static HRESULT	Progress_AddFiles(CProgressEvents* pContext, void* pUser);
	static HRESULT	Progress_ExtractFiles(CProgressExEvents* pContext, void* pUser);
	static HRESULT	Progress_ExecuteFile(CProgressExEvents* pContext, void* pUser);
	static HRESULT	Progress_LoadCancel(bool bCancel, void* pUser);
	static HRESULT	Progress_SaveCancel(bool bCancel, void* pUser);
	static HRESULT	Progress_ExecuteFileCancel(bool bCancel, void* pUser);
	static HRESULT	Progress_ExtractFilesCancel(bool bCancel, void* pUser);

protected:
	HRESULT			AddFolder(CString sSourceFolder, CString sFolder, CProgressEvents* pContext, int* pnReplace, int nInclude, CArchiveConfig* pConfig);
	int				AskReplace(int nLastAnswer, LPCTSTR pszFile, uint64 nSize, LPCTSTR pszNewFile);
	HRESULT			OpenFile(LPCTSTR pszFile);

	// change the name to "Copy of ..." or "... (2)" until there is no such file or folder
	bool			MakeUniqueFile(CString& sFile);
	bool			MakeUniqueFolder(CString& sName, LPCTSTR pszFolder);
	bool			IsFolderNameFree(const CString& sName, LPCTSTR pszFolder);

	bool			CreateFolderList(LPCTSTR pszFiles, uint32 nFiles, std::vector<std::wstring>& Folders);
	bool			CreateFolders(LPCTSTR pszFile, std::vector<CString>* pCreated);
	void			DeleteTempFiles();

public:
	IArchiveTree*					m_pArchiveTree;
	CString						m_sFolder;		// the current one

protected:
	std::vector<std::wstring>	m_CutFiles;
	std::vector<std::wstring>	m_CutFolders;
	std::vector<CString>		m_Back;			// folders that were the current one
	std::vector<CString>		m_Forward;
	std::vector<CString>		m_TempFolders;	// made by ExecuteFileInActiveFolder, deleted with the document
	std::vector<CString>		m_TempFiles;

	DECLARE_MESSAGE_MAP()
};

#endif
