// AssetViewDoc.cpp : implementation of the CAssetViewDoc class
//

#include "stdafx.h"
#include "resource.h"
#include "AssetView.h"
#include "AssetViewDoc.h"
#include "MainFrm.h"
#include "ProgressDlg.h"
#include "MissingDependencyDlg.h"
#include "MPActiveScriptSite.h"
#include "AssetLibrarySource_ReadOnly.h"
#include "resourceextensions.h"
#include "ltstrutils.h"
#include "ltaloadonlyalloc.h"
#include "ltareader.h"
#include "ltanodereader.h"
#include "ltautil.h"
#include "sys/win/mpstrconv.h"
#include <algorithm>
#include <time.h>

//{59383315-C642-485E-B925-A4BE7B3FD0C7}
static const GUID LIBID_AssetView =
{ 0x59383315, 0xC642, 0x485E, { 0xB9, 0x25, 0xA4, 0xBE, 0x7B, 0x3F, 0xD0, 0xC7 } };

//{1C12B905-A0D9-452F-BBDF-5B9911D740DB}
static const IID IID_IAssetViewDoc =
{ 0x1C12B905, 0xA0D9, 0x452F, { 0xBB, 0xDF, 0x5B, 0x99, 0x11, 0xD7, 0x40, 0xDB } };

IMPLEMENT_DYNAMIC(CTreeContainer, CDocument)
IMPLEMENT_DYNCREATE(CAssetViewDoc, CDocument)

BEGIN_MESSAGE_MAP(CAssetViewDoc, CDocument)
END_MESSAGE_MAP()

BEGIN_DISPATCH_MAP(CAssetViewDoc, CDocument)
	DISP_FUNCTION_ID(CAssetViewDoc, "GetResourceCount", dispidGetResourceCount, GetResourceCount, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetViewDoc, "GetResource", dispidGetResource, GetResource, VT_DISPATCH, VTS_UI4)
	DISP_FUNCTION_ID(CAssetViewDoc, "GetDependencyCount", dispidGetDependencyCount, GetDependencyCount, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetViewDoc, "GetDependency", dispidGetDependency, GetDependency, VT_DISPATCH, VTS_UI4)
	DISP_FUNCTION_ID(CAssetViewDoc, "GetActivePlatform", dispidGetActivePlatform, GetActivePlatform, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetViewDoc, "SetActivePlatform", dispidSetActivePlatform, SetActivePlatform, VT_EMPTY, VTS_UI4)
	DISP_FUNCTION_ID(CAssetViewDoc, "Back", dispidBack, Back, VT_EMPTY, VTS_NONE)
	DISP_FUNCTION_ID(CAssetViewDoc, "Forward", dispidForward, Forward, VT_EMPTY, VTS_NONE)
END_DISPATCH_MAP()

BEGIN_INTERFACE_MAP(CAssetViewDoc, CDocument)
	INTERFACE_PART(CAssetViewDoc, IID_IAssetViewDoc, Dispatch)
END_INTERFACE_MAP()


//------------------------------------------------------------------
// what the sorted lists are searched with

struct SResourceNameLess
{
	bool operator()(const CAssetResource* pResource, uint32 nName) const	{ return pResource->m_nName < nName; }
};

struct SResourceShortNameLess
{
	SResourceShortNameLess(const CAssetViewDoc* pDoc) : m_pDoc(pDoc)	{}
	bool operator()(const CAssetResource* pResource, uint32 nName) const	{ return LTStrICmp(m_pDoc->GetString(pResource->m_nShortName), m_pDoc->GetString(nName)) < 0; }

	const CAssetViewDoc*	m_pDoc;
};

struct SContainerNameLess
{
	SContainerNameLess(const CAssetViewDoc* pDoc) : m_pDoc(pDoc)	{}
	bool operator()(const CTreeContainer* pContainer, uint32 nName) const	{ return LTStrICmp(m_pDoc->GetString(pContainer->m_nName), m_pDoc->GetString(nName)) < 0; }

	const CAssetViewDoc*	m_pDoc;
};


//------------------------------------------------------------------
// CTreeContainer

CTreeContainer::CTreeContainer() :
	m_nName(0)
{
}

CTreeContainer::~CTreeContainer()
{
	for(uint32 nFolder = 0; nFolder < m_FolderList.size(); nFolder++)
	{
		CTreeContainer* pFolder = m_FolderList[nFolder];
		if(pFolder)
			delete pFolder;
	}

	for(uint32 nFile = 0; nFile < m_FileList.size(); nFile++)
	{
		CTreeContainer* pFile = m_FileList[nFile];
		if(pFile)
			delete pFile;
	}
}


//------------------------------------------------------------------
// CAssetViewDoc

CAssetViewDoc::CAssetViewDoc() :
	m_pStringTable(NULL),
	m_pRootItem(NULL),
	m_pTypeRootItem(NULL),
	m_pSelected(NULL),
	m_nVisibleCount(0),
	m_nActivePlatform(eToolsPlatform_Source),
	m_nHistoryPos(0),
	m_nHistoryMax(20)
{
	EnableAutomation();
	AfxOleLockApp();

	m_ImageList.Create(16, 16, ILC_COLOR32 | ILC_MASK, 1, 1);
	m_ImageList.SetBkColor(GetSysColor(COLOR_WINDOW));

	//the closed and the open folder
	SHFILEINFO FileInfo;
	SHGetFileInfo("C:\\Windows", FILE_ATTRIBUTE_DIRECTORY, &FileInfo, sizeof(FileInfo), SHGFI_ICON | SHGFI_USEFILEATTRIBUTES | SHGFI_SMALLICON);
	m_ImageList.Add(FileInfo.hIcon);
	DestroyIcon(FileInfo.hIcon);

	SHGetFileInfo("C:\\Windows", FILE_ATTRIBUTE_DIRECTORY, &FileInfo, sizeof(FileInfo), SHGFI_ICON | SHGFI_USEFILEATTRIBUTES | SHGFI_SMALLICON | SHGFI_OPENICON);
	m_ImageList.Add(FileInfo.hIcon);
	DestroyIcon(FileInfo.hIcon);

	HICON hIcon = (HICON)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ANIMATION), IMAGE_ICON, 16, 16, 0);
	m_ImageList.Add(hIcon);
	DestroyIcon(hIcon);

	hIcon = (HICON)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_FX), IMAGE_ICON, 16, 16, 0);
	m_ImageList.Add(hIcon);
	DestroyIcon(hIcon);

	hIcon = (HICON)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_RECORD), IMAGE_ICON, 16, 16, 0);
	m_ImageList.Add(hIcon);
	DestroyIcon(hIcon);

	hIcon = (HICON)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_STRINGID), IMAGE_ICON, 16, 16, 0);
	m_ImageList.Add(hIcon);
	DestroyIcon(hIcon);
}

CAssetViewDoc::~CAssetViewDoc()
{
	if(m_pStringTable)
	{
		delete m_pStringTable;
		m_pStringTable = NULL;
	}

	if(m_pRootItem)
	{
		delete m_pRootItem;
		m_pRootItem = NULL;
	}

	if(m_pTypeRootItem)
	{
		delete m_pTypeRootItem;
		m_pTypeRootItem = NULL;
	}

	for(uint32 nResource = 0; nResource < m_ResourceList.size(); nResource++)
	{
		CAssetResource* pResource = m_ResourceList[nResource];
		if(!pResource)
			continue;

		for(uint32 nProperty = 0; nProperty < pResource->m_PropertyList.size(); nProperty++)
		{
			CAssetProperty* pProperty = pResource->m_PropertyList[nProperty];
			if(pProperty)
				m_PropertyBank.Free(pProperty);
		}

		m_ResourceBank.Free(pResource);
	}

	for(uint32 nDependency = 0; nDependency < m_DependencyList.size(); nDependency++)
	{
		CAssetDependency* pDependency = m_DependencyList[nDependency];
		if(!pDependency)
			continue;

		if(pDependency->m_pLink)
		{
			m_LinkBank.Free(pDependency->m_pLink);
			pDependency->m_pLink = NULL;
		}

		m_DependencyBank.Free(pDependency);
	}

	m_PropertyBank.Term();
	m_ResourceBank.Term();
	m_DependencyBank.Term();
	m_LinkBank.Term();

	AfxOleUnlockApp();
}

bool CAssetViewDoc::Clear()
{
	if(m_pStringTable)
	{
		delete m_pStringTable;
		m_pStringTable = NULL;
	}

	m_pStringTable = new TStringTable;

	if(m_pRootItem)
	{
		delete m_pRootItem;
		m_pRootItem = NULL;
	}

	if(m_pTypeRootItem)
	{
		delete m_pTypeRootItem;
		m_pTypeRootItem = NULL;
	}

	for(uint32 nResource = 0; nResource < m_ResourceList.size(); nResource++)
	{
		CAssetResource* pResource = m_ResourceList[nResource];
		if(!pResource)
			continue;

		for(uint32 nProperty = 0; nProperty < pResource->m_PropertyList.size(); nProperty++)
		{
			CAssetProperty* pProperty = pResource->m_PropertyList[nProperty];
			if(pProperty)
				m_PropertyBank.Free(pProperty);
		}

		m_ResourceBank.Free(pResource);
	}

	for(uint32 nDependency = 0; nDependency < m_DependencyList.size(); nDependency++)
	{
		CAssetDependency* pDependency = m_DependencyList[nDependency];
		if(!pDependency)
			continue;

		if(pDependency->m_pLink)
		{
			m_LinkBank.Free(pDependency->m_pLink);
			pDependency->m_pLink = NULL;
		}

		m_DependencyBank.Free(pDependency);
	}

	m_PropertyBank.Init(16, 16);
	m_ResourceBank.Init(16, 16);
	m_DependencyBank.Init(16, 16);
	m_LinkBank.Term();

	TResourceList().swap(m_ResourceList);
	TDependencyList().swap(m_DependencyList);

	m_pSelected = NULL;
	m_HistoryList.clear();
	m_nHistoryPos = 0;
	return true;
}

bool CAssetViewDoc::MoveResultsToFolder(LPCTSTR szFolder)
{
#line 217
	LTASSERT(szFolder, "Invalid folder");
	if(!szFolder)
		return false;

	CString sFolder(szFolder);
	if(szFolder[strlen(szFolder) - 1] != '\\')
		sFolder += '\\';

	theApp.PumpMessages();
	m_bCancel = false;

	SMoveProgress Progress(this, sFolder);

	CProgressDlg Dlg(ProgressMoveCallback, ProgressCancelCallback, &Progress, AfxGetMainWnd());
	Dlg.DoModal();

	theApp.PumpMessages();
	return true;
}

HRESULT CAssetViewDoc::ProgressMoveCallback(CProgressEvents* pEvents, void* pProgressBase)
{
	SMoveProgress* pProgressData = (SMoveProgress*)pProgressBase;
	if(!pProgressData)
		return E_INVALIDARG;

	CAssetViewDoc* pThis = pProgressData->m_pThis;
	if(!pThis)
		return E_INVALIDARG;

	if(pThis->m_bCancel)
		return S_OK;

	pEvents->SetTitle("Asset Database");
	pEvents->SetStatus("Initializing...");
	pEvents->SetPosition(0);

	uint32 nResourceCount = pThis->GetResourceCountInternal();
	pEvents->SetRange(0, nResourceCount);

	CString sStatus;
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		if(pThis->m_bCancel)
			return S_OK;

		CAssetResource* pResource = pThis->GetResourceInternal(nResource);
		if(!pResource || !pResource->m_bVisible || !pResource->m_bExists)
			continue;

		pEvents->SetPosition(nResource);

		sStatus.Format("Moving: %s", pThis->GetString(pResource->m_nName));
		pEvents->SetStatus(sStatus);

		if(!pThis->MoveResource(pResource->m_nName, pProgressData->m_szFolder, pEvents->m_pProgress->GetSafeHwnd()))
			return E_FAIL;
	}

	return S_OK;
}

bool CAssetViewDoc::MoveResource(uint32 nName, LPCTSTR szFolder, HWND hWnd)
{
	if(!m_pStringTable)
		return true;

	LPCTSTR szName = m_pStringTable->GetString(nName);
	if(LTStrEmpty(szName))
		return true;

	//two zeros have to follow the names
	char szSource[1024] = "";
	theApp.m_ProjectDir.GetResourcePath(szName, szSource, LTARRAYSIZE(szSource) - 1);

	char szDest[1024] = "";
	LTStrCpy(szDest, szFolder, LTARRAYSIZE(szDest) - 1);
	LTStrCat(szDest, szName, LTARRAYSIZE(szDest) - 1);

	if(GetFileAttributes(szSource) == INVALID_FILE_ATTRIBUTES)
		return true;

	SHFILEOPSTRUCT FileOp = { 0 };
	FileOp.hwnd		= hWnd;
	FileOp.wFunc	= FO_COPY;
	FileOp.pFrom	= szSource;
	FileOp.pTo		= szDest;
	FileOp.fFlags	= FOF_NOCONFIRMATION | FOF_NOCONFIRMMKDIR;
	SHFileOperation(&FileOp);

	return FileOp.fAnyOperationsAborted ? false : true;
}

BOOL CAssetViewDoc::ExportResults(LPCTSTR szFile)
{
	CWaitCursor WaitCursor;

	FILE* pFile = fopen(szFile, "wt");
	if(!pFile)
		return FALSE;

	CString sHeader("Name,Type,ShortName,SourceFile,");
	for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
	{
		sHeader += GetToolsPlatformName(nPlatform);
		sHeader += " This,";
		sHeader += GetToolsPlatformName(nPlatform);
		sHeader += " All,";
	}
	sHeader += "Depends On,Used By\n";
	fwrite((LPCTSTR)sHeader, sHeader.GetLength(), 1, pFile);

	uint32 nResourceCount = GetResourceCountInternal();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		CAssetResource* pResource = m_ResourceList[nResource];
		if(!pResource || !pResource->m_bVisible)
			continue;

		CString sLine;
		sLine += GetString(pResource->m_nName);
		sLine += ',';
		sLine += GetString(pResource->m_nType);
		sLine += ',';
		sLine += GetString(pResource->m_nShortName);
		sLine += ',';
		sLine += GetString(pResource->m_nSourceFile);
		sLine += ',';

		for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
		{
			CString sSize;
			sSize.Format("%d,%d,", (uint32)pResource->m_PlatformSize[nPlatform].m_nThisSize, (uint32)pResource->m_PlatformSize[nPlatform].m_nAllSize);
			sLine += sSize;
		}

		CString sCount;
		sCount.Format("%d,%d", pResource->m_DependencyFromList.size(), pResource->m_DependencyToList.size());
		sLine += sCount;
		sLine += '\n';
		fwrite((LPCTSTR)sLine, sLine.GetLength(), 1, pFile);
	}

	fclose(pFile);
	return TRUE;
}

BOOL CAssetViewDoc::OnNewDocument()
{
	if(!CDocument::OnNewDocument())
		return FALSE;

	Clear();
	return TRUE;
}

BOOL CAssetViewDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
	if(!CDocument::OnOpenDocument(lpszPathName))
		return FALSE;

	__time64_t nStartTime;
	_time64(&nStartTime);

	Clear();

	if(!theApp.LoadProject(lpszPathName))
		return FALSE;

	CAssetSourceConfig Config;
	if(!Config.Load(lpszPathName))
		return FALSE;

	uint32 nGame = AddString("Game");

	m_pRootItem = new CTreeContainer;
	m_pRootItem->m_nName		= nGame;
	m_pRootItem->m_pResource	= NULL;
	m_pRootItem->m_bPath		= true;

	m_pTypeRootItem = new CTreeContainer;
	m_pTypeRootItem->m_nName		= nGame;
	m_pTypeRootItem->m_pResource	= NULL;
	m_pTypeRootItem->m_bPath		= true;

	m_nFXType			= AddString("FX");
	m_nRecordType		= AddString("Record");
	m_nAnimationType	= AddString("Animation");
	m_nStringIDType		= AddString("StringID");

	TAssetFileList LibraryList;
	TAssetFileList ResourceList;

	m_bCancel = false;

	SAssembleProgress Progress;
	Progress.m_pThis			= this;
	Progress.m_pConfig			= &Config;
	Progress.m_pLibraryList		= &LibraryList;
	Progress.m_pResourceList	= &ResourceList;

	CProgressDlg Dlg(ProgressAssembleCallback, ProgressCancelCallback, &Progress, AfxGetMainWnd());
	Dlg.DoModal();

	__time64_t nEndTime;
	_time64(&nEndTime);

	char szTime[32];
	FormatTime(szTime, LTARRAYSIZE(szTime), nEndTime - nStartTime, "%.2d:%.2d:%.2d");
	OutputDebugString("Total:\t\t");
	OutputDebugString(szTime);
	OutputDebugString("\n");

	theApp.PumpMessages();

	if(!m_bCancel)
	{
		m_nVisibleCount = GetResourceCountInternal();
		((CMainFrame*)AfxGetMainWnd())->UpdateStatusBar();
		theApp.PumpMessages();
	}

	return !m_bCancel;
}

HRESULT CAssetViewDoc::ProgressCancelCallback(bool bCancel, void* pProgressBase)
{
#line 543
	LTASSERT(pProgressBase, "Invalid progress data pointer!");
	if(!pProgressBase)
		return E_FAIL;

	CAssetViewDoc* pThis = ((SAssembleProgress*)pProgressBase)->m_pThis;
	LTASSERT(pThis, "Invalid this pointer!");
	if(!pThis)
		return E_FAIL;

	pThis->m_bCancel = bCancel;
	return S_OK;
}

HRESULT CAssetViewDoc::ProgressAssembleCallback(CProgressEvents* pEvents, void* pProgressBase)
{
	SAssembleProgress* pProgressData = (SAssembleProgress*)pProgressBase;
#line 563
	LTASSERT(pProgressData, "Invalid progress data pointer!");
	if(!pProgressData)
		return E_FAIL;

	CAssetViewDoc* pThis = pProgressData->m_pThis;
	LTASSERT(pThis, "Invalid this pointer!");
	if(!pThis)
		return E_FAIL;

	if(pThis->m_bCancel)
		return S_OK;

	std::vector<CString> FailedList;

	__time64_t nStartTime;
	_time64(&nStartTime);

	pEvents->SetTitle("Asset Database");
	pEvents->SetStatus("Gathering asset database file list...");
	pEvents->SetMarquee(true);

	if(!pThis->LocateAssetFiles(pProgressData, theApp.m_ProjectDir.GetResourceRoot()))
		return E_FAIL;

	if(pThis->m_bCancel)
		return S_OK;

	__time64_t nFindTime;
	_time64(&nFindTime);

	char szFindTime[32];
	FormatTime(szFindTime, LTARRAYSIZE(szFindTime), nFindTime - nStartTime, "%.2d:%.2d:%.2d");
	OutputDebugString("Find:\t\t");
	OutputDebugString(szFindTime);
	OutputDebugString("\n");

	pEvents->SetMarquee(false);
	pEvents->SetPosition(0);

	pEvents->SetStatus("Importing resource files...");
	uint32 nResourceFileCount = (uint32)pProgressData->m_pResourceList->size();
	for(uint32 nFile = 0; nFile < nResourceFileCount; nFile++)
	{
		if(pThis->m_bCancel)
			return S_OK;

		pThis->ImportResourceFile(pEvents, (*pProgressData->m_pResourceList)[nFile].m_sFile, (*pProgressData->m_pResourceList)[nFile].m_sType);
		pEvents->SetPosition((nFile * 15) / nResourceFileCount);
	}

	uint32 nLibraryCount = (uint32)pProgressData->m_pLibraryList->size();
	for(uint32 nFile = 0; nFile < nLibraryCount; nFile++)
	{
		if(pThis->m_bCancel)
			return S_OK;

		if(!pThis->ParseAssetFile(pEvents, pProgressData, (*pProgressData->m_pLibraryList)[nFile].m_sFile))
			FailedList.push_back((*pProgressData->m_pLibraryList)[nFile].m_sFile);

		pEvents->SetPosition((nFile * 45) / nLibraryCount + 15);
	}
	pEvents->SetPosition(60);

	if(pThis->m_bCancel)
		return S_OK;

	__time64_t nParseTime;
	_time64(&nParseTime);

	char szParseTime[32];
	FormatTime(szParseTime, LTARRAYSIZE(szParseTime), nParseTime - nFindTime, "%.2d:%.2d:%.2d");
	OutputDebugString("Parse:\t\t");
	OutputDebugString(szParseTime);
	OutputDebugString("\n");

	pEvents->SetStatus("Connecting dependencies...");
	uint32 nDependencyCount = (uint32)pThis->m_DependencyList.size();
	for(uint32 nDependency = 0; nDependency < nDependencyCount; nDependency++)
	{
		if(pThis->m_bCancel)
			return S_OK;

		CAssetDependency* pDependency = pThis->m_DependencyList[nDependency];
		if(!pDependency)
			continue;

		pThis->ConnectDependency(pDependency);
		pEvents->SetPosition((nDependency * 35) / nDependencyCount + 60);
	}
	pEvents->SetPosition(95);

	if(pThis->m_bCancel)
		return S_OK;

	__time64_t nConnectTime;
	_time64(&nConnectTime);

	char szConnectTime[32];
	FormatTime(szConnectTime, LTARRAYSIZE(szConnectTime), nConnectTime - nParseTime, "%.2d:%.2d:%.2d");
	OutputDebugString("Connect:\t");
	OutputDebugString(szConnectTime);
	OutputDebugString("\n");

	pEvents->SetStatus("Cleaning up...");
	for(uint32 nDependency = 0; nDependency < pThis->m_DependencyList.size(); nDependency++)
	{
		CAssetDependency* pDependency = pThis->m_DependencyList[nDependency];
		if(!pDependency)
			continue;

		pThis->m_LinkBank.Free(pDependency->m_pLink);
		pDependency->m_pLink = NULL;
	}
	pThis->m_LinkBank.Term();

	CAssetResource::TResourceSet VisitedList;
	for(uint32 nResource = 0; nResource < pThis->m_ResourceList.size(); nResource++)
	{
		CAssetResource* pResource = pThis->m_ResourceList[nResource];
		if(!pResource)
			continue;

		for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
			pResource->m_PlatformSize[nPlatform].m_nAllSize = pResource->m_PlatformSize[nPlatform].m_nThisSize;

		VisitedList.resize(0);
		pThis->CalculateEntireSize(pResource, pResource->m_PlatformSize, VisitedList);
	}
	pEvents->SetPosition(100);

	__time64_t nCleanupTime;
	_time64(&nCleanupTime);

	char szCleanupTime[32];
	FormatTime(szCleanupTime, LTARRAYSIZE(szCleanupTime), nCleanupTime - nConnectTime, "%.2d:%.2d:%.2d");
	OutputDebugString("Cleanup:\t");
	OutputDebugString(szCleanupTime);
	OutputDebugString("\n");

	if(!FailedList.empty())
	{
		CWnd* pParent = pEvents->m_pProgress;
		CMissingDependencyDlg Dlg(pParent, &FailedList);
		Dlg.DoModal();
	}

	return S_OK;
}

void CAssetViewDoc::CalculateEntireSize(CAssetResource* pResource, CAssetResource::SPlatformSize* pPlatformSize, CAssetResource::TResourceSet& VisitedList)
{
#line 724
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return;

	LTASSERT(pPlatformSize, "Invalid platform size pointer");
	if(!pPlatformSize)
		return;

	CAssetResource::TResourceSet::iterator itVisited = std::lower_bound(VisitedList.begin(), VisitedList.end(), pResource);
	if((itVisited != VisitedList.end()) && (*itVisited == pResource))
		return;

	VisitedList.insert(itVisited, pResource);

	for(uint32 nDependency = 0; nDependency < pResource->m_DependencyFromList.size(); nDependency++)
	{
		CAssetDependency* pDependency = pResource->m_DependencyFromList[nDependency];
		if(!pDependency)
			continue;

		for(uint32 nResource = 0; nResource < pDependency->m_ResourceList.size(); nResource++)
		{
			CAssetResource* pUsed = pDependency->m_ResourceList[nResource];
			if(!pUsed)
				continue;

			for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
				pPlatformSize[nPlatform].m_nAllSize += pUsed->m_PlatformSize[nPlatform].m_nThisSize;

			CalculateEntireSize(pUsed, pPlatformSize, VisitedList);
		}
	}
}

bool CAssetViewDoc::LocateAssetFiles(SAssembleProgress* pProgressData, LPCTSTR szPath)
{
#line 767
	LTASSERT(pProgressData, "Invalid data pointer");
	if(!pProgressData)
		return false;
	LTASSERT(szPath, "Invalid path");
	if(!szPath)
		return false;

	if(m_bCancel)
		return true;

	CFileFind Finder;

	CString sPath(szPath);
	if(sPath.GetAt(sPath.GetLength() - 1) == '\\')
		sPath.Delete(sPath.GetLength() - 1);

	CString sType;
	BOOL bFound = Finder.FindFile(sPath + "\\*.*");
	while(bFound)
	{
		if(m_bCancel)
			return true;

		bFound = Finder.FindNextFile();
		if(Finder.IsDots())
			continue;

		if(Finder.IsDirectory())
		{
			LocateAssetFiles(pProgressData, Finder.GetFilePath());
			continue;
		}

		if(ShouldIncludeAssetFile(pProgressData->m_pConfig->m_DependencyFiles, Finder.GetFileName(), sType))
		{
			AddAssetFile(pProgressData->m_pLibraryList, Finder.GetFilePath(), sType);
			continue;
		}

		if(ShouldIncludeAssetFile(pProgressData->m_pConfig->m_ResourceFiles, Finder.GetFileName(), sType))
			AddAssetFile(pProgressData->m_pResourceList, Finder.GetFilePath(), sType);
	}
	Finder.Close();

	return true;
}

bool CAssetViewDoc::ShouldIncludeAssetFile(const CAssetSourceConfig::TFileTypeList& TypeList, LPCTSTR szFile, CString& sType)
{
#line 819
	LTASSERT(szFile, "Invalid file path");
	if(!szFile)
		return false;

	for(uint32 nType = 0; nType < TypeList.size(); nType++)
	{
		for(uint32 nExtension = 0; nExtension < TypeList[nType].m_Extensions.size(); nExtension++)
		{
			if(CResExtUtil::IsFileOfType(szFile, (const char*)MPW2A(TypeList[nType].m_Extensions[nExtension].c_str())))
			{
				sType = TypeList[nType].m_sName.c_str();
				return true;
			}
		}
	}

	return false;
}

bool CAssetViewDoc::AddAssetFile(TAssetFileList* pFileList, LPCTSTR szFile, LPCTSTR szType)
{
#line 841
	LTASSERT(szFile, "Invalid file path");
	if(!szFile)
		return false;

	pFileList->push_back(SAssetFile(szFile, szType));
	return true;
}

bool CAssetViewDoc::ParseAssetFile(CProgressEvents* pEvents, SAssembleProgress* pProgressData, LPCTSTR szFile)
{
	char szPrefix[] = "Parsing: ";

	char szStatus[256];
	LTStrCpy(szStatus, szPrefix, LTARRAYSIZE(szStatus));

	char* szRelative = szStatus + LTARRAYSIZE(szPrefix) - 1;
	theApp.m_ProjectDir.MakeRelativePath(szFile, szRelative, LTARRAYSIZE(szStatus) - (LTARRAYSIZE(szPrefix) - 1));
	pEvents->SetStatus(szStatus);

	CLTALoadOnlyAlloc Allocator(1024 * 1024);
	CLTAReader InFile;
	if(!InFile.Open(szFile, CLTAUtil::IsFileCompressed(szFile)))
		return false;

	CLTANode* pNode = CLTANodeReader::LoadNode(&InFile, "resource-database", &Allocator);
	if(!pNode)
	{
		InFile.Close();
		return false;
	}

	CAssetLibrarySourceReadOnly Library;
	if(!Library.ImportLTAData(pNode))
	{
		InFile.Close();
		return false;
	}
	InFile.Close();

	if(!ImportLibrary(szRelative, Library))
		return false;

	return true;
}

//the name of a resource, which can be the file that it is in
bool GetAssetPath(LPCTSTR szPath, LPCTSTR szCurrentFile, char* szDest, uint32 nDestLen)
{
	if(LTStrICmp(szPath, "%CurrentFile%") == 0)
	{
		LTStrCpy(szDest, szCurrentFile, nDestLen);
		return true;
	}

	if(szPath[0] == '\\')
	{
		LTStrCpy(szDest, szPath + 1, nDestLen);
		return true;
	}

	LTStrCpy(szDest, szPath, nDestLen);
	return true;
}

uint32 GetPlatformFlags(LPCTSTR szPlatforms)
{
	uint32 nFlags = 0;

	TStringTokens Tokens;
	TokenizeString(szPlatforms, Tokens, ";");

	for(uint32 nToken = 0; nToken < Tokens.size(); nToken++)
	{
		if(LTStrIEquals(Tokens[nToken].c_str(), "Source"))
			nFlags |= (1 << eToolsPlatform_Source);
		else if(LTStrIEquals(Tokens[nToken].c_str(), "PC"))
			nFlags |= (1 << eToolsPlatform_PC);
		else if(LTStrIEquals(Tokens[nToken].c_str(), "Xenon"))
			nFlags |= (1 << eToolsPlatform_Xenon);
	}

	return nFlags;
}

//from the name of a packed file to the one that it is made from
bool GetSourceFile(char* szFile, uint32 nFileLen)
{
	char szPath[512];

	if(CResExtUtil::IsFileOfType((const char*)szFile, RESEXT_WORLD_PACKED))
	{
		CResExtUtil::SetFileExtension(szFile, nFileLen, RESEXT_WORLD_COMPRESSED);
		theApp.m_ProjectDir.GetResourcePath(szFile, szPath, LTARRAYSIZE(szPath));
		if(GetFileAttributes(szPath) == INVALID_FILE_ATTRIBUTES)
			CResExtUtil::SetFileExtension(szFile, nFileLen, RESEXT_WORLD_UNCOMPRESSED);
		return true;
	}

	if(CResExtUtil::IsFileOfType((const char*)szFile, RESEXT_MODEL_PACKED))
	{
		CResExtUtil::SetFileExtension(szFile, nFileLen, RESEXT_MODEL_COMPRESSED);
		theApp.m_ProjectDir.GetResourcePath(szFile, szPath, LTARRAYSIZE(szPath));
		if(GetFileAttributes(szPath) == INVALID_FILE_ATTRIBUTES)
			CResExtUtil::SetFileExtension(szFile, nFileLen, RESEXT_MODEL_UNCOMPRESSED);
		return true;
	}

	if(CResExtUtil::IsFileOfType((const char*)szFile, RESEXT_EFFECT_PACKED))
	{
		CResExtUtil::SetFileExtension(szFile, nFileLen, RESEXT_EFFECT_COMPRESSED);
		theApp.m_ProjectDir.GetResourcePath(szFile, szPath, LTARRAYSIZE(szPath));
		if(GetFileAttributes(szPath) == INVALID_FILE_ATTRIBUTES)
			CResExtUtil::SetFileExtension(szFile, nFileLen, RESEXT_EFFECT_UNCOMPRESSED);
	}

	return true;
}

bool CAssetViewDoc::ImportLibrary(LPCTSTR szFile, CAssetLibrarySourceReadOnly& Library)
{
	char szPath[256];

	uint32 nFile = AddString(szFile);

	uint32 nResourceCount = Library.GetResourceCount();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		CAssetLibrarySourceReadOnly::SResource* pResource = Library.GetResourceInternal(nResource);
		if(!pResource)
			continue;

		GetAssetPath(pResource->m_pszName, szFile, szPath, LTARRAYSIZE(szPath));
		uint32 nName = AddString(szPath);
		uint32 nType = AddString(pResource->m_pszType);
		AddResource(szFile, nFile, nName, nType, &pResource->m_ParamList, true);
	}

	uint32 nDependencyCount = Library.GetDependencyCount();
	for(uint32 nDependency = 0; nDependency < nDependencyCount; nDependency++)
	{
		CAssetLibrarySourceReadOnly::SDependency* pSource = Library.GetDependencyInternal(nDependency);
		if(!pSource)
			continue;

		CAssetDependency* pDependency = m_DependencyBank.Allocate();
		if(!pDependency)
			continue;

		pDependency->m_pDocument		= this;
		pDependency->m_nType			= AddString(pSource->m_pszType);
		pDependency->m_nPlatformFlags	= GetPlatformFlags(pSource->m_pszPlatform);
		pDependency->m_nUseCount		= pSource->m_nCount;

		SAssetLink* pLink = m_LinkBank.Allocate();
		if(!pLink)
			continue;

		GetAssetPath(pSource->m_pszSource, szFile, szPath, LTARRAYSIZE(szPath));
		pLink->m_nSource = AddString(szPath);

		GetAssetPath(pSource->m_pszResource, szFile, szPath, LTARRAYSIZE(szPath));
		GetSourceFile(szPath, LTARRAYSIZE(szPath));
		pLink->m_nResource		= AddString(szPath);
		pLink->m_nResourceType	= AddString(pSource->m_pszResourceType);
		pLink->m_nFile			= AddString(szFile);

		pDependency->m_pLink = pLink;
		m_DependencyList.push_back(pDependency);
	}

	return true;
}

bool CAssetViewDoc::ImportResourceFile(CProgressEvents* pEvents, LPCTSTR szFile, LPCTSTR szType)
{
	char szPrefix[] = "Importing: ";

	char szStatus[256];
	LTStrCpy(szStatus, szPrefix, LTARRAYSIZE(szStatus));

	char* szRelative = szStatus + LTARRAYSIZE(szPrefix) - 1;
	theApp.m_ProjectDir.MakeRelativePath(szFile, szRelative, LTARRAYSIZE(szStatus) - (LTARRAYSIZE(szPrefix) - 1));

	WIN32_FILE_ATTRIBUTE_DATA FileData;
	if(!GetFileAttributesEx(szFile, GetFileExInfoStandard, &FileData))
		return false;

	CAssetResource* pResource = m_ResourceBank.Allocate();
	if(!pResource)
		return false;

	pResource->m_pDocument		= this;
	pResource->m_bVisible		= true;
	pResource->m_nName			= AddString(szRelative);
	pResource->m_nType			= AddString(szType);
	pResource->m_nShortName		= pResource->m_nName;
	pResource->m_nSourceFile	= pResource->m_nName;

	for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
		pResource->m_PlatformSize[nPlatform].m_nThisSize = ((uint64)FileData.nFileSizeHigh << 32) | FileData.nFileSizeLow;

	TResourceList::iterator itPos = std::lower_bound(m_ResourceList.begin(), m_ResourceList.end(), pResource->m_nName, SResourceNameLess());
	m_ResourceList.insert(itPos, pResource);

	AddResourceToTree(pResource);
	return true;
}

CAssetResource* CAssetViewDoc::AddResource(LPCTSTR szSource, uint32 nSource, uint32 nName, uint32 nType, const CAssetLibrarySourceReadOnly::TParameterList* pParamList, bool bExists)
{
	CAssetResource* pResource = m_ResourceBank.Allocate();
	if(!pResource)
		return NULL;

	if(!szSource)
		szSource = GetString(nSource);

	pResource->m_pDocument	= this;
	pResource->m_bVisible	= true;
	pResource->m_bExists	= bExists;
	pResource->m_nName		= nName;

	char szPath[512];
	theApp.m_ProjectDir.GetResourcePath(GetString(nName), szPath, LTARRAYSIZE(szPath));

	WIN32_FILE_ATTRIBUTE_DATA FileData;
	if(GetFileAttributesEx(szPath, GetFileExInfoStandard, &FileData) && (FileData.dwFileAttributes != INVALID_FILE_ATTRIBUTES))
	{
		for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
			pResource->m_PlatformSize[nPlatform].m_nThisSize = ((uint64)FileData.nFileSizeHigh << 32) | FileData.nFileSizeLow;
	}
	else
	{
		for(uint32 nPlatform = 0; nPlatform < eToolsPlatformCount; nPlatform++)
			pResource->m_PlatformSize[nPlatform].m_nThisSize = 0;
	}

	pResource->m_nType			= nType;
	pResource->m_nShortName		= nName;
	pResource->m_nSourceFile	= nSource;

	if(pParamList)
	{
		uint32 nParamCount = (uint32)pParamList->size();
		for(uint32 nParam = 0; nParam < nParamCount; nParam++)
		{
			CAssetLibrarySourceReadOnly::SParameter* pParam = (*pParamList)[nParam];
			if(!pParam)
				continue;

			CAssetProperty* pProperty = m_PropertyBank.Allocate();
			if(!pProperty)
				continue;

			char szValue[256];

			pProperty->m_pDocument = this;

			GetAssetPath(pParam->m_pszName, szSource, szValue, LTARRAYSIZE(szValue));
			pProperty->m_nName			= AddString(szValue);
			pProperty->m_nType			= AddString(pParam->m_pszType);

			GetAssetPath(pParam->m_pszValue, szSource, szValue, LTARRAYSIZE(szValue));
			pProperty->m_nValue			= AddString(szValue);
			pProperty->m_nPlatformFlags	= GetPlatformFlags(pParam->m_pszPlatform);

			pResource->m_PropertyList.push_back(pProperty);
		}
	}

	AddResourceToTree(pResource);

	TResourceList::iterator itPos = std::lower_bound(m_ResourceList.begin(), m_ResourceList.end(), pResource->m_nName, SResourceNameLess());
	m_ResourceList.insert(itPos, pResource);

	return pResource;
}

bool CAssetViewDoc::FindResources(uint32 nName, uint32 nType, TResourceList& ResourceList)
{
	bool bFound = false;

	TResourceList::iterator itResource;
	for(itResource = std::lower_bound(m_ResourceList.begin(), m_ResourceList.end(), nName, SResourceNameLess()); itResource != m_ResourceList.end(); itResource++)
	{
		CAssetResource* pResource = *itResource;
		if(!pResource)
			continue;

		if(pResource->m_nName != nName)
			break;

		bFound = true;
		ResourceList.push_back(pResource);
	}

	return bFound;
}

bool CAssetViewDoc::ConnectDependency(CAssetDependency* pDependency)
{
#line 1144
	LTASSERT(pDependency, "Invalid dependency");
	if(!pDependency)
		return false;

	SAssetLink* pLink = pDependency->m_pLink;
	if(!pLink)
		return false;

	//what uses it
	TResourceList SourceList;
	if(FindResources(pLink->m_nSource, pDependency->m_nType, SourceList))
	{
		pDependency->m_SourceList.insert(pDependency->m_SourceList.end(), SourceList.begin(), SourceList.end());

		for(uint32 nSource = 0; nSource < SourceList.size(); nSource++)
		{
			CAssetResource* pSource = SourceList[nSource];
			if(pSource)
				pSource->m_DependencyFromList.push_back(pDependency);
		}
	}
	else
	{
		CString sError;
		sError.Format("Failed to locate resource '%s' of type '%s'\n", GetString(pLink->m_nSource), GetString(pDependency->m_nType));
		OutputDebugString(sError);
	}

	//what is used
	TResourceList ResourceList;
	if(FindResources(pLink->m_nResource, pLink->m_nResourceType, ResourceList))
	{
		pDependency->m_ResourceList.insert(pDependency->m_ResourceList.end(), ResourceList.begin(), ResourceList.end());

		for(uint32 nResource = 0; nResource < ResourceList.size(); nResource++)
		{
			CAssetResource* pResource = ResourceList[nResource];
			if(pResource)
				pResource->m_DependencyToList.push_back(pDependency);
		}
	}
	else
	{
		//no library has it, so the type is guessed from the name
		LPCTSTR szSource	= GetString(pLink->m_nFile);
		LPCTSTR szResource	= GetString(pLink->m_nResource);
		LPCTSTR szType		= GetString(pLink->m_nResourceType);
		if(LTStrEmpty(szType))
		{
			if(CResExtUtil::IsFileOfType(szResource, RESEXT_SOUND))
				pLink->m_nResourceType = AddString("Sound Source");
			else if(CResExtUtil::IsFileOfType(szResource, RESEXT_TEXTURE))
				pLink->m_nResourceType = AddString("Image Source");
			else if(CResExtUtil::IsFileOfType(szResource, RESEXT_WORLD_COMPRESSED) || CResExtUtil::IsFileOfType(szResource, RESEXT_WORLD_UNCOMPRESSED))
				pLink->m_nResourceType = AddString("World");
			else if(CResExtUtil::IsFileOfType(szResource, RESEXT_MODEL_COMPRESSED) || CResExtUtil::IsFileOfType(szResource, RESEXT_MODEL_UNCOMPRESSED))
				pLink->m_nResourceType = AddString("Model");
			else if(CResExtUtil::IsFileOfType(szResource, RESEXT_VIDEO_BINK))
				pLink->m_nResourceType = AddString("Video Source");
			else if(CResExtUtil::IsFileOfType(szResource, RESEXT_MATERIAL))
				pLink->m_nResourceType = AddString("Material");
			else if(CResExtUtil::GetExtensionIndex(szResource) != -1)
			{
				SHFILEINFO FileInfo;
				SHGetFileInfo(szResource, FILE_ATTRIBUTE_NORMAL, &FileInfo, sizeof(FileInfo), SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);
				pLink->m_nResourceType = AddString(FileInfo.szTypeName);
			}			else
				pLink->m_nResourceType = AddString("Unknown");

		}

		CAssetResource* pResource = AddResource(NULL, pLink->m_nFile, pLink->m_nResource, pLink->m_nResourceType, NULL, false);
		pDependency->m_ResourceList.push_back(pResource);
		pResource->m_DependencyToList.push_back(pDependency);
	}

	return true;
}

bool CAssetViewDoc::IsContainerFile(LPCTSTR szFile)
{
	int32 nExtension = CResExtUtil::GetExtensionIndex(szFile);
	if(nExtension != -1)
	{
	LPCTSTR szExtension = szFile + nExtension;
	if((LTStrICmp(szExtension, RESEXT_GAMEDATABASE_DEPENDENCY_COMPRESSED) == 0) || (LTStrICmp(szExtension, RESEXT_GAMEDATABASE_DEPENDENCY_UNCOMPRESSED) == 0) ||
	   (LTStrICmp(szExtension, RESEXT_EFFECT_COMPRESSED) == 0) || (LTStrICmp(szExtension, RESEXT_EFFECT_UNCOMPRESSED) == 0) ||
	   LTStrIEquals(szExtension, RESEXT_STRINGEDIT_DEPENDENCY_COMPRESSED) || LTStrIEquals(szExtension, RESEXT_STRINGEDIT_DEPENDENCY_UNCOMPRESSED) ||
	   LTStrIEquals(szExtension, RESEXT_MODEL_COMPRESSED) || LTStrIEquals(szExtension, RESEXT_MODEL_UNCOMPRESSED))
		return true;
	}

	return false;
}

bool CAssetViewDoc::AddResourceToTree(CAssetResource* pResource, CTreeContainer* pTreeItem, const TStringTokens& Tokens)
{
#line 1279
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return false;

	LTASSERT(pTreeItem, "Invalid tree node pointer");
	if(!pTreeItem)
		return false;

	//the folders and files
	uint32 nFolderCount = (uint32)Tokens.size() - 1;
	for(uint32 nToken = 0; nToken < nFolderCount; nToken++)
	{
		uint32 nName = AddString(Tokens[nToken].c_str());

		TResourceList::iterator itResource = std::lower_bound(pTreeItem->m_ResourceList.begin(), pTreeItem->m_ResourceList.end(), nName, SResourceShortNameLess(this));
		if((itResource != pTreeItem->m_ResourceList.end()) && ((*itResource)->m_nShortName == nName))
		{
			//a file that turns out to contain something
			CTreeContainer::TContainerList::iterator itFile = std::lower_bound(pTreeItem->m_FileList.begin(), pTreeItem->m_FileList.end(), nName, SContainerNameLess(this));

			CTreeContainer* pNewItem = new CTreeContainer;
			pNewItem->m_nName		= nName;
			pNewItem->m_pResource	= *itResource;
			pNewItem->m_bPath		= true;

			pTreeItem->m_FileList.insert(itFile, pNewItem);
			pTreeItem->m_ResourceList.erase(itResource);
			pTreeItem = pNewItem;
			continue;
		}

		CTreeContainer::TContainerList::iterator itFile = std::lower_bound(pTreeItem->m_FileList.begin(), pTreeItem->m_FileList.end(), nName, SContainerNameLess(this));
		if((itFile != pTreeItem->m_FileList.end()) && ((*itFile)->m_nName == nName))
		{
			pTreeItem = *itFile;
			continue;
		}

		CTreeContainer::TContainerList::iterator itFolder = std::lower_bound(pTreeItem->m_FolderList.begin(), pTreeItem->m_FolderList.end(), nName, SContainerNameLess(this));
		if((itFolder != pTreeItem->m_FolderList.end()) && ((*itFolder)->m_nName == nName))
		{
			pTreeItem = *itFolder;
			continue;
		}

		CTreeContainer* pNewItem = new CTreeContainer;
		pNewItem->m_nName		= nName;
		pNewItem->m_pResource	= NULL;
		pNewItem->m_bPath		= true;

		if(IsContainerFile(Tokens[nToken].c_str()))
		{
			CTreeContainer::TContainerList::iterator itNewFile = std::lower_bound(pTreeItem->m_FileList.begin(), pTreeItem->m_FileList.end(), nName, SContainerNameLess(this));
			pTreeItem->m_FileList.insert(itNewFile, pNewItem);
		}
		else
		{
			pTreeItem->m_FolderList.insert(itFolder, pNewItem);
		}
		pTreeItem = pNewItem;
	}

	//the resource itself
	uint32 nName = AddString(Tokens[Tokens.size() - 1].c_str());

	CTreeContainer::TContainerList::iterator itFolder = std::lower_bound(pTreeItem->m_FolderList.begin(), pTreeItem->m_FolderList.end(), nName, SContainerNameLess(this));
	if((itFolder != pTreeItem->m_FolderList.end()) && ((*itFolder)->m_nName == nName))
	{
		//what looked like a folder is a file
		(*itFolder)->m_pResource = pResource;

		CTreeContainer::TContainerList::iterator itFile = std::lower_bound(pTreeItem->m_FileList.begin(), pTreeItem->m_FileList.end(), nName, SContainerNameLess(this));
		pTreeItem->m_FileList.insert(itFile, *itFolder);
		pTreeItem->m_FolderList.erase(itFolder);
	}
	else
	{
		TResourceList::iterator itResource = std::lower_bound(pTreeItem->m_ResourceList.begin(), pTreeItem->m_ResourceList.end(), nName, SResourceShortNameLess(this));
		pResource->m_nShortName = nName;
		pTreeItem->m_ResourceList.insert(itResource, pResource);
	}

	return true;
}

CTreeContainer* CAssetViewDoc::AddResourceTypeToTree(CAssetResource* pResource, CTreeContainer* pTreeItem)
{
#line 1384
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return NULL;
	LTASSERT(pTreeItem, "Invalid tree item pointer");
	if(!pTreeItem)
		return NULL;

	CTreeContainer::TContainerList::iterator itType = std::lower_bound(pTreeItem->m_FolderList.begin(), pTreeItem->m_FolderList.end(), pResource->m_nType, SContainerNameLess(this));
	if((itType != pTreeItem->m_FolderList.end()) && ((*itType)->m_nName == pResource->m_nType))
		return *itType;

	CTreeContainer* pNewItem = new CTreeContainer;
	pNewItem->m_nName		= pResource->m_nType;
	pNewItem->m_pResource	= NULL;
	pNewItem->m_bPath		= false;

	pTreeItem->m_FolderList.insert(itType, pNewItem);
	return pNewItem;
}

bool CAssetViewDoc::AddResourceToTree(CAssetResource* pResource)
{
#line 1411
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return false;

	if(!m_pRootItem)
		return false;

	std::string sPath;
	if((pResource->m_nType == m_nFXType) || (pResource->m_nType == m_nRecordType) ||
	   (pResource->m_nType == m_nAnimationType) || (pResource->m_nType == m_nStringIDType))
	{
		sPath = GetString(pResource->m_nSourceFile);
		sPath += "\\";
		sPath += GetString(pResource->m_nName);
	}
	else
	{
		sPath = GetString(pResource->m_nName);
	}

	TStringTokens Tokens;
	TokenizeString(sPath.c_str(), Tokens, "\\/");

	if(m_pRootItem)
		AddResourceToTree(pResource, m_pRootItem, Tokens);

	if(m_pTypeRootItem)
	{
		CTreeContainer* pTypeItem = AddResourceTypeToTree(pResource, m_pTypeRootItem);
		if(pTypeItem)
			AddResourceToTree(pResource, pTypeItem, Tokens);
	}

	return true;
}

bool CAssetViewDoc::FindResourceInTree(CAssetResource* pResource, CTreeContainer::TContainerList& Path, CTreeContainer* pTreeItem)
{
	if(!pTreeItem)
		pTreeItem = m_pRootItem;

	TResourceList::iterator itResource = std::lower_bound(pTreeItem->m_ResourceList.begin(), pTreeItem->m_ResourceList.end(), pResource->m_nShortName, SResourceShortNameLess(this));
	if((itResource != pTreeItem->m_ResourceList.end()) && (*itResource == pResource))
		return true;

	uint32 nFileCount = (uint32)pTreeItem->m_FileList.size();
	for(uint32 nFile = 0; nFile < nFileCount; nFile++)
	{
		CTreeContainer* pFile = pTreeItem->m_FileList[nFile];
		if(!pFile)
			continue;

		if(pFile->m_pResource == pResource)
			return true;

		if(FindResourceInTree(pResource, Path, pFile))
		{
			Path.insert(Path.begin(), pFile);
			return true;
		}
	}

	uint32 nFolderCount = (uint32)pTreeItem->m_FolderList.size();
	for(uint32 nFolder = 0; nFolder < nFolderCount; nFolder++)
	{
		CTreeContainer* pFolder = pTreeItem->m_FolderList[nFolder];
		if(!pFolder)
			continue;

		if(FindResourceInTree(pResource, Path, pFolder))
		{
			Path.insert(Path.begin(), pFolder);
			return true;
		}
	}

	return false;
}

HRESULT CAssetViewDoc::ProgressFilterCallback(CProgressEvents* pEvents, void* pProgressBase)
{
	AfxOleInit();

	SFilterProgress* pProgressData = (SFilterProgress*)pProgressBase;
#line 1522
	LTASSERT(pProgressData, "Invalid progress data pointer!");
	if(!pProgressData)
		return E_FAIL;

	CAssetViewDoc* pThis = pProgressData->m_pThis;
	LTASSERT(pThis, "Invalid this pointer!");
	if(!pThis)
		return E_FAIL;

	LPCTSTR		szFile		= pProgressData->m_szFile;
	LPCOLESTR	szScript	= pProgressData->m_szScript;
	LPCOLESTR	szEngine	= pProgressData->m_szEngine;
	if(!szFile && !szScript)
		return E_FAIL;

	if(pThis->m_bCancel)
		return S_OK;

	pEvents->SetTitle("Asset Database");
	pEvents->SetStatus("Initializing...");
	pEvents->SetPosition(0);

	CMPActiveScriptSite ScriptSite;
	if(szEngine)
	{
		CLSID clsid;
		CLSIDFromProgID(szEngine, &clsid);
		if(!ScriptSite.CreateScriptEngine(clsid))
			return E_FAIL;
	}
	else if(!szFile || !ScriptSite.CreateScriptEngineFromFile(szFile))
		return E_FAIL;

	if(!ScriptSite.AddNamedItem(L"Document", pThis, SCRIPTITEM_ISVISIBLE))
		return E_FAIL;

	ScriptSite.AddTypeLib(LIBID_AssetView, 1, 0, 0);

	if(szFile)
	{
		if(!ScriptSite.ParseScriptFile(szFile))
			return E_FAIL;
	}
	else if(!ScriptSite.ParseScriptText(szScript))
		return E_FAIL;

	if(pThis->m_bCancel)
		return S_OK;

	ScriptSite.SetScriptState(SCRIPTSTATE_CONNECTED);

	if(pThis->m_bCancel)
		return S_OK;

	pEvents->SetPosition(5);
	pEvents->SetStatus("Filtering...");

	CString sResult;
	ScriptSite.InvokeHelperName(L"OnBeginFilter", DISPATCH_METHOD, VT_BSTR, &sResult, NULL);
	pEvents->SetPosition(10);

	pThis->m_nVisibleCount = 0;

	bool bSuccess = true;
	uint32 nResourceCount = (uint32)pThis->m_ResourceList.size();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		if(pThis->m_bCancel)
			return S_OK;

		CAssetResource* pResource = pThis->m_ResourceList[nResource];
		if(!pResource)
			continue;

		BOOL bVisible = FALSE;
		if(!ScriptSite.InvokeHelperName(L"OnFilter", DISPATCH_METHOD, VT_BOOL, &bVisible, VTS_DISPATCH, pResource->GetIDispatch(TRUE)))
		{
			pEvents->m_pProgress->MessageBox("Failed to execute the \"OnFilter\" function in the requested script", "OnFilter Failed", MB_ICONERROR);
			bSuccess = false;
			break;
		}

		pResource->m_bVisible = (bVisible == TRUE);
		if(bVisible)
			pThis->m_nVisibleCount++;

		pEvents->SetPosition((nResource * 80) / nResourceCount + 10);
	}
	pEvents->SetPosition(90);

	ScriptSite.InvokeHelperName(L"OnEndFilter", DISPATCH_METHOD, VT_EMPTY, NULL, NULL);
	pEvents->SetPosition(100);

	return bSuccess ? S_OK : E_FAIL;
}

bool CAssetViewDoc::FilterByFile(LPCTSTR szFile)
{
	SFilterProgress Progress;
	Progress.m_pThis	= this;
	Progress.m_szFile	= szFile;
	Progress.m_szScript	= NULL;
	Progress.m_szEngine	= NULL;

	m_bCancel = false;

	CProgressDlg Dlg(ProgressFilterCallback, ProgressCancelCallback, &Progress, AfxGetMainWnd());
	Dlg.DoModal();
	theApp.PumpMessages();

	if(m_bCancel || FAILED(Dlg.m_hResult))
		ClearFilter();
	else
		UpdateAllViews(NULL, eUpdate_Filter);

	return !m_bCancel;
}

bool CAssetViewDoc::FilterByScript(LPCOLESTR szScript, LPCOLESTR szEngine)
{
	SFilterProgress Progress;
	Progress.m_pThis	= this;
	Progress.m_szFile	= NULL;
	Progress.m_szScript	= szScript;
	Progress.m_szEngine	= szEngine;

	m_bCancel = false;

	CProgressDlg Dlg(ProgressFilterCallback, ProgressCancelCallback, &Progress, AfxGetMainWnd());
	Dlg.DoModal();
	theApp.PumpMessages();

	if(m_bCancel || FAILED(Dlg.m_hResult))
		ClearFilter();
	else
		UpdateAllViews(NULL, eUpdate_Filter);

	return !m_bCancel;
}

void CAssetViewDoc::ClearFilter()
{
	uint32 nResourceCount = GetResourceCountInternal();
	for(uint32 nResource = 0; nResource < nResourceCount; nResource++)
	{
		CAssetResource* pResource = m_ResourceList[nResource];
		if(pResource)
			pResource->m_bVisible = true;
	}

	m_nVisibleCount = nResourceCount;
	UpdateAllViews(NULL, eUpdate_Filter);
}

int CAssetViewDoc::GetIconIndexForResource(CAssetResource* pResource)
{
#line 1665
	LTASSERT(pResource, "Invalid resource pointer");
	if(!pResource)
		return 0;

	if(IsResourceDiskFile(pResource))
	{
		LPCTSTR szName = GetString(pResource->m_nShortName);
		int32 nExtension = CResExtUtil::GetExtensionIndex(szName);
		if(nExtension != -1)
		{
			CString sExtension(szName + nExtension);
			sExtension.MakeLower();

			TIconList::iterator itIcon;
			itIcon = std::lower_bound(m_IconList.begin(), m_IconList.end(), (LPCTSTR)sExtension);
			if((itIcon != m_IconList.end()) && LTStrEquals(sExtension, itIcon->m_sExtension))
				return itIcon->m_nIcon;

			return LoadExtensionIcon(sExtension, itIcon);
		}

		return GetIconIndexForType(pResource);
	}

	if(IsResourceAnimation(pResource))
		return 2;
	if(IsResourceFX(pResource))
		return 3;
	if(IsResourceRecord(pResource))
		return 4;
	if(IsResourceStringID(pResource))
		return 5;

	return 0;
}

int CAssetViewDoc::GetIconIndexForType(CAssetResource* pResource)
{
	LPCTSTR szType = GetString(pResource->m_nType);

	LPCTSTR szExtension = "";
	if(LTStrICmp(szType, "Sound") == 0)
		szExtension = "wav";

	TIconList::iterator itIcon;
	itIcon = std::lower_bound(m_IconList.begin(), m_IconList.end(), szExtension);
	if((itIcon != m_IconList.end()) && LTStrEquals(szExtension, itIcon->m_sExtension))
		return itIcon->m_nIcon;

	return LoadExtensionIcon(szExtension, itIcon);
}

void CAssetViewDoc::GetIconIndexForFile(uint32 nFile, int& nIcon, int& nSelectedIcon)
{
	LPCTSTR szName = GetString(nFile);
	int32 nExtension = CResExtUtil::GetExtensionIndex(szName);
	if(nExtension != -1)
	{
		CString sExtension(szName + nExtension);
		sExtension.MakeLower();

		TIconList::iterator itIcon;
		itIcon = std::lower_bound(m_IconList.begin(), m_IconList.end(), (LPCTSTR)sExtension);
		if((itIcon != m_IconList.end()) && LTStrEquals(sExtension, itIcon->m_sExtension))
			nIcon = nSelectedIcon = itIcon->m_nIcon;
		else
			nIcon = nSelectedIcon = LoadExtensionIcon(sExtension, itIcon);
	}
	else
	{
		nIcon			= 0;
		nSelectedIcon	= 1;
	}
}

int CAssetViewDoc::LoadExtensionIcon(LPCTSTR szExtension, TIconList::iterator& itPos)
{
	if((LTStrICmp(szExtension, RESEXT_GAMEDATABASE_DEPENDENCY_COMPRESSED) == 0) || (LTStrICmp(szExtension, RESEXT_GAMEDATABASE_DEPENDENCY_UNCOMPRESSED) == 0))
	{
		char szPath[512];
		theApp.m_ProjectDir.GetToolsPath("GDBEdit.exe", szPath, LTARRAYSIZE(szPath));
		return AddExtensionIcon(szExtension, itPos, szPath, 0);
	}
	else if((LTStrICmp(szExtension, RESEXT_MODEL_COMPRESSED) == 0) || (LTStrICmp(szExtension, RESEXT_MODEL_UNCOMPRESSED) == 0))
	{
		char szPath[512];
		theApp.m_ProjectDir.GetToolsPath("ModelEdit.exe", szPath, LTARRAYSIZE(szPath));
		return AddExtensionIcon(szExtension, itPos, szPath, 0);
	}
	else if((LTStrICmp(szExtension, RESEXT_STRINGEDIT_DEPENDENCY_COMPRESSED) == 0) || LTStrIEquals(szExtension, RESEXT_STRINGEDIT_DEPENDENCY_UNCOMPRESSED))
	{
		char szPath[512];
		theApp.m_ProjectDir.GetToolsPath("StringEdit.exe", szPath, LTARRAYSIZE(szPath));
		return AddExtensionIcon(szExtension, itPos, szPath, 0);
	}
	else if(LTStrIEquals(szExtension, RESEXT_EFFECT_COMPRESSED) || LTStrIEquals(szExtension, RESEXT_EFFECT_UNCOMPRESSED))
	{
		char szPath[512];
		theApp.m_ProjectDir.GetToolsPath("FxEdit.exe", szPath, LTARRAYSIZE(szPath));
		return AddExtensionIcon(szExtension, itPos, szPath, 0);
	}
	else
	{
		CString sFile("Test.");
		sFile += szExtension;

		SHFILEINFO FileInfo;
		SHGetFileInfo(sFile, FILE_ATTRIBUTE_NORMAL, &FileInfo, sizeof(FileInfo), SHGFI_ICON | SHGFI_USEFILEATTRIBUTES | SHGFI_SMALLICON);

		int nIcon = m_ImageList.Add(FileInfo.hIcon);
		DestroyIcon(FileInfo.hIcon);

		m_IconList.insert(itPos, SExtensionIcon(szExtension, nIcon));
		return nIcon;
	}
}

int CAssetViewDoc::AddExtensionIcon(LPCTSTR szExtension, TIconList::iterator& itPos, LPCTSTR szFile, int nIndex)
{
	int nIcon = ExtractShellIcon(szExtension, itPos, szFile, nIndex);
	if(nIcon >= 0)
		return nIcon;

	HICON hIcon = NULL;
	ExtractIconEx(szFile, nIndex, NULL, &hIcon, 1);
	nIcon = m_ImageList.Add(hIcon);
	DestroyIcon(hIcon);

	m_IconList.insert(itPos, SExtensionIcon(szExtension, nIcon));
	return nIcon;
}

int CAssetViewDoc::ExtractShellIcon(LPCTSTR szExtension, TIconList::iterator& itPos, LPCTSTR szFile, int nIndex)
{
	typedef HRESULT (STDAPICALLTYPE *TExtractIconFn)(LPCWSTR, int, UINT, HICON*, HICON*, UINT);

	HMODULE hShell = LoadLibrary("shell32.dll");
	if(!hShell)
		return -1;

	TExtractIconFn pfnExtractIcon = (TExtractIconFn)GetProcAddress(hShell, "SHDefExtractIconW");
	if(!pfnExtractIcon)
	{
		FreeLibrary(hShell);
		return -1;
	}

	HICON hIcon = NULL;
	pfnExtractIcon(MPA2W(szFile), nIndex, GIL_SIMULATEDOC, NULL, &hIcon, 0);

	int nIcon = m_ImageList.Add(hIcon);
	DestroyIcon(hIcon);

	m_IconList.insert(itPos, SExtensionIcon(szExtension, nIcon));

	FreeLibrary(hShell);
	return nIcon;
}

void CAssetViewDoc::GoBack(CView* pSender)
{
	if(m_nHistoryPos + 1 >= m_HistoryList.size())
		return;

	THistoryList::iterator itHistory = m_HistoryList.begin();
	std::advance(itHistory, ++m_nHistoryPos);

	if(m_pSelected != *itHistory)
	{
		m_pSelected = *itHistory;
		UpdateAllViews(pSender, eUpdate_Selection);
	}
}

void CAssetViewDoc::GoForward(CView* pSender)
{
	if(!m_nHistoryPos)
		return;

	THistoryList::iterator itHistory = m_HistoryList.begin();
	std::advance(itHistory, --m_nHistoryPos);

	if(m_pSelected != *itHistory)
	{
		m_pSelected = *itHistory;
		UpdateAllViews(pSender, eUpdate_Selection);
	}
}


//------------------------------------------------------------------
// the methods of IAssetViewDoc

ULONG CAssetViewDoc::GetResourceCount()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return (ULONG)m_ResourceList.size();
}

IDispatch* CAssetViewDoc::GetResource(ULONG nResource)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

#line 1941
	LTASSERT(nResource < m_ResourceList.size(), "Invalid resource index");
	if(nResource >= m_ResourceList.size())
		return NULL;

	CAssetResource* pResource = m_ResourceList[nResource];
	if(!pResource)
		return NULL;

	return pResource->GetIDispatch(TRUE);
}

ULONG CAssetViewDoc::GetDependencyCount()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return (ULONG)m_DependencyList.size();
}

IDispatch* CAssetViewDoc::GetDependency(ULONG nDependency)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

#line 1964
	LTASSERT(nDependency < m_DependencyList.size(), "Invalid dependency index");
	if(nDependency >= m_DependencyList.size())
		return NULL;

	CAssetDependency* pDependency = m_DependencyList[nDependency];
	if(!pDependency)
		return NULL;

	return pDependency->GetIDispatch(TRUE);
}

ULONG CAssetViewDoc::GetActivePlatform()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return m_nActivePlatform;
}

void CAssetViewDoc::SetActivePlatform(ULONG nPlatform)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	m_nActivePlatform = ((EToolsPlatform)nPlatform >= eToolsPlatformCount) ? eToolsPlatform_Source : (EToolsPlatform)nPlatform;
	UpdateAllViews(NULL, eUpdate_Filter);
}

void CAssetViewDoc::Back()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	GoBack(NULL);
}

void CAssetViewDoc::Forward()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	GoForward(NULL);
}
