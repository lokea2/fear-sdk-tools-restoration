// MainFrm.cpp : implementation of the CMainFrame class
//

#include "stdafx.h"
#include "resource.h"
#include "AssetView.h"
#include "AssetViewDoc.h"
#include "AssetTreeView.h"
#include "AssetListView.h"
#include "MainFrm.h"
#include "SimpleSplitter.h"
#include "ThemeMgr.h"
#include "FileFilter.h"
#include "resourceextensions.h"

IMPLEMENT_DYNCREATE(CMainFrame, CSharedFrame)

BEGIN_MESSAGE_MAP(CMainFrame, CSharedFrame)
	ON_WM_CREATE()
	ON_WM_CLOSE()
	ON_MESSAGE(WM_APPCOMMAND, OnAppCommand)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ON_COMMAND(ID_ASSETS_SAVE, OnFileSave)
	ON_UPDATE_COMMAND_UI(ID_ASSETS_SAVE, OnUpdateFileSave)
	ON_COMMAND(ID_ASSETS_SAVE_AS, OnFileSaveAs)
	ON_UPDATE_COMMAND_UI(ID_ASSETS_SAVE_AS, OnUpdateFileSaveAs)
	ON_COMMAND(ID_FILTER, OnFilter)
	ON_UPDATE_COMMAND_UI(ID_FILTER, OnUpdateHasFile)
	ON_COMMAND(ID_FILTER_BY_FILE, OnFilterByFile)
	ON_UPDATE_COMMAND_UI(ID_FILTER_BY_FILE, OnUpdateHasFile)
	ON_COMMAND(ID_FILTER_CLEAR, OnClearFilter)
	ON_COMMAND(ID_EXPORT_RESULTS, OnExportResults)
	ON_COMMAND(ID_MOVE_RESULTS, OnMoveResults)
	ON_UPDATE_COMMAND_UI(ID_MOVE_RESULTS, OnUpdateHasFile)
	ON_COMMAND_EX(ID_VIEW_STANDARD_TOOLBAR, OnToolbarCheck)
	ON_UPDATE_COMMAND_UI(ID_VIEW_STANDARD_TOOLBAR, OnUpdateToolbarCheck)
	ON_COMMAND(ID_GO_BACK, OnGoBack)
	ON_COMMAND(ID_GO_FORWARD, OnGoForward)
END_MESSAGE_MAP()

static UINT indicators[] =
{
	ID_SEPARATOR,
	ID_INDICATOR_CURRENT,
	ID_INDICATOR_TOTAL,
};

CMainFrame::CMainFrame()
	: m_FilterDlg(NULL)
{
	m_pSplitter = NULL;
}

CMainFrame::~CMainFrame()
{
	if(m_pSplitter)
	{
		delete m_pSplitter;
		m_pSplitter = NULL;
	}
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if(CSharedFrame::OnCreate(lpCreateStruct) == -1)
		return -1;

	m_FilterDlg.Create(IDD_FILTER, this);

	CreateToolbar(&m_wndToolBar, &m_StandardImages, "Standard", ID_VIEW_STANDARD_TOOLBAR, IDR_MAINFRAME, IDR_MAINFRAME, RGB(255, 0, 255));
	m_wndToolBar.CreateControls();

	if(!m_wndStatusBar.Create(this) || !m_wndStatusBar.SetIndicators(indicators, sizeof(indicators) / sizeof(UINT)))
		return -1;

	EnableDocking(CBRS_ALIGN_ANY);
	m_wndToolBar.EnableDocking(CBRS_ALIGN_TOP | CBRS_ALIGN_BOTTOM);
	DockControlBar(&m_wndToolBar);

	LoadBarState("ControlBars\\MainBarState");
	RestoreWindowPosition();
	return 0;
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	if(!CSharedFrame::PreCreateWindow(cs))
		return FALSE;
	return TRUE;
}

bool CMainFrame::CreateTreeView(CCreateContext* pContext)
{
	m_pTreeView = (CAssetTreeView*)RUNTIME_CLASS(CAssetTreeView)->CreateObject();
	if(!m_pTreeView)
		return false;

	if(!m_pTreeView->Create(AFX_WS_DEFAULT_VIEW, CRect(0, 0, 0, 0), this, AFX_IDW_PANE_FIRST, pContext))
	{
		if(m_pTreeView)
			delete m_pTreeView;
		return false;
	}
	return true;
}

bool CMainFrame::CreateListView(CCreateContext* pContext)
{
	m_pListView = (CAssetListView*)RUNTIME_CLASS(CAssetListView)->CreateObject();
	if(!m_pListView)
		return false;

	if(!m_pListView->Create(AFX_WS_DEFAULT_VIEW, CRect(0, 0, 0, 0), this, AFX_IDW_PANE_FIRST + 1, pContext))
	{
		if(m_pListView)
			delete m_pListView;
		return false;
	}
	return true;
}

void CMainFrame::OnClose()
{
	SaveBarState("ControlBars\\MainBarState");
	CSharedFrame::OnClose();
}

void CMainFrame::OnUpdateFileSave(CCmdUI* pCmdUI)
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(pDoc && pDoc->IsModified())
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}

void CMainFrame::OnFileSaveAs()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_AssetDatabase, eFileFilter_All);

	CFileDialog FileDlg(FALSE, RESEXT_ASSETDATABASE_SOURCE, NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_EXPLORER | OFN_ENABLESIZING, sFilter.c_str(), this);
	switch(FileDlg.DoModal())
	{
	case IDOK:
			theApp.PumpMessages();
			if(pDoc->DoSave(FileDlg.GetPathName()))
				theApp.AddToRecentFileList(FileDlg.GetPathName());
		break;
	}
}

void CMainFrame::OnUpdateFileSaveAs(CCmdUI* pCmdUI)
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CMainFrame::OnFilter()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	m_FilterDlg.m_pDocument = pDoc;
	m_FilterDlg.ShowWindow(SW_SHOW);
}

void CMainFrame::OnExportResults()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	char szFilter[] = "CSV (Comma Delimited) (*.csv)|*.csv|All Files (*.*)|*.*||";
	CFileDialog FileDlg(FALSE, "csv", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_EXPLORER | OFN_ENABLESIZING, szFilter, this);
	switch(FileDlg.DoModal())
	{
	case IDOK:
			pDoc->ExportResults(FileDlg.GetPathName());
		break;
	}
}

void CMainFrame::RestoreWindowPosition()
{
	CSharedFrame::RestoreWindowPosition();

	float fRatio = theApp.GetProfileFloat("General", "Splitter.Main", 0.5f);
	if(m_pSplitter)
		m_pSplitter->SetRatio(fRatio);
}

void CMainFrame::SaveWindowPosition()
{
	CSharedFrame::SaveWindowPosition();
	theApp.WriteProfileFloat("General", "Splitter.Main", m_pSplitter->GetRatio());
}

//puts the commas between the thousands
void InsertCommas(CString& sNumber)
{
	int nDigits = 0;
	for(int nChar = sNumber.GetLength() - 1; nChar >= 0; --nChar)
	{
		if(_istdigit(sNumber.LockBuffer()[nChar]))
			++nDigits;
		sNumber.UnlockBuffer();

		if(nDigits == 4)
		{
			sNumber.Insert(nChar + 1, ',');
			nDigits = 1;
		}
	}
}

//the keys and buttons for "back" and "forward"
LRESULT CMainFrame::OnAppCommand(WPARAM wParam, LPARAM lParam)
{
	switch(GET_APPCOMMAND_LPARAM(lParam))
	{
	case APPCOMMAND_BROWSER_BACKWARD:
		OnGoBack();
		break;
	case APPCOMMAND_BROWSER_FORWARD:
		OnGoForward();
		break;
	}
	return 0;
}

void CMainFrame::OnGoBack()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(pDoc)
		pDoc->GoBack(NULL);
}

void CMainFrame::OnGoForward()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(pDoc)
		pDoc->GoForward(NULL);
}

//makes room for the splitter between the two views
void CMainFrame::OnLayoutLeftOver(LPRECT pRect)
{
	if(!m_pSplitter)
		return;

	CRect rcViews;
	CopyRect(&rcViews, pRect);
	if(CThemeMgr::IsAppThemed())
		rcViews.bottom++;
	m_pSplitter->RecalcLayout(&rcViews, NULL);

	CRect rcList;
	m_pListView->GetWindowRect(&rcList);
	ScreenToClient(&rcList);
	pRect->left = rcList.right + m_pSplitter->GetSize();
}

BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext)
{
	if(!CreateTreeView(pContext))
		return FALSE;
	if(!CreateListView(pContext))
		return FALSE;

	m_pSplitter = CreateSimpleSplitter(m_pTreeView, m_pListView, SSS_VERT | SSS_NOEDGE | SSS_TRACKSOLID | SSS_NOTIFYPARENT);
	m_pSplitter->SetSize(4);
	float fRatio = theApp.GetProfileFloat("General", "Splitter.List", 0.3f);
	m_pSplitter->SetRatio(fRatio);
	return TRUE;
}

void CMainFrame::OnFileSave()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	if(pDoc->GetPathName().IsEmpty())
		OnFileSaveAs();
	else
		pDoc->DoSave(pDoc->GetPathName());
}

void CMainFrame::OnUpdateHasFile(CCmdUI* pCmdUI)
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(pDoc && !pDoc->GetPathName().IsEmpty())
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}

void CMainFrame::OnMoveResults()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	char szFolder[1024] = { 0 };
	BROWSEINFO BrowseInfo = { 0 };
	char szDisplayName[MAX_PATH] = { 0 };
	BrowseInfo.hwndOwner = m_hWnd;
	BrowseInfo.pszDisplayName = szDisplayName;
	BrowseInfo.lpszTitle = "Select the folder to move files to";
	BrowseInfo.ulFlags = BIF_EDITBOX | BIF_NEWDIALOGSTYLE;
	LPITEMIDLIST pItem = SHBrowseForFolder(&BrowseInfo);
	if(pItem)
	{
		SHGetPathFromIDList(pItem, szFolder);
		IMalloc* pMalloc;
		if(SUCCEEDED(SHGetMalloc(&pMalloc)))
		{
			pMalloc->Free(pItem);
			pMalloc->Release();
		}
	}
	if(!szFolder[0])
		return;

	pDoc->MoveResultsToFolder(szFolder);
}

void CMainFrame::UpdateStatusBar()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	CString sText;
	sText.Format("Total: %d", pDoc->m_ResourceList.size());
	InsertCommas(sText);
	SetStatusBarText(ID_INDICATOR_TOTAL, sText);

	sText.Format("Current: %d", pDoc->m_nVisibleCount);
	InsertCommas(sText);
	SetStatusBarText(ID_INDICATOR_CURRENT, sText);
}

void CMainFrame::SetPlatform(LPCTSTR szPlatform)
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	EToolsPlatform nPlatform = GetToolsPlatform(szPlatform);
	pDoc->m_nActivePlatform = (nPlatform >= eToolsPlatformCount) ? eToolsPlatform_Source : nPlatform;
	pDoc->UpdateAllViews(NULL, 1);
}

void CMainFrame::OnFileOpen()
{
	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_AssetDatabase, eFileFilter_All);

	CFileDialog FileDlg(TRUE, RESEXT_ASSETDATABASE_SOURCE, NULL, OFN_HIDEREADONLY | OFN_FILEMUSTEXIST | OFN_EXPLORER | OFN_ENABLESIZING, sFilter.c_str(), this);
	switch(FileDlg.DoModal())
	{
	case IDOK:
			theApp.PumpMessages();
			theApp.OpenDocumentFile(FileDlg.GetPathName());
		break;
	}
	UpdateStatusBar();
}

void CMainFrame::OnFilterByFile()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	CFileDialog FileDlg(TRUE, NULL, NULL, OFN_HIDEREADONLY | OFN_FILEMUSTEXIST | OFN_EXPLORER | OFN_ENABLESIZING, "All Files (*.*)|*.*||", this);
	switch(FileDlg.DoModal())
	{
	case IDOK:
			pDoc->FilterByFile(FileDlg.GetPathName());
		break;
	}
	UpdateStatusBar();
}

void CMainFrame::OnClearFilter()
{
	CAssetViewDoc* pDoc = (CAssetViewDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	pDoc->ClearFilter();
	UpdateStatusBar();
}
