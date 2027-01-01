//------------------------------------------------------------------
// ArchiveEditDoc.cpp
//
// The document: an archive, the current folder and what is cut
//------------------------------------------------------------------
#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "ArchiveConfig.h"
#include "ArchiveProgress.h"
#include "OleArchiveDataSource.h"
#include "ReplaceDlg.h"
#include "MFCUtil.h"
#include "ArchiveTree.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"
#include <atlconv.h>
#include <atlsafe.h>
#include <shlobj.h>
#include <algorithm>
#include <map>

// folders that GoBack remembers
#define MAX_BACK_FOLDERS	64

// what the threads get, m_pDoc is always the first member
struct SFileThread
{
	CArchiveEditDoc*	m_pDoc;
	LPCTSTR				m_pszFile;
};

struct SAddFilesThread
{
	CArchiveEditDoc*	m_pDoc;
	LPCTSTR				m_pszFolder;
	LPCTSTR				m_pszSourceFolder;
	CArchiveConfig*		m_pConfig;
};

struct SExtractThread
{
	CArchiveEditDoc*					m_pDoc;
	CArchiveEditDoc::TExtractFileList*	m_pFiles;
	LPCTSTR								m_pszDestination;
	bool								m_bAll;
};

struct SViewThread
{
	CArchiveEditDoc*	m_pDoc;
	LPCTSTR				m_pszFile;
	LPCTSTR				m_pszTempFile;
};

IMPLEMENT_DYNCREATE(CArchiveEditDoc, CDocument)

BEGIN_MESSAGE_MAP(CArchiveEditDoc, CDocument)
END_MESSAGE_MAP()

CArchiveEditDoc::CArchiveEditDoc()
{
	m_pArchiveTree = new CArchiveTree;
	m_sFolder = _T("\\");
}

CArchiveEditDoc::~CArchiveEditDoc()
{
	delete m_pArchiveTree;
	CArchiveEditApp::OnDocumentDeleted();
}

CArchiveEditDoc* CArchiveEditDoc::GetActive()
{
	CWinApp* pApp = AfxGetApp();
	if(!pApp)
		return NULL;
	CFrameWnd* pFrame = (CFrameWnd*)pApp->m_pMainWnd;
	if(!pFrame)
		return NULL;
	return (CArchiveEditDoc*)pFrame->GetActiveDocument();
}

HRESULT CArchiveEditDoc::Progress_LoadCancel(bool bCancel, void* pUser)
{
	CArchiveEditDoc* pThis = ((SFileThread*)pUser)->m_pDoc;
	if(!pThis)
		return E_INVALIDARG;
	if(!pThis->m_pArchiveTree)
		return E_FAIL;

	pThis->m_pArchiveTree->SetCancel(bCancel ? VARIANT_TRUE : VARIANT_FALSE);
	return S_OK;
}

HRESULT CArchiveEditDoc::Progress_SaveCancel(bool bCancel, void* pUser)
{
	CArchiveEditDoc* pThis = ((SFileThread*)pUser)->m_pDoc;
	if(!pThis)
		return E_INVALIDARG;
	if(!pThis->m_pArchiveTree)
		return E_FAIL;

	pThis->m_pArchiveTree->SetCancel(bCancel ? VARIANT_TRUE : VARIANT_FALSE);
	return S_OK;
}

HRESULT CArchiveEditDoc::Progress_Load(CProgressEvents* pContext, void* pUser)
{
	SFileThread* pThread = (SFileThread*)pUser;
	CArchiveEditDoc* pThis = pThread->m_pDoc;
	if(!pThis)
		return E_INVALIDARG;
	if(!pThis->m_pArchiveTree)
		return E_FAIL;

	CArchiveEvents Progress(pContext);
	DWORD dwCookie;
	HRESULT hResult = pThis->m_pArchiveTree->Advise(&Progress, &dwCookie);
	if(SUCCEEDED(hResult))
		hResult = pThis->m_pArchiveTree->Open(CComBSTR(pThread->m_pszFile));
	pThis->m_pArchiveTree->Unadvise(dwCookie);
	return hResult;
}

HRESULT CArchiveEditDoc::Progress_Save(CProgressExEvents* pContext, void* pUser)
{
	SFileThread* pThread = (SFileThread*)pUser;
	CArchiveEditDoc* pThis = pThread->m_pDoc;
	if(!pThis)
		return E_INVALIDARG;
	if(!pThis->m_pArchiveTree)
		return E_FAIL;

	CArchiveExEvents Progress(pContext);
	DWORD dwCookie;
	HRESULT hResult = pThis->m_pArchiveTree->Advise(&Progress, &dwCookie);
	if(SUCCEEDED(hResult))
		hResult = pThis->m_pArchiveTree->Save(CComBSTR(pThread->m_pszFile));
	pThis->m_pArchiveTree->Unadvise(dwCookie);
	return hResult;
}

BOOL CArchiveEditDoc::OnNewDocument()
{
	m_sFolder = _T("\\");
	m_CutFiles.resize(0);
	m_CutFolders.resize(0);
	m_Back.resize(0);
	m_Forward.resize(0);
	DeleteTempFiles();

	if(!CDocument::OnNewDocument())
		return FALSE;

	m_pArchiveTree->New();
	return TRUE;
}

BOOL CArchiveEditDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
	m_sFolder = _T("\\");
	m_CutFiles.resize(0);
	m_CutFolders.resize(0);
	m_Back.resize(0);
	m_Forward.resize(0);
	DeleteTempFiles();

	if(!CDocument::OnOpenDocument(lpszPathName))
		return FALSE;

	SFileThread Thread;
	Thread.m_pDoc = this;
	Thread.m_pszFile = lpszPathName;
	CWnd* pParent = theApp.m_wndParent.m_hWnd ? &theApp.m_wndParent : NULL;
	CProgressDlg Dialog(Progress_Load, Progress_LoadCancel, &Thread, pParent);
	Dialog.DoModal();
	if(FAILED(Dialog.m_hResult))
	{
		if(!theApp.m_bSilent)
			CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, IDS_LOAD_ERROR_TITLE, IDS_LOAD_ERROR, lpszPathName);
		theApp.m_hResult = Dialog.m_hResult;
		return OnNewDocument();
	}
	return TRUE;
}

BOOL CArchiveEditDoc::OnSaveDocument(LPCTSTR lpszPathName)
{
	SFileThread Thread;
	Thread.m_pDoc = this;
	Thread.m_pszFile = lpszPathName;
	CProgressExDlg Dialog(Progress_Save, Progress_SaveCancel, &Thread);
	Dialog.DoModal();
	if(SUCCEEDED(Dialog.m_hResult))
	{
		if(lpszPathName)
		{
			TCHAR szName[_MAX_FNAME];
			TCHAR szExt[_MAX_EXT];
			_tsplitpath(lpszPathName, NULL, NULL, szName, szExt);
			CString sTitle(szName);
			sTitle += szExt;
			SetTitle(sTitle);
		}
		SetModifiedFlag(FALSE);
		NotifyViews(WM_ARCHIVE_CHANGED, 0, 0);
		return TRUE;
	}
	return FALSE;
}

HRESULT CArchiveEditDoc::SaveArchive(LPCTSTR pszFile, CWnd* pWnd)
{
	SFileThread Thread;
	Thread.m_pDoc = this;
	Thread.m_pszFile = pszFile;
	CProgressExDlg Dialog(Progress_Save, Progress_SaveCancel, &Thread, pWnd);
	Dialog.DoModal();
	return Dialog.m_hResult;
}

void CArchiveEditDoc::OnCloseDocument()
{
	DeleteTempFiles();
	CDocument::OnCloseDocument();
}

BOOL CArchiveEditDoc::IsModified()
{
	return m_bModified;
}

void CArchiveEditDoc::SetModifiedFlag(BOOL bModified)
{
	m_bModified = bModified;
	if(theApp.m_pMainWnd)
		theApp.m_pMainWnd->PostMessage(WM_APP + 130);
}

void CArchiveEditDoc::OnIdle()
{
	UpdateAllViews(NULL, 3);
}

void CArchiveEditDoc::SetConfig(const CArchiveConfig& Config)
{
	m_pArchiveTree->SetRetail(Config.m_bRetail ? VARIANT_TRUE : VARIANT_FALSE);
	m_pArchiveTree->SetDownload(Config.m_bDownload ? VARIANT_TRUE : VARIANT_FALSE);
	m_pArchiveTree->SetCRC(Config.m_bCRC ? VARIANT_TRUE : VARIANT_FALSE);
	if(Config.m_bHasGUID)
		m_pArchiveTree->SetGUID(Config.m_GUID);
	m_pArchiveTree->SetSort(Config.m_bCRCFile ? VARIANT_TRUE : VARIANT_FALSE);
}

LRESULT CArchiveEditDoc::NotifyViews(UINT nMessage, WPARAM wParam, LPARAM lParam)
{
	POSITION pos = GetFirstViewPosition();
	while(pos)
	{
		CView* pView = GetNextView(pos);
		::SendMessage(pView->GetSafeHwnd(), nMessage, wParam, lParam);
	}
	return 0;
}

bool CArchiveEditDoc::IsInCurrentFolder(LPCTSTR pszFile)
{
	CString sFile(pszFile);
	sFile.Replace(_T('/'), _T('\\'));
	int nLength = sFile.ReverseFind(_T('\\'));
	if(nLength == -1)
		nLength = sFile.GetLength();

	if(LTSubStrIEquals(m_sFolder, sFile, nLength))
		return true;
	return false;
}

bool CArchiveEditDoc::RemoveCurrentFolder(CString& sPath)
{
	if(LTSubStrIEquals(m_sFolder, sPath, m_sFolder.GetLength()))
	{
		sPath.Delete(0, m_sFolder.GetLength());
		return true;
	}
	return false;
}

bool CArchiveEditDoc::SetCompressState(LPCTSTR pszFile, int nLevel)
{
	if(!GetArchiveTree())
		return false;

	HRESULT hResult = m_pArchiveTree->SetCompression(CComBSTR(pszFile), nLevel);
	if(FAILED(hResult))
		return false;

	NotifyViews(WM_ARCHIVE_COMPRESSION_CHANGED, (WPARAM)pszFile, nLevel);
	SetModifiedFlag();
	return true;
}

bool CArchiveEditDoc::MoveFolder(LPCTSTR pszFolder, LPCTSTR pszNewName)
{
	if(!GetArchiveTree())
		return false;

	HRESULT hResult = m_pArchiveTree->MoveFolder(CComBSTR(pszFolder), CComBSTR(pszNewName));
	if(FAILED(hResult))
		return false;

	NotifyViews(WM_ARCHIVE_FOLDER_RENAMED, (WPARAM)pszFolder, (LPARAM)pszNewName);
	SetModifiedFlag();
	return true;
}

bool CArchiveEditDoc::MoveFile(LPCTSTR pszFile, LPCTSTR pszNewFile)
{
	if(!GetArchiveTree())
		return false;

	CString sNewFile(pszNewFile);
	MakeUniqueFile(sNewFile);
	HRESULT hResult = m_pArchiveTree->MoveFile(CComBSTR(pszFile), CComBSTR(sNewFile));
	if(FAILED(hResult))
		return false;

	NotifyViews(WM_ARCHIVE_FILE_MOVED, (WPARAM)pszFile, (LPARAM)(LPCTSTR)sNewFile);
	SetModifiedFlag();
	return true;
}

int CArchiveEditDoc::AskReplace(int nLastAnswer, LPCTSTR pszFile, uint64 nSize, LPCTSTR pszNewFile)
{
	if(nLastAnswer == IDC_YES_TO_ALL)
		return nLastAnswer;
	if(nLastAnswer == IDCANCEL)
		return nLastAnswer;

	uint64 nNewSize = 0;
	HANDLE hFile = CreateFile(pszNewFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if(hFile != INVALID_HANDLE_VALUE)
	{
		DWORD nHigh = 0;
		DWORD nLow = GetFileSize(hFile, &nHigh);
		nNewSize = ((uint64)nHigh << 32) | nLow;
		CloseHandle(hFile);
	}

	CReplaceDlg Dialog(pszFile, nSize, nNewSize);
	return Dialog.DoModal();
}

HRESULT CArchiveEditDoc::AddFolder(CString sSourceFolder, CString sFolder, CProgressEvents* pContext, int* pnReplace, int nInclude, CArchiveConfig* pConfig)
{
	bool bCancel = pContext->m_bCancel;
	if(bCancel)
		return E_FAIL;

	int nListed = nInclude;
	if(pConfig->GetFolderInclude(sSourceFolder, nListed))
		nInclude = nListed;

	WIN32_FIND_DATA FindData;
	HANDLE hFind = FindFirstFile(sSourceFolder + _T("*.*"), &FindData);
	if(hFind == INVALID_HANDLE_VALUE)
		return S_OK;

	int nFolderCompression = 0;
	bool bFolderFound = false;
	if(pConfig)
		nFolderCompression = pConfig->GetFolderCompression(sSourceFolder, bFolderFound);

	CString sSubSource;
	CString sSubFolder;
	do
	{
		if(pContext->m_bCancel)
		{
			FindClose(hFind);
			return E_FAIL;
		}

		if(_tcscmp(FindData.cFileName, _T(".")) == 0 || _tcscmp(FindData.cFileName, _T("..")) == 0)
			continue;

		if(FindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			sSubFolder = sFolder;
			sSubFolder += FindData.cFileName;
			sSubSource = sSourceFolder;
			sSubSource += FindData.cFileName;
			sSubSource += _T("\\");

			int nSubInclude;
			if(nInclude & CArchiveConfig::INCLUDE_FOLDERS)
				nSubInclude = nInclude | CArchiveConfig::INCLUDE_FILES;
			else
				nSubInclude = nInclude & ~CArchiveConfig::INCLUDE_FILES;
			if(pConfig && !pConfig->GetFolderInclude(sSubSource, nSubInclude))
			{
				if(nInclude & CArchiveConfig::INCLUDE_FOLDERS)
					nSubInclude = nInclude | CArchiveConfig::INCLUDE_FILES;
				else
					nSubInclude = nInclude & ~CArchiveConfig::INCLUDE_FILES;
			}

			sSubFolder += _T("\\");
			AddFolder(sSubSource, sSubFolder, pContext, pnReplace, nSubInclude, pConfig);
		}
		else if(nInclude & CArchiveConfig::INCLUDE_FILES)
		{
			CString sFile(sFolder + FindData.cFileName);
			CString sSource(sSourceFolder + FindData.cFileName);

			CString sStatus(_T("Importing: "));
			sStatus += sSource;
			pContext->SetStatus(sStatus);

			if(pConfig && !pConfig->IsExtensionIncluded(sSource))
				continue;

			uint32 nHigh = 0;
			uint32 nLow = 0;
			HRESULT hResult = m_pArchiveTree->GetUncompressedFileSize(CComBSTR(sFile), &nHigh, &nLow);
			if(SUCCEEDED(hResult))
			{
				uint64 nSize = ((uint64)nHigh << 32) | nLow;
				*pnReplace = AskReplace(*pnReplace, FindData.cFileName, nSize, sSource);
				switch(*pnReplace)
				{
				case IDCANCEL:
					return E_FAIL;
				case IDNO:
					continue;
				}

				m_pArchiveTree->DeleteFile(CComBSTR(sFile));
				NotifyViews(WM_ARCHIVE_FILE_DELETED, (WPARAM)(LPCTSTR)sFile, 0);
				SetModifiedFlag();
			}

			m_pArchiveTree->AddFile(CComBSTR(sFile), CComBSTR(sSource));
			if(pConfig)
			{
				int nLevel = pConfig->GetFileCompression(sSource, nFolderCompression, bFolderFound);
				m_pArchiveTree->SetCompression(CComBSTR(sFile), nLevel);
			}

			nLow = nHigh = 0;
			m_pArchiveTree->GetCompressedFileSize(CComBSTR(sFile), &nHigh, &nLow);
			uint64 nPackedSize = ((uint64)nHigh << 32) | nLow;

			nLow = nHigh = 0;
			m_pArchiveTree->GetUncompressedFileSize(CComBSTR(sFile), &nHigh, &nLow);
			uint64 nSize = ((uint64)nHigh << 32) | nLow;

			int nCompression = 0;
			m_pArchiveTree->GetCompression(CComBSTR(sFile), &nCompression);

			SArchiveFileInfo Info(sFile, nPackedSize, nSize, nCompression);
			NotifyViews(WM_ARCHIVE_FILE_ADDED, (WPARAM)&Info, 0);
			SetModifiedFlag();
		}
	}
	while(FindNextFile(hFind, &FindData));

	FindClose(hFind);
	return S_OK;
}

HRESULT CArchiveEditDoc::Progress_AddFiles(CProgressEvents* pContext, void* pUser)
{
	if(!pUser)
		return E_INVALIDARG;
	SAddFilesThread* pThread = (SAddFilesThread*)pUser;
	if(!pThread)
		return E_INVALIDARG;

	CArchiveEditDoc* pThis = pThread->m_pDoc;
	LPCTSTR pszFolder = pThread->m_pszFolder;
	LPCTSTR pszSourceFolder = pThread->m_pszSourceFolder;
	CArchiveConfig* pConfig = pThread->m_pConfig;
	IArchiveTree* pArchive = pThis->m_pArchiveTree;
	if(pConfig)
	{

	uint32 nSourceLength = LTStrLen(pszSourceFolder);
	pContext->SetTitle(_T("Import"));
	pContext->SetMarquee(true);
	if(pContext->m_bCancel)
		return E_FAIL;

	if(pArchive && pConfig->m_bSort)
	{
		bool bDownload = pConfig->m_bDownload;
		pArchive->SetDownload(bDownload ? VARIANT_TRUE : VARIANT_FALSE);
		bool bRetail = pConfig->m_bRetail;
		pArchive->SetRetail(bRetail ? VARIANT_TRUE : VARIANT_FALSE);
	}

	HRESULT hResult = S_OK;
	int nReplace = IDOK;
	pConfig->BuildRootFolders();
	CString sConfigFolder((LPCTSTR)pConfig->m_sFolder);
	for(uint32 nFolder = 0; nFolder < pConfig->m_RootFolders.size(); ++nFolder)
	{
		CString sRootFolder((LPCTSTR)pConfig->m_RootFolders[nFolder]);
		sRootFolder.Delete(0, sConfigFolder.GetLength());
		hResult = pThis->AddFolder((LPCTSTR)pConfig->m_RootFolders[nFolder], pszFolder + sRootFolder, pContext, &nReplace, 0, pConfig);
		if(FAILED(hResult))
			return hResult;
	}

	CString sSource;
	CString sFile;
	for(uint32 nFile = 0; nFile < pConfig->m_FileInclude.size(); ++nFile)
	{
		const CArchiveConfig::SEntry& Entry = pConfig->m_FileInclude[nFile];
		LPCTSTR pszName = Entry.m_sName;
		sSource = pszSourceFolder;
		sSource += pszName;
		sFile = pszFolder;
		sFile += pszName;

		bool bInclude = Entry.m_nValue != 0;
		uint32 nHigh = 0;
		uint32 nLow = 0;
		HRESULT hExists = pArchive->GetUncompressedFileSize(CComBSTR(sFile), &nHigh, &nLow);
		bool bExists = SUCCEEDED(hExists);
		if(bInclude && bExists)
			continue;
		if(!bInclude && !bExists)
			continue;
		if(bInclude)
		{
			pArchive->AddFile(CComBSTR(sFile), sSource);
			int nLevel = pConfig->GetCompression(Entry.m_sName);
			pArchive->SetCompression(CComBSTR(sFile), nLevel);

			nLow = nHigh = 0;
			pArchive->GetCompressedFileSize(CComBSTR(sFile), &nHigh, &nLow);
			uint64 nPackedSize = ((uint64)nHigh << 32) | nLow;

			nLow = nHigh = 0;
			pArchive->GetUncompressedFileSize(CComBSTR(sFile), &nHigh, &nLow);
			uint64 nSize = ((uint64)nHigh << 32) | nLow;

			int nCompression = 0;
			pArchive->GetCompression(CComBSTR(sFile), &nCompression);

			SArchiveFileInfo Info(sFile, nPackedSize, nSize, nCompression);
			pThis->NotifyViews(WM_ARCHIVE_FILE_ADDED, (WPARAM)&Info, 0);
			pThis->SetModifiedFlag();
		}
		else
			pArchive->DeleteFile(CComBSTR(sFile));
	}
	return hResult;
	}
	return E_INVALIDARG;
}

HRESULT CArchiveEditDoc::AddFiles(LPCTSTR pszFolder, CArchiveConfig& Config, CWnd* pWnd)
{
	LPCTSTR pszSourceFolder = Config.m_sFolder;
	SAddFilesThread Thread;
	Thread.m_pDoc = this;
	Thread.m_pszFolder = pszFolder;
	Thread.m_pszSourceFolder = pszSourceFolder;
	Thread.m_pConfig = &Config;
	CProgressDlg Dialog(Progress_AddFiles, NULL, &Thread, pWnd);
	Dialog.DoModal();
	NotifyViews(WM_ARCHIVE_CHANGED, 0, 0);
	return Dialog.m_hResult;
}

HRESULT CArchiveEditDoc::AddFiles(LPCTSTR pszFolder, LPCTSTR pszSourceFolder, CArchiveConfig* pConfig)
{
	SAddFilesThread Thread;
	Thread.m_pDoc = this;
	Thread.m_pszFolder = pszFolder;
	Thread.m_pszSourceFolder = pszSourceFolder;
	Thread.m_pConfig = pConfig;
	CProgressDlg Dialog(Progress_AddFiles, NULL, &Thread);
	Dialog.DoModal();
	return Dialog.m_hResult;
}

HRESULT CArchiveEditDoc::OpenFile(LPCTSTR pszFile)
{
	HINSTANCE hInstance = ShellExecute(AfxGetMainWnd()->GetSafeHwnd(), NULL, pszFile, NULL, NULL, SW_SHOWNORMAL);
	if((UINT)hInstance < 32)
	{
		if((UINT)hInstance != SE_ERR_NOASSOC)
			return E_FAIL;

		switch(CMFCUtil::MessageBox(AfxGetMainWnd(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2, IDS_EXECUTE_FAILED_TITLE, IDS_EXECUTE_FAILED))
		{
		case IDYES:
			{
				CString sCommand(_T("notepad.exe "));
				sCommand += pszFile;
				WinExec(MPT2CA(sCommand), SW_SHOWNORMAL);
			}
			break;
		case IDNO:
			return E_FAIL;
		}
	}
	return S_OK;
}

HRESULT CArchiveEditDoc::Progress_ExecuteFile(CProgressExEvents* pContext, void* pUser)
{
	SViewThread* pThread = (SViewThread*)pUser;
	CArchiveEditDoc* pThis = pThread->m_pDoc;
	if(!pThis)
		return E_INVALIDARG;
	if(!pThis->m_pArchiveTree)
		return E_FAIL;

	pContext->SetRangeStatus(0, 1);
	pContext->SetPositionStatus(1);

	CArchiveExEvents Progress(pContext);
	DWORD dwCookie;
	HRESULT hResult = pThis->m_pArchiveTree->Advise(&Progress, &dwCookie);
	if(SUCCEEDED(hResult))
	{
		pThis->m_pArchiveTree->ClearCancel();
		hResult = pThis->m_pArchiveTree->ExtractFileToDisk(CComBSTR(pThread->m_pszFile), CComBSTR(pThread->m_pszTempFile));
		if(SUCCEEDED(hResult))
			hResult = pThis->OpenFile(pThread->m_pszTempFile);
	}
	pThis->m_pArchiveTree->Unadvise(dwCookie);
	return hResult;
}

HRESULT CArchiveEditDoc::Progress_ExecuteFileCancel(bool bCancel, void* pUser)
{
	CArchiveEditDoc* pThis = ((SViewThread*)pUser)->m_pDoc;
	if(!pThis)
		return E_INVALIDARG;
	if(!pThis->m_pArchiveTree)
		return E_FAIL;

	pThis->m_pArchiveTree->SetCancel(bCancel ? VARIANT_TRUE : VARIANT_FALSE);
	return S_OK;
}

bool CArchiveEditDoc::IsFolderNameFree(const CString& sName, LPCTSTR pszFolder)
{
	SAFEARRAY* pFolders = NULL;
	HRESULT hResult = m_pArchiveTree->GetFolders(CComBSTR(pszFolder), &pFolders);
	if(FAILED(hResult))
		return true;
	if(!pFolders)
		return true;

	CComSafeArray<BSTR> Folders;
	Folders.Attach(pFolders);
	for(LONG nFolder = 0; nFolder < (LONG)Folders.GetCount(); ++nFolder)
	{
		if(LTStrIEquals(Folders[nFolder], sName))
		{
			Folders.Detach();
			SafeArrayDestroy(pFolders);
			return false;
		}
	}
	Folders.Detach();
	SafeArrayDestroy(pFolders);
	return true;
}

bool CArchiveEditDoc::MakeUniqueFile(CString& sFile)
{
	CString sFolder(sFile);
	sFolder.Replace(_T('/'), _T('\\'));
	int nSeparator = sFolder.ReverseFind(_T('\\'));
	if(nSeparator != -1)
		sFolder.Delete(nSeparator + 1, sFolder.GetLength());

	SAFEARRAY* pFiles = NULL;
	HRESULT hResult = m_pArchiveTree->GetFiles(CComBSTR(sFolder), &pFiles);
	if(FAILED(hResult) || !pFiles)
		return true;

	CComSafeArray<BSTR> Files;
	Files.Attach(pFiles);

	CString sName(sFile);
	if(nSeparator != -1)
		sName.Delete(0, nSeparator + 1);

	CString sNewName;
	uint32 nCopy = 0;
	TCHAR szCopy[] = _T("Copy ");
	TCHAR szOf[] = _T("of ");
	TCHAR szCopyOf[] = _T("Copy of ");
	TCHAR szCopyNumber[] = _T("Copy (%d) of ");

	// a copy of a copy gets the next number
	if(LTSubStrEquals(sName, szCopy, 5))
	{
		sName.Delete(0, 5);
		if(sName.GetAt(0) == _T('('))
		{
			int nEnd = sName.Find(_T(')'));
			if(nEnd != -1)
			{
				sName.Delete(0);
				nCopy = _ttoi(sName);
				sName.Delete(0, nEnd + 1);
			}
			if(LTSubStrEquals(sName, szOf, 3))
				sName.Delete(0, 3);
		}
		else
		{
			if(LTSubStrEquals(sName, szOf, 3))
				sName.Delete(0, 3);
		}
	}

	while(true)
	{
		if(nCopy == 1)
			sNewName = szCopyOf;
		else if(nCopy > 1)
			sNewName.Format(szCopyNumber, nCopy);
		sNewName += sName;
		++nCopy;

		bool bFound = false;
		for(LONG nFile = 0; nFile < (LONG)Files.GetCount(); ++nFile)
		{
			if(LTStrIEquals(Files[nFile], sNewName))
			{
				bFound = true;
				break;
			}
		}
		if(!bFound)
			break;
	}

	sFile = sFolder + sNewName;
	Files.Detach();
	SafeArrayDestroy(pFiles);
	return true;
}

bool CArchiveEditDoc::MakeUniqueFolder(CString& sName, LPCTSTR pszFolder)
{
	CString sNewName(sName);
	int nNumber = 2;
	while(!IsFolderNameFree(sNewName, pszFolder))
		sNewName.Format(_T("%s (%d)"), sName, nNumber++);
	sName = sNewName;
	return true;
}

bool CArchiveEditDoc::CreateFolder(CString& sName, LPCTSTR pszFolder)
{
	MakeUniqueFolder(sName, pszFolder);
	std::wstring sPath(pszFolder);
	sPath += sName;
	m_pArchiveTree->CreateFolder(CComBSTR(sPath.c_str()));
	NotifyViews(WM_ARCHIVE_FOLDER_ADDED, (WPARAM)sPath.c_str(), 0);
	SetModifiedFlag();
	return true;
}

bool CArchiveEditDoc::Delete(const std::vector<std::wstring>& Files, const std::vector<std::wstring>& Folders)
{
	if(!GetArchiveTree())
		return false;

	for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
	{
		HRESULT hResult = m_pArchiveTree->DeleteFile(CComBSTR(Files[nFile].c_str()));
		if(SUCCEEDED(hResult))
		{
			NotifyViews(WM_ARCHIVE_FILE_DELETED, (WPARAM)Files[nFile].c_str(), 0);
			SetModifiedFlag();
		}
	}
	for(uint32 nFolder = 0; nFolder < Folders.size(); ++nFolder)
	{
		HRESULT hResult = m_pArchiveTree->DeleteFolder(CComBSTR(Folders[nFolder].c_str()));
		if(SUCCEEDED(hResult))
		{
			NotifyViews(WM_ARCHIVE_FOLDER_DELETED, (WPARAM)Folders[nFolder].c_str(), 0);
			SetModifiedFlag();
		}
	}
	return true;
}

bool CArchiveEditDoc::IsFileCut(LPCTSTR pszFile)
{
	for(uint32 nFile = 0; nFile < m_CutFiles.size(); ++nFile)
	{
		if(LTStrIEquals(pszFile, m_CutFiles[nFile].c_str()))
			return true;
	}
	return false;
}

bool CArchiveEditDoc::IsFolderCut(LPCTSTR pszFolder)
{
	for(uint32 nFolder = 0; nFolder < m_CutFolders.size(); ++nFolder)
	{
		if(LTStrIEquals(pszFolder, m_CutFolders[nFolder].c_str()))
			return true;
	}
	return false;
}

bool CArchiveEditDoc::EnumerateFilesInActiveFolder(TFileFn pfnCallback, void* pUser)
{
	if(!pfnCallback || !m_pArchiveTree)
		return false;

	SAFEARRAY* pFiles = NULL;
	HRESULT hResult = m_pArchiveTree->GetFiles(CComBSTR(m_sFolder), &pFiles);
	if(FAILED(hResult))
		return false;

	if(pFiles)
	{
		CComSafeArray<BSTR> Files;
		Files.Attach(pFiles);
		for(LONG nFile = 0; nFile < (LONG)Files.GetCount(); ++nFile)
		{
			std::wstring sFile;
			LPCTSTR pszName = Files[nFile];
			sFile = m_sFolder;
			sFile += pszName;

			uint32 nHigh = 0;
			uint32 nLow = 0;
			m_pArchiveTree->GetCompressedFileSize(CComBSTR(sFile.c_str()), &nHigh, &nLow);
			uint64 nPackedSize = ((uint64)nHigh << 32) | nLow;

			nLow = nHigh = 0;
			m_pArchiveTree->GetUncompressedFileSize(CComBSTR(sFile.c_str()), &nHigh, &nLow);
			uint64 nSize = ((uint64)nHigh << 32) | nLow;

			int nCompression = 0;
			m_pArchiveTree->GetCompression(CComBSTR(sFile.c_str()), &nCompression);

			pfnCallback(MPT2CA(Files[nFile]), nPackedSize, nSize, nCompression, IsFileCut(sFile.c_str()), pUser);
		}
		Files.Detach();
		SafeArrayDestroy(pFiles);
	}
	return true;
}

bool CArchiveEditDoc::EnumerateFoldersInActiveFolder(TFolderFn pfnCallback, void* pUser)
{
	if(!pfnCallback || !m_pArchiveTree)
		return false;

	SAFEARRAY* pFolders = NULL;
	HRESULT hResult = m_pArchiveTree->GetFolders(CComBSTR(m_sFolder), &pFolders);
	if(FAILED(hResult))
		return false;

	if(pFolders)
	{
		CComSafeArray<BSTR> Folders;
		Folders.Attach(pFolders);
		std::wstring sFolder;
		for(LONG nFolder = 0; nFolder < (LONG)Folders.GetCount(); ++nFolder)
		{
			sFolder = m_sFolder;
			sFolder += Folders[nFolder];
			sFolder += _T("\\");
			pfnCallback(MPT2CA(Folders[nFolder]), IsFolderCut(sFolder.c_str()), pUser);
		}
		Folders.Detach();
		SafeArrayDestroy(pFolders);
	}
	return true;
}

bool CArchiveEditDoc::EnumerateFolders(TFolderFn pfnCallback, void* pUser)
{
	if(!pfnCallback || !m_pArchiveTree)
		return false;

	SAFEARRAY* pFolders = NULL;
	HRESULT hResult = m_pArchiveTree->GetRootFolders(&pFolders);
	if(FAILED(hResult))
		return false;
	if(!pFolders)
		return true;

	CComSafeArray<BSTR> Folders;
	Folders.Attach(pFolders);
	for(LONG nFolder = 0; nFolder < (LONG)Folders.GetCount(); ++nFolder)
		pfnCallback(MPT2CA(Folders[nFolder]), IsFolderCut(Folders[nFolder]), pUser);
	Folders.Detach();
	SafeArrayDestroy(pFolders);
	return true;
}

// the next name in a list of names
static LPCTSTR GetNextName(LPCTSTR pszName)
{
	return (LPCTSTR)((LPCSTR)pszName + (((LTStrLen(pszName) + 1) * sizeof(TCHAR) + 3) & ~3));
}

bool CArchiveEditDoc::CreateFolderList(LPCTSTR pszFiles, uint32 nFiles, std::vector<std::wstring>& Folders)
{
	for(uint32 nFile = 0; nFile < nFiles; ++nFile)
	{
		LPCTSTR pszFile = pszFiles;
		pszFiles = GetNextName(pszFiles);

		CString sFolder(pszFile);
		sFolder.Replace(_T('/'), _T('\\'));
		int nSeparator = sFolder.ReverseFind(_T('\\'));
		if(nSeparator != -1)
			sFolder.Delete(nSeparator + 1, sFolder.GetLength());

		std::vector<std::wstring>::iterator itFolder = std::lower_bound(Folders.begin(), Folders.end(), (LPCTSTR)sFolder);
		if(itFolder == Folders.end() || !(*itFolder == (LPCTSTR)sFolder))
			Folders.insert(itFolder, (LPCTSTR)sFolder);
	}
	return true;
}

void CArchiveEditDoc::SetCut(const std::vector<std::wstring>& Files, const std::vector<std::wstring>& Folders)
{
	m_CutFiles = Files;
	m_CutFolders = Folders;
	for(uint32 nFolder = 0; nFolder < Folders.size(); ++nFolder)
		NotifyViews(WM_ARCHIVE_FOLDER_CUT, (WPARAM)Folders[nFolder].c_str(), 0);
	for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
		NotifyViews(WM_ARCHIVE_FILE_CUT, (WPARAM)Files[nFile].c_str(), 0);
}

void CArchiveEditDoc::ClearCut(const std::vector<std::wstring>& Files, const std::vector<std::wstring>& Folders)
{
	m_CutFiles.resize(0);
	m_CutFolders.resize(0);
	for(uint32 nFolder = 0; nFolder < Folders.size(); ++nFolder)
		NotifyViews(WM_ARCHIVE_FOLDER_UNCUT, (WPARAM)Folders[nFolder].c_str(), 0);
	for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
		NotifyViews(WM_ARCHIVE_FILE_UNCUT, (WPARAM)Files[nFile].c_str(), 0);
}

void CArchiveEditDoc::SetFolder(LPCTSTR pszFolder)
{
	CString sFolder(pszFolder);
	sFolder.Replace(_T('/'), _T('\\'));
	if(sFolder.IsEmpty() || sFolder.GetAt(sFolder.GetLength() - 1) != _T('\\'))
		sFolder += _T("\\");
	if(LTStrIEquals(m_sFolder, sFolder))
		return;

	if(m_Back.size() == MAX_BACK_FOLDERS)
		m_Back.erase(m_Back.begin());
	m_Back.push_back(m_sFolder);
	m_Forward.resize(0);
	m_sFolder = sFolder;
	NotifyViews(WM_ARCHIVE_FOLDER_CHANGED, (WPARAM)(LPCTSTR)m_sFolder, 0);
}

bool CArchiveEditDoc::GoBack()
{
	if(m_Back.empty())
	{
		MessageBeep((UINT)-1);
		return false;
	}

	CString sFolder(m_Back[m_Back.size() - 1]);
	m_Back.pop_back();
	m_Forward.push_back(m_sFolder);
	if(!LTStrIEquals(m_sFolder, sFolder))
	{
		m_sFolder = sFolder;
		NotifyViews(WM_ARCHIVE_FOLDER_CHANGED, (WPARAM)(LPCTSTR)m_sFolder, 0);
	}
	return true;
}

bool CArchiveEditDoc::GoForward()
{
	if(m_Forward.empty())
	{
		MessageBeep((UINT)-1);
		return false;
	}

	CString sFolder(m_Forward[m_Forward.size() - 1]);
	m_Forward.pop_back();
	m_Back.push_back(m_sFolder);
	if(!LTStrIEquals(m_sFolder, sFolder))
	{
		m_sFolder = sFolder;
		NotifyViews(WM_ARCHIVE_FOLDER_CHANGED, (WPARAM)(LPCTSTR)m_sFolder, 0);
	}
	return true;
}

bool CArchiveEditDoc::GoUp()
{
	CString sFolder((LPCTSTR)m_sFolder);
	int nSeparator = sFolder.ReverseFind(_T('\\'));
	if(nSeparator != -1)
		sFolder.Delete(nSeparator, sFolder.GetLength());
	nSeparator = sFolder.ReverseFind(_T('\\'));
	if(nSeparator != -1)
		sFolder.Delete(nSeparator, sFolder.GetLength());
	if(sFolder.IsEmpty())
		sFolder = _T("\\");
	SetFolder(sFolder);
	return true;
}

bool CArchiveEditDoc::CreateFolders(LPCTSTR pszFile, std::vector<CString>* pCreated)
{
	std::vector<std::wstring> Parts;
	TokenizeString(pszFile, Parts, _T("\\/"));
	if(Parts.empty())
		return false;

	CString sFolder(Parts[0].c_str());
	for(uint32 nPart = 1; nPart < Parts.size() - 1; ++nPart)
	{
		sFolder += _T("\\");
		sFolder += Parts[nPart].c_str();
		if(::CreateDirectory(sFolder, NULL) && pCreated)
			pCreated->push_back(sFolder);
	}
	return false;
}

bool CArchiveEditDoc::AddFilesWithinFolderToList(std::vector<CString>& Files, LPCTSTR pszFolder, LPCTSTR pszRoot, int* pnFolders)
{
	if(!pszFolder || !pszRoot || !m_pArchiveTree)
		return false;

	SAFEARRAY* pFiles = NULL;
	HRESULT hResult = m_pArchiveTree->GetFiles(CComBSTR(pszFolder), &pFiles);
	if(FAILED(hResult))
		return false;
	if(pFiles)
	{
		CComSafeArray<BSTR> Names;
		Names.Attach(pFiles);
		for(LONG nFile = 0; nFile < (LONG)Names.GetCount(); ++nFile)
		{
			std::wstring sFile;
			LPCTSTR pszName = Names[nFile];
			sFile = pszFolder;
			sFile += pszName;
			sFile.erase(0, LTStrLen(pszRoot));
			Files.push_back(sFile.c_str());
		}
		Names.Detach();
		SafeArrayDestroy(pFiles);
	}

	SAFEARRAY* pFolders = NULL;
	hResult = m_pArchiveTree->GetFolders(CComBSTR(pszFolder), &pFolders);
	if(FAILED(hResult))
		return false;
	if(pFolders)
	{
		CComSafeArray<BSTR> Names;
		Names.Attach(pFolders);
		for(LONG nFolder = 0; nFolder < (LONG)Names.GetCount(); ++nFolder)
		{
			if(pnFolders)
				++*pnFolders;
			std::wstring sFolder(pszFolder);
			sFolder += Names[nFolder];
			sFolder += _T("\\");
			AddFilesWithinFolderToList(Files, sFolder.c_str(), pszRoot, pnFolders);
		}
		Names.Detach();
		SafeArrayDestroy(pFolders);
	}
	return true;
}

bool CArchiveEditDoc::CreateFullFileList(std::vector<CString>& Files)
{
	if(!m_pArchiveTree)
		return false;

	SAFEARRAY* pFolders = NULL;
	HRESULT hResult = m_pArchiveTree->GetRootFolders(&pFolders);
	if(FAILED(hResult))
		return false;
	if(!pFolders)
		return true;

	CComSafeArray<BSTR> Folders;
	Folders.Attach(pFolders);
	for(LONG nFolder = 0; nFolder < (LONG)Folders.GetCount(); ++nFolder)
		AddFilesWithinFolderToList(Files, Folders[nFolder], _T("\\"), NULL);
	Folders.Detach();
	SafeArrayDestroy(pFolders);
	return true;
}

void CArchiveEditDoc::DeleteTempFiles()
{
	for(uint32 nFile = 0; nFile < m_TempFiles.size(); ++nFile)
	{
		while(!::DeleteFile(m_TempFiles[nFile]))
		{
			if(CMFCUtil::MessageBox(NULL, MB_RETRYCANCEL | MB_ICONERROR, IDS_DELETE_FAILED_TITLE, IDS_DELETE_FAILED, m_TempFiles[nFile]) == IDCANCEL)
				break;
		}
	}
	m_TempFiles.resize(0);

	for(int nFolder = m_TempFolders.size() - 1; nFolder >= 0; --nFolder)
		::RemoveDirectory(m_TempFolders[nFolder]);
	m_TempFolders.resize(0);
}

HRESULT CArchiveEditDoc::ExecuteFileInActiveFolder(LPCTSTR pszName)
{
	if(!pszName || !m_pArchiveTree)
		return E_POINTER;

	CString sFile(m_sFolder);
	sFile += pszName;

	// a file that is not packed yet is opened where it is
	CComBSTR bstrSource;
	HRESULT hResult = m_pArchiveTree->GetSourceFile(CComBSTR(sFile), &bstrSource);
	if(SUCCEEDED(hResult))
		return OpenFile(bstrSource);

	TCHAR szTempFile[1024];
	GetTempPath(1024, szTempFile);
	LTStrCat(szTempFile, GetTitle(), 1024);
	LTStrCat(szTempFile, m_sFolder, 1024);
	LTStrCat(szTempFile, pszName, 1024);
	CreateFolders(szTempFile, &m_TempFolders);

	if(GetFileAttributes(szTempFile) != INVALID_FILE_ATTRIBUTES)
	{
		for(uint32 nFile = 0; nFile < m_TempFiles.size(); ++nFile)
		{
			if(LTStrIEquals(m_TempFiles[nFile], szTempFile))
				return OpenFile(szTempFile);
		}

		switch(CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONWARNING, IDS_FILE_EXISTS_TITLE, IDS_FILE_EXISTS, szTempFile))
		{
		case IDYES:
			if(!::DeleteFile(szTempFile))
			{
				CMFCUtil::MessageBox(NULL, MB_ICONERROR, IDS_DELETE_FAILED_TITLE, IDS_DELETE_FAILED, szTempFile);
				return E_FAIL;
			}
			break;
		case IDNO:
			return E_FAIL;
		}
	}

	m_TempFiles.push_back(szTempFile);

	SViewThread Thread;
	Thread.m_pszFile = sFile;
	Thread.m_pDoc = this;
	Thread.m_pszTempFile = szTempFile;
	CProgressExDlg Dialog(Progress_ExecuteFile, Progress_ExecuteFileCancel, &Thread);
	Dialog.DoModal();
	return S_OK;
}

HRESULT CArchiveEditDoc::Progress_ExtractFiles(CProgressExEvents* pContext, void* pUser)
{
	SExtractThread* pThread = (SExtractThread*)pUser;
	CArchiveEditDoc* pThis = pThread->m_pDoc;
	if(!pThis)
		return E_INVALIDARG;
	if(!pThis->m_pArchiveTree)
		return E_FAIL;

	pThis->m_pArchiveTree->ClearCancel();
	const TExtractFileList& Files = *pThread->m_pFiles;
	pContext->SetTitle(pThread->m_bAll ? pThis->GetTitle() : _T("Extract"));
	pContext->SetRangeStatus(0, Files.size());
	pContext->SetPositionStatus(0);

	CArchiveExEvents Progress(pContext);
	DWORD dwCookie;
	HRESULT hResult = pThis->m_pArchiveTree->Advise(&Progress, &dwCookie);
	if(SUCCEEDED(hResult))
	{
		for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
		{
			pContext->SetPositionStatus(nFile + 1);
			if(pContext->m_bCancel)
				break;

			pThis->CreateFolders(Files[nFile].second.c_str(), NULL);
			hResult = pThis->m_pArchiveTree->ExtractFileToDisk(CComBSTR(Files[nFile].first.c_str()), CComBSTR(Files[nFile].second.c_str()));
			if(FAILED(hResult))
				break;
		}
		pThis->m_pArchiveTree->Unadvise(dwCookie);
	}
	return hResult;
}

HRESULT CArchiveEditDoc::Progress_ExtractFilesCancel(bool bCancel, void* pUser)
{
	CArchiveEditDoc* pThis = ((SExtractThread*)pUser)->m_pDoc;
	if(!pThis)
		return E_INVALIDARG;
	if(!pThis->m_pArchiveTree)
		return E_FAIL;

	pThis->m_pArchiveTree->SetCancel(bCancel ? VARIANT_TRUE : VARIANT_FALSE);
	return S_OK;
}

bool CArchiveEditDoc::CopyFilesFromInProcData(const SInProcInfo* pInfo, LPCTSTR pszSourceFolder, LPCTSTR pszFolder, LPCTSTR pszFiles, DROPEFFECT nEffect)
{
	if(!pInfo || !pszSourceFolder || !pszFolder || !pszFiles || !m_pArchiveTree)
		return false;

	std::wstring sFolder(pszFolder);
	bool bSameFolder = LTStrIEquals(pszSourceFolder, sFolder.c_str());
	uint32 nSourceLength = LTStrLen(pszSourceFolder);
	uint32 nFolderLength = LTStrLen(sFolder.c_str());
	if(bSameFolder && nEffect == DROPEFFECT_MOVE)
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, IDS_MOVE_SAME_FOLDER_TITLE, IDS_MOVE_SAME_FOLDER);
		return false;
	}

	std::vector<std::wstring> Folders;
	CreateFolderList(pszFiles, pInfo->m_nFiles, Folders);
	for(uint32 nFolder = 0; nFolder < Folders.size(); ++nFolder)
	{
		if(LTSubStrIEquals(Folders[nFolder].c_str(), sFolder.c_str(), LTStrLen(Folders[nFolder].c_str())))
		{
			CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, IDS_MOVE_SUBFOLDER_TITLE, IDS_MOVE_SUBFOLDER);
			return false;
		}
	}

	// a folder that is copied to where it is gets a new name, all its files have to go there
	typedef std::map<std::wstring, std::wstring> TNameMap;
	TNameMap Renamed;
	uint32 nFiles = pInfo->m_nFiles;
	for(uint32 nFile = 0; nFile < nFiles; ++nFile)
	{
		LPCTSTR pszFile = pszFiles;
		pszFiles = GetNextName(pszFiles);

		CString sFile(pszFile);
		sFile.Delete(0, nSourceLength);
		sFile.Insert(0, sFolder.c_str());
		if(bSameFolder)
		{
			sFile.Delete(0, nSourceLength);
			std::vector<std::wstring> Parts;
			TokenizeString(sFile, Parts, _T("\\/"));
			if(Parts.size() > 1)
			{
				TNameMap::iterator itName;
				itName = Renamed.find(Parts[0]);
				if(itName != Renamed.end())
					Parts[0] = itName->second;
				else
				{
					CString sName(Parts[0].c_str());
					MakeUniqueFolder(sName, pszSourceFolder);
					LPCTSTR pszName = sName;
					Renamed.insert(TNameMap::value_type(Parts[0].c_str(), pszName));
					Parts[0] = pszName;
				}
			}

			sFile = pszSourceFolder;
			sFile.Delete(sFile.GetLength() - 1);
			for(uint32 nPart = 0; nPart < Parts.size(); ++nPart)
			{
				sFile += _T("\\");
				sFile += Parts[nPart].c_str();
			}
		}

		MakeUniqueFile(sFile);
		HRESULT hResult = m_pArchiveTree->CopyFile(CComBSTR(pszFile), CComBSTR(sFile));
		if(FAILED(hResult))
			return false;

		NotifyViews(WM_ARCHIVE_FILE_COPIED, (WPARAM)pszFile, (LPARAM)(LPCTSTR)sFile);
		SetModifiedFlag();
	}
	return true;
}

HRESULT CArchiveEditDoc::Extract(std::vector<CString>& Files, LPCTSTR pszFolder)
{
	TCHAR szDestination[1024] = { 0 };
	BROWSEINFO BrowseInfo = { 0 };
	TCHAR szDisplayName[MAX_PATH] = { 0 };
	BrowseInfo.hwndOwner = AfxGetMainWnd()->GetSafeHwnd();
	BrowseInfo.pszDisplayName = szDisplayName;
	BrowseInfo.lpszTitle = _T("Select the folder to extract files to");
	BrowseInfo.ulFlags = BIF_EDITBOX | BIF_NEWDIALOGSTYLE;
	LPITEMIDLIST pItem = SHBrowseForFolder(&BrowseInfo);
	if(pItem)
	{
		SHGetPathFromIDList(pItem, szDestination);
		IMalloc* pMalloc;
		if(SUCCEEDED(SHGetMalloc(&pMalloc)))
		{
			pMalloc->Free(pItem);
			pMalloc->Release();
		}
	}
	if(!szDestination[0])
		return E_FAIL;

	TExtractFileList List;
	std::wstring sFolder(pszFolder);
	CString sTarget;
	for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
	{
		Files[nFile].Replace(_T('/'), _T('\\'));
		sTarget = szDestination;
		sTarget += _T("\\");
		sTarget += Files[nFile];
		List.push_back(TExtractFile((sFolder + (LPCTSTR)Files[nFile]).c_str(), (LPCTSTR)sTarget));
	}

	SExtractThread Thread;
	Thread.m_pDoc = this;
	Thread.m_pFiles = &List;
	Thread.m_pszDestination = szDestination;
	Thread.m_bAll = false;
	CProgressExDlg Dialog(Progress_ExtractFiles, Progress_ExtractFilesCancel, &Thread);
	Dialog.DoModal();
	return S_OK;
}

HRESULT CArchiveEditDoc::Extract(std::vector<CString>& Files, LPCTSTR pszDestination, LPCTSTR pszFolder, CWnd* pWnd, bool bAll)
{
	if(!pszDestination || !pszDestination[0])
		return E_FAIL;

	TExtractFileList List;
	List.reserve(Files.size());
	std::wstring sFolder(pszFolder);
	CString sTarget;
	for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
	{
		Files[nFile].Replace(_T('/'), _T('\\'));
		sTarget = pszDestination;
		sTarget += _T("\\");
		sTarget += Files[nFile];
		List.push_back(TExtractFile((sFolder + (LPCTSTR)Files[nFile]).c_str(), (LPCTSTR)sTarget));
	}

	SExtractThread Thread;
	Thread.m_pDoc = this;
	Thread.m_pFiles = &List;
	Thread.m_pszDestination = pszDestination;
	Thread.m_bAll = bAll;
	CProgressExDlg Dialog(Progress_ExtractFiles, Progress_ExtractFilesCancel, &Thread, pWnd);
	Dialog.DoModal();
	return Dialog.m_hResult;
}
