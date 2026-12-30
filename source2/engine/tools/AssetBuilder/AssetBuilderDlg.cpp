#include "stdafx.h"
#include "AssetBuilder.h"
#include "AssetBuilderDlg.h"
#include "AssetPackerList.h"
#include "AssetPacker.h"
#include "AssetFileList.h"
#include "AssetSourceControl.h"
#include "GatherAssets.h"
#include "PackingMessageList.h"
#include "BuilderLog.h"
#include "SimpleSplitter.h"
#include <time.h>

#define REG_BUILDER				"Dialogs\\Builder"

// The timer that checks if the packing thread is done
#define TIMER_CHECK_THREAD		200
#define TIMER_CHECK_DELAY		50

// The smallest size of the window
static const int MIN_WINDOW_WIDTH	= 350;
static const int MIN_WINDOW_HEIGHT	= 280;

// Shared with the packing thread
static CCriticalSection	g_CancelSection;
static bool				g_bCancel = false;
bool					g_bError = false;

// Shared with the thread of the wait dialog
static CCriticalSection	g_GatherSection;
static bool				g_bGathered = false;

static bool IsCancelled()
{
	g_CancelSection.Lock();
	bool bCancel = g_bCancel;
	g_CancelSection.Unlock();
	return bCancel;
}

static void SetCancelled(bool bCancel)
{
	g_CancelSection.Lock();
	g_bCancel = bCancel;
	g_CancelSection.Unlock();
}

static bool IsGathered()
{
	g_GatherSection.Lock();
	bool bGathered = g_bGathered;
	g_GatherSection.Unlock();
	return bGathered;
}

static void SetGathered(bool bGathered)
{
	g_GatherSection.Lock();
	g_bGathered = bGathered;
	g_GatherSection.Unlock();
}

// What the packing thread works with, the thread frees it
struct SPackingInfo
{
	CAssetFileList*			m_pFileList;
	CAssetBuilderDlg*		m_pDlg;
	const CProjectDirInfo*	m_pProjectDir;
};

IMPLEMENT_DYNAMIC(CAssetBuilderDlg, CDialog)

// Adds an item with an empty list of messages
static HTREEITEM AddTreeItem(const char* pszText, HTREEITEM hParent, CTreeCtrl* pTree, int nImage, int nSelectedImage)
{
	HTREEITEM hItem = pTree->InsertItem(pszText, nImage, nSelectedImage, hParent, TVI_LAST);
	if(!hItem)
		return NULL;

	CPackingMessageList* pMessages = new CPackingMessageList;
	if(!pMessages)
	{
		pTree->DeleteItem(hItem);
		return NULL;
	}
	pTree->SetItemData(hItem, (DWORD_PTR)pMessages);

	// show the first two levels
	if(hParent != TVI_ROOT)
	{
		if(!pTree->GetParentItem(hParent) || !pTree->GetParentItem(pTree->GetParentItem(hParent)))
			pTree->Expand(hParent, TVE_EXPAND);
	}
	return hItem;
}

static void FreeTreeItem(HTREEITEM hItem, CTreeCtrl* pTree)
{
	CPackingMessageList* pMessages = (CPackingMessageList*)pTree->GetItemData(hItem);
	delete pMessages;

	HTREEITEM hChild = pTree->GetChildItem(hItem);
	while(hChild)
	{
		FreeTreeItem(hChild, pTree);
		hChild = pTree->GetNextSiblingItem(hChild);
	}
}

static HTREEITEM FindChildItem(HTREEITEM hParent, const char* pszText, CTreeCtrl* pTree)
{
	HTREEITEM hChild = pTree->GetChildItem(hParent);
	while(hChild)
	{
		if(pTree->GetItemText(hChild).CompareNoCase(pszText) == 0)
			return hChild;
		hChild = pTree->GetNextSiblingItem(hChild);
	}
	return NULL;
}

// Returns the item of the parent with the text, adds it if there is none
static HTREEITEM FindOrAddTreeItem(HTREEITEM hParent, const char* pszText, CTreeCtrl* pTree)
{
	HTREEITEM hItem = FindChildItem(hParent, pszText, pTree);
	if(!hItem)
		return AddTreeItem(pszText, hParent, pTree, 0, 0);
	return hItem;
}

static DWORD WINAPI PackingThread(LPVOID pParam)
{
	SPackingInfo* pInfo = (SPackingInfo*)pParam;
	CAssetFileList* pFileList = pInfo->m_pFileList;

	const CProjectDirInfo* pProjectDir = pInfo->m_pProjectDir;

	IAssetSourceControl* pSourceControl = pInfo->m_pDlg->CreateSourceControl();
	if(!pSourceControl)
	{
		g_bError = true;
		CPackingInterface::SendError(pInfo->m_pDlg, "Unable to create source control provider");
		return 1;
	}

	bool bSuccess = true;
	CPackingInterface Interface(pInfo->m_pDlg, pSourceControl, pProjectDir);
	CString sText;

	for(uint32 nFile = 0; nFile < pFileList->GetNumFiles(); nFile++)
	{
		if(IsCancelled())
		{
			bSuccess = false;
			break;
		}

		const char* pszFilename = pFileList->GetFilename(nFile);
		const char* pszPlatform = pFileList->GetPlatform(nFile);
		Interface.SetFile(pszFilename, pszPlatform);

		clock_t nStart = clock();

		__time64_t nTime;
		_time64(&nTime);
		char szTime[128];
		strftime(szTime, sizeof(szTime), "Start Time: %H:%M:%S", _localtime64(&nTime));
		Interface.LogMessage(szTime);

		bool bFound = false;
		for(uint32 nPacker = 0; nPacker < CAssetPackerList::GetNumPackers(); nPacker++)
		{
			IAssetPacker* pPacker = CAssetPackerList::GetPacker(nPacker);
			if(pPacker && pPacker->IsAvailable() && pPacker->SupportsFile(pszFilename, pszPlatform))
			{
				if(!pPacker->PackFile(pszFilename, pszPlatform, &Interface))
				{
					g_bError = true;
					bSuccess = false;
				}
				bFound = true;
				break;
			}
		}
		if(!bFound)
			Interface.LogWarning("Failed to find appropriate packer for resource");

		Interface.SetProgress((float)(nFile + 1) / (float)pFileList->GetNumFiles());

		clock_t nDuration = clock() - nStart;
		sText.Format("Duration: %f sec", nDuration * 0.001);
		Interface.LogMessage(sText);
	}

	delete pSourceControl;
	delete pInfo->m_pFileList;
	delete pInfo;

	return !bSuccess;
}

static DWORD WINAPI WaitDialogThread(LPVOID pParam)
{
	CDialog Dlg;
	Dlg.Create(IDD_PLEASE_WAIT, NULL);

	while(!IsGathered())
		Sleep(100);

	return 0;
}

CAssetBuilderDlg::CAssetBuilderDlg(CWnd* pParent) :
	CDialog(CAssetBuilderDlg::IDD, pParent),
	m_bFailed(false),
	m_bPauseWhenDone(true),
	m_bFullRebuild(false),
	m_bSourceControl(true),
	m_hIcon(NULL),
	m_hThread(NULL),
	m_nNumErrors(0),
	m_nNumWarnings(0),
	m_hRootItem(NULL),
	m_hCurrItem(NULL),
	m_nNumFiles(0),
	m_pSplitter(NULL)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

CAssetBuilderDlg::~CAssetBuilderDlg()
{
}

void CAssetBuilderDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_TREE_ASSETS, m_ctrlTree);
	DDX_Control(pDX, IDC_EDIT_MESSAGES, m_ctrlMessages);
	DDX_Control(pDX, IDC_SIZE_GRIP, m_ctrlSizeGrip);
	DDX_Control(pDX, IDC_PROGRESS, m_ctrlProgress);
	DDX_Control(pDX, IDOK, m_ctrlClose);
	DDX_Control(pDX, IDC_STATIC_ERRORS, m_ctrlErrorsLabel);
	DDX_Control(pDX, IDC_STATIC_WARNINGS, m_ctrlWarningsLabel);
	DDX_Control(pDX, IDC_GROUP_CURRENT_ASSET, m_ctrlCurrentAsset);
	DDX_Control(pDX, IDC_STATIC_FILE, m_ctrlFileLabel);
	DDX_Control(pDX, IDC_STATIC_PLATFORM, m_ctrlPlatformLabel);
	DDX_Control(pDX, IDC_STATIC_PROGRESS, m_ctrlProgressLabel);
	DDX_Control(pDX, IDC_STATIC_FILES, m_ctrlFilesLabel);
	DDX_Control(pDX, IDC_NUM_ERRORS, m_ctrlNumErrors);
	DDX_Control(pDX, IDC_NUM_WARNINGS, m_ctrlNumWarnings);
	DDX_Control(pDX, IDC_CURRENT_FILE, m_ctrlCurrFile);
	DDX_Control(pDX, IDC_CURRENT_PLATFORM, m_ctrlCurrPlatform);
	DDX_Control(pDX, IDC_NUM_FILES, m_ctrlNumFiles);
}

BEGIN_MESSAGE_MAP(CAssetBuilderDlg, CDialog)
	ON_WM_TIMER()
	ON_WM_SIZE()
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_ASSETS, OnTreeSelChanged)
	ON_MESSAGE(WM_PACKING_MESSAGE, OnPackingMessage)
	ON_MESSAGE(WM_PACKING_FILE, OnPackingFile)
	ON_MESSAGE(WM_PACKING_PROGRESS, OnPackingProgress)
	ON_WM_DESTROY()
	ON_WM_SIZING()
END_MESSAGE_MAP()

BOOL CAssetBuilderDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_pSplitter = CreateSimpleSplitter(&m_ctrlTree, &m_ctrlMessages, SSS_VERT | SSS_NOEDGE | SSS_CLIPCHILDREN);
	m_pSplitter->SetSize(5);
	m_pSplitter->SetRatio(0.4f);

	m_ctrlSizeGrip.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlClose.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlProgressLabel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlFilesLabel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlNumFiles.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlProgress.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlCurrFile.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlCurrPlatform.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlMessages.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlNumErrors.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlNumWarnings.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlCurrentAsset.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlErrorsLabel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlFileLabel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlPlatformLabel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlWarningsLabel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ctrlCurrFile.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);

	SetIcon(m_hIcon, TRUE);
	SetIcon(m_hIcon, FALSE);

	((CProgressCtrl*)GetDlgItem(IDC_PROGRESS))->SetRange(0, PACKING_PROGRESS_RANGE);

	m_hRootItem = AddTreeItem("Packing", TVI_ROOT, (CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS), 0, 0);
	if(!m_hRootItem)
		return FALSE;
	CTreeCtrl* pTree = (CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS);
	pTree->SelectItem(m_hRootItem);

	m_ToolTip.Create(this);

	UpdateNumWarnings();
	UpdateNumErrors();
	UpdateCurrentFile();
	UpdateNumFiles();

	if(!LocateProject(m_sProjectFile, m_ProjectDir))
	{
		LogError("Unable to locate the project locator file in or above the directory %s", m_sProjectFile);
		m_bFailed = true;
		return TRUE;
	}

	m_sGame = m_ProjectDir.m_sGame.c_str();
	UpdateTitle();

	CAssetFileList* pFileList = GatherFiles();
	if(!pFileList)
	{
		m_bFailed = true;
		return TRUE;
	}

	m_nNumFiles = pFileList->GetNumFiles();
	UpdateNumFiles();

	m_hThread = StartPacking(pFileList);
	if(!m_hThread)
	{
		m_bFailed = true;
		return TRUE;
	}

	GetDlgItem(IDOK)->ModifyStyle(WS_VISIBLE, 0);
	SetTimer(TIMER_CHECK_THREAD, TIMER_CHECK_DELAY, NULL);

	LoadSettings();

	CRect rcClient;
	GetClientRect(&rcClient);
	LayoutControls(rcClient.right - rcClient.left, rcClient.bottom - rcClient.top);

	return TRUE;
}

IAssetSourceControl* CAssetBuilderDlg::CreateSourceControl()
{
	CAssetSourceControl* pSourceControl = new CAssetSourceControl(this);
	if(!pSourceControl)
	{
		LogError("Unable to allocate memory for the source control provider");
		return NULL;
	}

	if(!pSourceControl->Init(m_ProjectDir, !m_bSourceControl))
	{
		LogError("Failed to connect to the source control provider");
		delete pSourceControl;
		return NULL;
	}
	return pSourceControl;
}

void CAssetBuilderDlg::UpdateNumErrors()
{
	CString sText;
	sText.Format("%d", m_nNumErrors);
	GetDlgItem(IDC_NUM_ERRORS)->SetWindowText(sText);
}

void CAssetBuilderDlg::UpdateNumWarnings()
{
	CString sText;
	sText.Format("%d", m_nNumWarnings);
	GetDlgItem(IDC_NUM_WARNINGS)->SetWindowText(sText);
}

void CAssetBuilderDlg::UpdateCurrentFile()
{
	GetDlgItem(IDC_CURRENT_FILE)->SetWindowText(m_sCurrFile);
	GetDlgItem(IDC_CURRENT_PLATFORM)->SetWindowText(m_sCurrPlatform);
}

void CAssetBuilderDlg::UpdateNumFiles()
{
	CString sText;
	sText.Format("%d", m_nNumFiles);
	GetDlgItem(IDC_NUM_FILES)->SetWindowText(sText);
}

void CAssetBuilderDlg::UpdateTitle()
{
	CString sText;
	sText.Format("%s - Asset Builder", m_sGame);
	SetWindowText(sText);
}

CAssetFileList* CAssetBuilderDlg::GatherFiles()
{
	CAssetFileList* pFileList = new CAssetFileList;
	if(!pFileList)
	{
		LogError("Unable to allocate memory for the file listing");
		return NULL;
	}

	DWORD nThreadID;
	HANDLE hWaitThread = CreateThread(NULL, 0, WaitDialogThread, NULL, 0, &nThreadID);

	bool bResult = GatherAssets(m_ProjectDir, m_sExtensions, m_sPlatforms, m_bFullRebuild, *pFileList);

	SetGathered(true);
	WaitForSingleObject(hWaitThread, INFINITE);

	if(!bResult)
	{
		LogError("Unable to gather file listing for files beneath the directory %s", m_ProjectDir.GetResourceRoot());
		delete pFileList;
		return NULL;
	}
	return pFileList;
}

HANDLE CAssetBuilderDlg::StartPacking(CAssetFileList* pFileList)
{
	SPackingInfo* pInfo = new SPackingInfo;
	if(!pInfo)
	{
		LogError("Unable to allocate memory for the thread information object");
		delete pFileList;
		return NULL;
	}

	pInfo->m_pFileList = pFileList;
	pInfo->m_pDlg = this;
	pInfo->m_pProjectDir = &m_ProjectDir;

	DWORD nThreadID;
	HANDLE hThread = CreateThread(NULL, 0, PackingThread, pInfo, 0, &nThreadID);
	if(!hThread)
	{
		LogError("Unable to create background thread for packing of assets");
		delete pFileList;
		return NULL;
	}
	return hThread;
}

inline bool CAssetBuilderDlg::IsPacking() const
{
	if(!m_hThread)
		return false;

	DWORD nExitCode;
	if(GetExitCodeThread(m_hThread, &nExitCode) && nExitCode != STILL_ACTIVE)
		return false;
	return true;
}

void CAssetBuilderDlg::OnTimer(UINT nIDEvent)
{
	if(nIDEvent == TIMER_CHECK_THREAD)
	{
		KillTimer(TIMER_CHECK_THREAD);

		if(!IsPacking())
		{
			GetDlgItem(IDOK)->ModifyStyle(0, WS_VISIBLE);
			Invalidate();

			CString sText;
			sText.Format("%s - Finished Packing Assets", m_sGame);
			SetWindowText(sText);

			GetDlgItem(IDC_PROGRESS)->EnableWindow(FALSE);

			if(!m_bPauseWhenDone)
				OnOK();
		}
		else
		{
			SetTimer(TIMER_CHECK_THREAD, TIMER_CHECK_DELAY, NULL);
		}
	}

	CDialog::OnTimer(nIDEvent);
}

void CAssetBuilderDlg::SetProgress(float fProgress)
{
	((CProgressCtrl*)GetDlgItem(IDC_PROGRESS))->SetPos((int)(uint32)(fProgress * PACKING_PROGRESS_RANGE));

	if(IsIconic())
	{
		CString sText;
		sText.Format("%d%% - Packing", (uint32)(fProgress * 100.0f));

		CString sOldText;
		GetWindowText(sOldText);
		if(sOldText != sText)
			SetWindowText(sText);
	}
}

LRESULT CAssetBuilderDlg::OnPackingFile(WPARAM wParam, LPARAM lParam)
{
	char* pszPlatform = (char*)wParam;
	char* pszFilename = (char*)lParam;

	m_hCurrItem = NULL;

	char szRelative[MAX_PATH];
	m_ProjectDir.MakeRelativePath(pszFilename, szRelative, sizeof(szRelative));

	HTREEITEM hPlatform = FindOrAddTreeItem(m_hRootItem, pszPlatform, (CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS));
	if(hPlatform)
		m_hCurrItem = AddTreeItem(szRelative, hPlatform, (CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS), 0, 0);

	m_sCurrFile = szRelative;
	m_sCurrPlatform = pszPlatform;
	UpdateCurrentFile();

	delete [] pszPlatform;
	delete [] pszFilename;
	return 0;
}

LRESULT CAssetBuilderDlg::OnPackingProgress(WPARAM wParam, LPARAM lParam)
{
	SetProgress((float)wParam / (float)PACKING_PROGRESS_RANGE);
	return 0;
}

void CAssetBuilderDlg::ShowMessage(EMessageSeverity eSeverity, const char* pszMessage)
{
	CRichEditCtrl* pEdit = (CRichEditCtrl*)GetDlgItem(IDC_EDIT_MESSAGES);

	long nOldStart, nOldEnd;
	pEdit->GetSel(nOldStart, nOldEnd);

	pEdit->SetSel(-1, -1);
	long nStart, nEnd;
	pEdit->GetSel(nStart, nEnd);

	CString sText(pszMessage);
	sText += "\r\n";
	pEdit->ReplaceSel(sText);

	pEdit->SetSel(nStart, -1);

	CHARFORMAT Format;
	pEdit->GetSelectionCharFormat(Format);
	Format.dwMask |= CFM_COLOR;
	Format.dwEffects &= ~CFE_AUTOCOLOR;
	switch(eSeverity)
	{
	case eSeverity_Error:	Format.crTextColor = RGB(255, 0, 0);	break;
	case eSeverity_Warning:	Format.crTextColor = RGB(255, 128, 0);	break;
	case eSeverity_Message:	Format.crTextColor = RGB(0, 0, 0);		break;
	}
	pEdit->SetSelectionCharFormat(Format);

	pEdit->SetSel(nOldStart, nOldEnd);
}

void CAssetBuilderDlg::FreeTree()
{
	CTreeCtrl* pTree = (CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS);
	FreeTreeItem(m_hRootItem, pTree);
	pTree->DeleteAllItems();
	m_hRootItem = NULL;
	m_hCurrItem = NULL;
}

void CAssetBuilderDlg::LayoutProgress(const CRect& rcArea)
{
	CRect rcClose;
	if(::IsWindow(m_ctrlClose.GetSafeHwnd()))
	{
		m_ctrlClose.GetWindowRect(&rcClose);
		m_ctrlClose.SetWindowPos(NULL, rcArea.right - rcClose.Width(), rcArea.bottom - rcClose.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	CRect rcProgress;
	if(::IsWindow(m_ctrlProgress.GetSafeHwnd()))
	{
		m_ctrlProgress.GetWindowRect(&rcProgress);
		m_ctrlProgress.SetWindowPos(NULL, rcArea.left, rcArea.bottom - rcProgress.Height(), rcArea.Width() - rcClose.Width() - 8, rcProgress.Height(), SWP_NOZORDER);
	}

	if(::IsWindow(m_ctrlProgressLabel.GetSafeHwnd()))
		m_ctrlProgressLabel.SetWindowPos(NULL, rcArea.left, rcArea.bottom - rcProgress.Height() - 18, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

	CRect rcNumFiles;
	if(::IsWindow(m_ctrlNumFiles.GetSafeHwnd()))
	{
		m_ctrlNumFiles.GetWindowRect(&rcNumFiles);
		m_ctrlNumFiles.SetWindowPos(NULL, rcArea.right - rcNumFiles.Width() - rcClose.Width() - 8, rcArea.bottom - rcProgress.Height() - 18, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_ctrlFilesLabel.GetSafeHwnd()))
	{
		CRect rcLabel;
		m_ctrlFilesLabel.GetWindowRect(&rcLabel);
		m_ctrlFilesLabel.SetWindowPos(NULL, rcArea.right - rcLabel.Width() - rcNumFiles.Width() - rcClose.Width() - 8, rcArea.bottom - rcProgress.Height() - 18, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CAssetBuilderDlg::LayoutCurrentAsset(const CRect& rcArea)
{
	CRect rcWindow;

	if(::IsWindow(m_ctrlCurrentAsset.GetSafeHwnd()))
		m_ctrlCurrentAsset.SetWindowPos(&CWnd::wndBottom, rcArea.left, rcArea.top, rcArea.Width(), rcArea.Height(), 0);

	if(::IsWindow(m_ctrlFileLabel.GetSafeHwnd()))
		m_ctrlFileLabel.SetWindowPos(NULL, rcArea.left + 10, rcArea.top + 20, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

	if(::IsWindow(m_ctrlCurrFile.GetSafeHwnd()))
	{
		m_ctrlCurrFile.GetWindowRect(&rcWindow);
		m_ctrlCurrFile.SetWindowPos(NULL, rcArea.left + 65, rcArea.top + 20, rcArea.Width() - 80, rcWindow.Height(), SWP_NOZORDER);
	}

	if(::IsWindow(m_ctrlPlatformLabel.GetSafeHwnd()))
		m_ctrlPlatformLabel.SetWindowPos(NULL, rcArea.left + 10, rcArea.top + 48, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

	if(::IsWindow(m_ctrlCurrPlatform.GetSafeHwnd()))
	{
		m_ctrlCurrPlatform.GetWindowRect(&rcWindow);
		m_ctrlCurrPlatform.SetWindowPos(NULL, rcArea.left + 65, rcArea.top + 48, rcArea.Width() - 80, rcWindow.Height(), SWP_NOZORDER);
	}
}

void CAssetBuilderDlg::LayoutCounts(const CRect& rcArea)
{
	if(::IsWindow(m_ctrlErrorsLabel.GetSafeHwnd()))
	{
		CRect rcWindow;
		m_ctrlErrorsLabel.GetWindowRect(&rcWindow);
		ScreenToClient(&rcWindow);
		m_ctrlErrorsLabel.SetWindowPos(NULL, rcWindow.left, rcArea.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_ctrlWarningsLabel.GetSafeHwnd()))
	{
		CRect rcWindow;
		m_ctrlWarningsLabel.GetWindowRect(&rcWindow);
		ScreenToClient(&rcWindow);
		m_ctrlWarningsLabel.SetWindowPos(NULL, rcWindow.left, rcArea.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_ctrlNumErrors.GetSafeHwnd()))
	{
		CRect rcWindow;
		m_ctrlNumErrors.GetWindowRect(&rcWindow);
		ScreenToClient(&rcWindow);
		m_ctrlNumErrors.SetWindowPos(NULL, rcWindow.left, rcArea.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_ctrlNumWarnings.GetSafeHwnd()))
	{
		CRect rcWindow;
		m_ctrlNumWarnings.GetWindowRect(&rcWindow);
		ScreenToClient(&rcWindow);
		m_ctrlNumWarnings.SetWindowPos(NULL, rcWindow.left, rcArea.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CAssetBuilderDlg::LoadSettings()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	rcWindow.left = theApp.GetProfileInt(REG_BUILDER, "Window.Left", rcWindow.left);
	rcWindow.right = theApp.GetProfileInt(REG_BUILDER, "Window.Right", rcWindow.right);
	rcWindow.top = theApp.GetProfileInt(REG_BUILDER, "Window.Top", rcWindow.top);
	rcWindow.bottom = theApp.GetProfileInt(REG_BUILDER, "Window.Bottom", rcWindow.bottom);
	SetWindowPos(NULL, rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(), SWP_NOZORDER);

	if(m_pSplitter)
	{
		float fRatio = theApp.GetProfileFloat(REG_BUILDER, "Splitter", 0.4f);
		m_pSplitter->SetRatio(max(0.0f, min(1.0f, fRatio)));
	}

	if(theApp.GetProfileInt(REG_BUILDER, "Zoomed", 0))
		ShowWindow(SW_MAXIMIZE);
}

void CAssetBuilderDlg::SaveSettings()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	if(!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(REG_BUILDER, "Window.Left", rcWindow.left);
		theApp.WriteProfileInt(REG_BUILDER, "Window.Right", rcWindow.right);
		theApp.WriteProfileInt(REG_BUILDER, "Window.Top", rcWindow.top);
		theApp.WriteProfileInt(REG_BUILDER, "Window.Bottom", rcWindow.bottom);
	}

	if(!IsIconic())
		theApp.WriteProfileInt(REG_BUILDER, "Zoomed", IsZoomed() == TRUE);

	if(m_pSplitter)
		theApp.WriteProfileFloat(REG_BUILDER, "Splitter", m_pSplitter->GetRatio());
}

void CAssetBuilderDlg::ShowSelectedMessages()
{
	CRichEditCtrl* pEdit = (CRichEditCtrl*)GetDlgItem(IDC_EDIT_MESSAGES);
	pEdit->SetSel(0, -1);
	pEdit->ReplaceSel("");

	HTREEITEM hItem = ((CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS))->GetSelectedItem();
	if(!hItem)
		return;

	CPackingMessageList* pMessages = (CPackingMessageList*)((CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS))->GetItemData(hItem);
	if(!pMessages)
		return;

	for(uint32 nMessage = 0; nMessage < pMessages->GetNumMessages(); nMessage++)
		ShowMessage(pMessages->GetMessageSeverity(nMessage), pMessages->GetMessage(nMessage));

	GetDlgItem(IDC_EDIT_MESSAGES)->Invalidate();
}

void CAssetBuilderDlg::OnCancel()
{
	if(!IsPacking() || IsCancelled())
	{
		if(g_bError)
			m_bFailed = true;
		FreeTree();
		CDialog::OnCancel();
		return;
	}

	if(MessageBox("Processing is not yet complete. Are you sure you want to cancel? Note that cancelling the build will wait until after the current resource has finished processing before exiting to avoid corrupted resources.", "Cancel Processing", MB_YESNO | MB_ICONQUESTION) == IDNO)
		return;

	SetCancelled(true);
	m_bFailed = true;
	m_bPauseWhenDone = false;
}

void CAssetBuilderDlg::AddItemMessage(HTREEITEM hItem, EMessageSeverity eSeverity, const char* pszMessage)
{
	if(!hItem)
		return;

	CPackingMessageList* pMessages = (CPackingMessageList*)((CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS))->GetItemData(hItem);
	if(!pMessages)
		return;

	pMessages->AddMessage(eSeverity, pszMessage);

	if(hItem == ((CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS))->GetSelectedItem())
		ShowMessage(eSeverity, pszMessage);
}

void CAssetBuilderDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);

	switch(nSide)
	{
	case WMSZ_LEFT:
		pRect->left = LTMIN(pRect->right - MIN_WINDOW_WIDTH, pRect->left);
		break;
	case WMSZ_RIGHT:
		pRect->right = LTMAX(pRect->left + MIN_WINDOW_WIDTH, pRect->right);
		break;
	case WMSZ_TOP:
		pRect->top = LTMIN(pRect->bottom - MIN_WINDOW_HEIGHT, pRect->top);
		break;
	case WMSZ_TOPLEFT:
		pRect->top = LTMIN(pRect->bottom - MIN_WINDOW_HEIGHT, pRect->top);
		pRect->left = LTMIN(pRect->right - MIN_WINDOW_WIDTH, pRect->left);
		break;
	case WMSZ_TOPRIGHT:
		pRect->top = LTMIN(pRect->bottom - MIN_WINDOW_HEIGHT, pRect->top);
		pRect->right = LTMAX(pRect->left + MIN_WINDOW_WIDTH, pRect->right);
		break;
	case WMSZ_BOTTOM:
		pRect->bottom = LTMAX(pRect->top + MIN_WINDOW_HEIGHT, pRect->bottom);
		break;
	case WMSZ_BOTTOMLEFT:
		pRect->left = LTMIN(pRect->right - MIN_WINDOW_WIDTH, pRect->left);
		pRect->bottom = LTMAX(pRect->top + MIN_WINDOW_HEIGHT, pRect->bottom);
		break;
	case WMSZ_BOTTOMRIGHT:
		pRect->right = LTMAX(pRect->left + MIN_WINDOW_WIDTH, pRect->right);
		pRect->bottom = LTMAX(pRect->top + MIN_WINDOW_HEIGHT, pRect->bottom);
		break;
	}
}

void CAssetBuilderDlg::OnTreeSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	ShowSelectedMessages();
}

void CAssetBuilderDlg::OnOK()
{
	if(!IsPacking())
	{
		if(g_bError)
			m_bFailed = true;
		FreeTree();
		CDialog::OnOK();
	}
}

void CAssetBuilderDlg::LayoutControls(int cx, int cy)
{
	CRect rcArea;

	if(::IsWindow(m_ctrlSizeGrip.GetSafeHwnd()))
	{
		m_ctrlSizeGrip.GetWindowRect(&rcArea);
		m_ctrlSizeGrip.SetWindowPos(NULL, cx - rcArea.Width(), cy - rcArea.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_ctrlSizeGrip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}

	rcArea.left = 10;
	rcArea.top = cy - 60;
	rcArea.right = cx - 10;
	rcArea.bottom = cy - 20;
	LayoutProgress(rcArea);

	rcArea.left = 10;
	rcArea.top = cy - 136;
	rcArea.right = cx - 10;
	rcArea.bottom = cy - 60;
	LayoutCurrentAsset(rcArea);

	rcArea.left = 10;
	rcArea.top = cy - 154;
	rcArea.right = cx - 10;
	rcArea.bottom = cy - 136;
	LayoutCounts(rcArea);

	CRect rcSplitter(10, 20, cx - 10, cy - 160);
	if(m_pSplitter)
		m_pSplitter->RecalcLayout(&rcSplitter, NULL);
}

void CAssetBuilderDlg::OnDestroy()
{
	SaveSettings();

	if(m_pSplitter)
	{
		delete m_pSplitter;
		m_pSplitter = NULL;
	}

	CDialog::OnDestroy();
}

void CAssetBuilderDlg::AddMessage(HTREEITEM hItem, EMessageSeverity eSeverity, const char* pszMessage, const char* pszFilename, const char* pszPlatform)
{
	if(hItem)
	{
		AddItemMessage(hItem, eSeverity, pszMessage);

		// the errors are shown at all the items above, with the names of the items beneath
		if(eSeverity == eSeverity_Error)
		{
			CString sPrefix = ((CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS))->GetItemText(hItem) + ": ";

			HTREEITEM hParent = ((CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS))->GetParentItem(hItem);
			while(hParent)
			{
				CString sMessage = sPrefix + pszMessage;
				AddItemMessage(hParent, eSeverity_Error, sMessage);

				sPrefix = ((CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS))->GetItemText(hParent) + ": " + sPrefix;
				hParent = ((CTreeCtrl*)GetDlgItem(IDC_TREE_ASSETS))->GetParentItem(hParent);
			}
		}
	}

	switch(eSeverity)
	{
	case eSeverity_Error:
		CBuilderLog::GetSingleton().LogError(pszFilename, pszPlatform, pszMessage);
		m_nNumErrors++;
		UpdateNumErrors();
		break;
	case eSeverity_Warning:
		CBuilderLog::GetSingleton().LogWarning(pszFilename, pszPlatform, pszMessage);
		m_nNumWarnings++;
		UpdateNumWarnings();
		break;
	case eSeverity_Message:
		CBuilderLog::GetSingleton().LogMessage(pszFilename, pszPlatform, pszMessage);
		break;
	}
}

void CAssetBuilderDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);

	LayoutControls(cx, cy);
	if(!IsIconic())
		UpdateTitle();
}

bool CAssetBuilderDlg::LogError(const char* pszFormat, ...)
{
	char szMessage[512];

	va_list Args;
	va_start(Args, pszFormat);
	LTVSNPrintF(szMessage, sizeof(szMessage), pszFormat, Args);
	va_end(Args);

	AddMessage(m_hRootItem, eSeverity_Error, szMessage, "Global", "All");
	return true;
}

bool CAssetBuilderDlg::LogWarning(const char* pszFormat, ...)
{
	char szMessage[512];

	va_list Args;
	va_start(Args, pszFormat);
	LTVSNPrintF(szMessage, sizeof(szMessage), pszFormat, Args);
	va_end(Args);

	AddMessage(m_hRootItem, eSeverity_Warning, szMessage, "Global", "All");
	return true;
}

bool CAssetBuilderDlg::LogMessage(const char* pszFormat, ...)
{
	char szMessage[512];

	va_list Args;
	va_start(Args, pszFormat);
	LTVSNPrintF(szMessage, sizeof(szMessage), pszFormat, Args);
	va_end(Args);

	AddMessage(m_hRootItem, eSeverity_Message, szMessage, "Global", "All");
	return true;
}

LRESULT CAssetBuilderDlg::OnPackingMessage(WPARAM wParam, LPARAM lParam)
{
	char* pszMessage = (char*)lParam;
	AddMessage(m_hCurrItem, (EMessageSeverity)wParam, pszMessage, m_sCurrFile, m_sCurrPlatform);
	delete [] pszMessage;
	return 0;
}
