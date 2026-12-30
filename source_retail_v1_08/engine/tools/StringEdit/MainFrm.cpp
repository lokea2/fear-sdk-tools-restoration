#include "stdafx.h"
#include "resource.h"
#include "MainFrm.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "StringEditTransfer.h"
#include "DatabaseSettingsSheet.h"
#include "DatabaseSettingsVoice.h"
#include "MPMenu.h"
#include "MFCUtil.h"
#include "sys/win/mpstrconv.h"
#include "FileFilter.h"
#include "resourceextensions.h"

#ifndef WM_UNINITMENUPOPUP
#define WM_UNINITMENUPOPUP	0x0125
#endif


IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ON_COMMAND(ID_DATABASE_SAVE, OnFileSave)
	ON_UPDATE_COMMAND_UI(ID_DATABASE_SAVE, OnUpdateFileSave)
	ON_COMMAND(ID_DATABASE_SAVE_AS, OnFileSaveAs)
	ON_UPDATE_COMMAND_UI(ID_DATABASE_SAVE_AS, OnUpdateDocument)
	ON_COMMAND(ID_FILE_COMPILE, OnFileCompile)
	ON_UPDATE_COMMAND_UI(ID_FILE_COMPILE, OnUpdateLanguages)
	ON_COMMAND(ID_FILE_IMPORT, OnFileImport)
	ON_UPDATE_COMMAND_UI(ID_FILE_IMPORT, OnUpdateFileImport)
	ON_COMMAND(ID_FILE_EXPORT, OnFileExport)
	ON_UPDATE_COMMAND_UI(ID_FILE_EXPORT, OnUpdateDocument)
	ON_COMMAND(ID_FILE_DIFFERENCE, OnFileDifference)
	ON_UPDATE_COMMAND_UI(ID_FILE_DIFFERENCE, OnUpdateDocument)
	ON_COMMAND(ID_FILE_SAVE_DEPENDENCIES, OnFileSaveDependencies)
	ON_UPDATE_COMMAND_UI(ID_FILE_SAVE_DEPENDENCIES, OnUpdateLanguages)
	ON_COMMAND(ID_DATABASE_SETTINGS, OnDatabaseSettings)
	ON_UPDATE_COMMAND_UI(ID_DATABASE_SETTINGS, OnUpdateLanguages)
	ON_COMMAND_EX(ID_VIEW_FILTER_TOOLBAR, OnToolbarCheck)
	ON_UPDATE_COMMAND_UI(ID_VIEW_FILTER_TOOLBAR, OnUpdateToolbarCheck)
	ON_COMMAND_EX(ID_VIEW_SOUND_TOOLBAR, OnToolbarCheck)
	ON_UPDATE_COMMAND_UI(ID_VIEW_SOUND_TOOLBAR, OnUpdateToolbarCheck)
	ON_WM_CREATE()
	ON_WM_INITMENUPOPUP()
	ON_MESSAGE(WM_UNINITMENUPOPUP, OnUnInitMenuPopup)
	ON_WM_DRAWITEM()
	ON_WM_MEASUREITEM()
	ON_WM_MOVE()
	ON_WM_CLOSE()
END_MESSAGE_MAP()

static UINT indicators[] =
{
	ID_SEPARATOR,
	180,
	ID_INDICATOR_CAPS,
	ID_INDICATOR_NUM,
	ID_INDICATOR_SCRL,
};

CMainFrame::CMainFrame()
{
}

CMainFrame::~CMainFrame()
{
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if(CFrameWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	const DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC;

	if(!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, dwStyle) || !m_wndToolBar.LoadToolBar(128))
		return -1;
	m_wndToolBar.SetWindowText(L"Standard");

	if(!m_wndSoundToolbar.CreateEx(this, TBSTYLE_FLAT, dwStyle, CRect(0, 1, 0, 1), ID_VIEW_SOUND_TOOLBAR) || !m_wndSoundToolbar.LoadToolBar(154))
		return -1;
	m_wndSoundToolbar.CreateControls();
	m_wndSoundToolbar.SetWindowText(L"Sound");

	if(!m_wndFilterToolbar.CreateEx(this, TBSTYLE_FLAT, dwStyle, CRect(0, 1, 0, 1), ID_VIEW_FILTER_TOOLBAR) || !m_wndFilterToolbar.LoadToolBar(157))
		return -1;
	m_wndFilterToolbar.CreateControls();
	m_wndFilterToolbar.SetWindowText(L"Filter");

	if(!m_wndStatusBar.Create(this) || !m_wndStatusBar.SetIndicators(indicators, sizeof(indicators) / sizeof(UINT)))
		return -1;

	EnableDocking(CBRS_ALIGN_ANY);

	HBITMAP hStandardBitmap = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(130), IMAGE_BITMAP, 0, 0, 0);
	CBitmap StandardBitmap;
	StandardBitmap.Attach(hStandardBitmap);
	m_StandardImages.Create(16, 16, ILC_COLOR24 | ILC_MASK, 12, 0);
	m_StandardImages.Add(&StandardBitmap, RGB(255, 0, 255));
	m_wndToolBar.GetToolBarCtrl().SetImageList(&m_StandardImages);
	m_wndToolBar.BuildImages(0);
	m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
	DockControlBar(&m_wndToolBar);
	g_Menu.AddToolBar(&m_wndToolBar);

	HBITMAP hSoundBitmap = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(156), IMAGE_BITMAP, 0, 0, 0);
	CBitmap SoundBitmap;
	SoundBitmap.Attach(hSoundBitmap);
	m_SoundImages.Create(16, 16, ILC_COLOR24 | ILC_MASK, 1, 0);
	m_SoundImages.Add(&SoundBitmap, RGB(255, 0, 255));
	m_wndSoundToolbar.GetToolBarCtrl().SetImageList(&m_SoundImages);
	m_wndSoundToolbar.BuildImages(0);
	m_wndSoundToolbar.EnableDocking(CBRS_ALIGN_TOP | CBRS_ALIGN_BOTTOM);
	DockControlBarLeftOf(&m_wndSoundToolbar, &m_wndToolBar);
	g_Menu.AddToolBar(&m_wndSoundToolbar);

	HBITMAP hFilterBitmap = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(159), IMAGE_BITMAP, 0, 0, 0);
	CBitmap FilterBitmap;
	FilterBitmap.Attach(hFilterBitmap);
	m_FilterImages.Create(16, 16, ILC_COLOR24 | ILC_MASK, 1, 0);
	m_FilterImages.Add(&FilterBitmap, RGB(255, 0, 255));
	m_wndFilterToolbar.GetToolBarCtrl().SetImageList(&m_FilterImages);
	m_wndFilterToolbar.BuildImages(0);
	m_wndFilterToolbar.EnableDocking(CBRS_ALIGN_TOP | CBRS_ALIGN_BOTTOM);
	DockControlBarLeftOf(&m_wndFilterToolbar, &m_wndSoundToolbar);
	g_Menu.AddToolBar(&m_wndFilterToolbar);

	ModifyStyle(WS_CLIPCHILDREN, 0, SWP_FRAMECHANGED);

	RestoreWindowPosition();
	LoadBarState(L"ControlBars\\MainBarState");
	return 0;
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	if(!CFrameWnd::PreCreateWindow(cs))
		return FALSE;

	cs.style &= ~(WS_VISIBLE | FWS_ADDTOTITLE);
	cs.dwExStyle &= ~(WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE);
	return TRUE;
}

void CMainFrame::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
	CFrameWnd::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
	g_Menu.OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
}

LRESULT CMainFrame::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
	g_Menu.OnUnInitMenuPopup(wParam, lParam);
	return 0;
}

void CMainFrame::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	CFrameWnd::OnDrawItem(nIDCtl, lpDrawItemStruct);
	g_Menu.OnDrawItem(nIDCtl, lpDrawItemStruct);
}

void CMainFrame::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct)
{
	g_Menu.OnMeasureItem(nIDCtl, lpMeasureItemStruct);
	CFrameWnd::OnMeasureItem(nIDCtl, lpMeasureItemStruct);
}

void CMainFrame::OnFileOpen()
{
	std::wstring sFilter;
	CStringEditImportMgr::GetFilter(sFilter);

	CFileDialog FileDialog(TRUE, RESEXT_UNICODE(RESEXT_STRINGEDIT_SOURCE), NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, sFilter.c_str(), this);
	switch(FileDialog.DoModal())
	{
	case IDOK:
		{
			theApp.PumpMessages();
			theApp.OpenDocumentFile(FileDialog.GetPathName());
		}
		break;
	}
}

void CMainFrame::OnFileSave()
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	pDoc->m_bSaveAll = false;
	pDoc->SaveAll();
}

void CMainFrame::OnUpdateFileSave(CCmdUI* pCmdUI)
{
	if(theApp.m_bReadOnly)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	CDocument* pDoc = GetActiveDocument();
	if(pDoc && pDoc->IsModified())
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}

void CMainFrame::OnFileSaveAs()
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	std::wstring sFilter;
	CStringEditExportMgr::GetFilter(sFilter);

	CFileDialog FileDialog(FALSE, RESEXT_UNICODE(RESEXT_GAMEDATABASE_SOURCE), NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, sFilter.c_str(), this);
	switch(FileDialog.DoModal())
	{
	case IDOK:
		{
			theApp.PumpMessages();
			pDoc->m_bSaveAll = true;
			if(pDoc->DoSave(FileDialog.GetPathName(), TRUE))
				theApp.AddToRecentFileList(FileDialog.GetPathName());
		}
		break;
	}
}

void CMainFrame::OnUpdateFileImport(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(TRUE);
}

void CMainFrame::OnFileExport()
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	std::wstring sFilter;
	CStringEditExportMgr::GetFilter(sFilter);

	CFileDialog FileDialog(FALSE, RESEXT_UNICODE(RESEXT_GAMEDATABASE_SOURCE), NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, sFilter.c_str(), this);
	switch(FileDialog.DoModal())
	{
	case IDOK:
		{
			theApp.PumpMessages();
			pDoc->m_bSaveAll = true;
			pDoc->OnExportDocument(FileDialog.GetPathName());
		}
		break;
	}
}

void CMainFrame::OnFileDifference()
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	std::wstring sFilter;
	CStringEditImportMgr::GetFilter(sFilter);

	CFileDialog FileDialog(TRUE, RESEXT_UNICODE(RESEXT_STRINGEDIT_SOURCE), NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, sFilter.c_str(), this);
	FileDialog.GetOFN().lpstrTitle = L"Difference";
	switch(FileDialog.DoModal())
	{
	case IDOK:
		{
			theApp.PumpMessages();
			pDoc->OnDifferenceDocument(FileDialog.GetPathName());
		}
		break;
	}
}

void CMainFrame::OnUpdateDocument(CCmdUI* pCmdUI)
{
	if(!GetActiveDocument())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CMainFrame::OnFileSaveDependencies()
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	std::wstring sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_StringEditDependency, eFileFilter_All);

	CFileDialog FileDialog(FALSE, RESEXT_UNICODE(RESEXT_STRINGEDIT_DEPENDENCY_COMPRESSED), NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, sFilter.c_str(), this);
	switch(FileDialog.DoModal())
	{
	case IDOK:
		pDoc->SaveDependencies(FileDialog.GetPathName());
		break;
	}
}

void CMainFrame::OnDatabaseSettings()
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	CDatabaseSettingsSheet Sheet(L"Database Settings");
	CDatabaseSettingsVoice VoicePage(pDoc);
	Sheet.AddPage(&VoicePage);
	Sheet.DoModal();
}

BOOL CMainFrame::OnToolbarCheck(UINT nID)
{
	CControlBar* pBar = GetControlBar(nID);
	if(pBar)
	{
		ShowControlBar(pBar, (pBar->GetStyle() & WS_VISIBLE) == 0, FALSE);
		return TRUE;
	}

	return FALSE;
}

void CMainFrame::OnFileCompile()
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	std::wstring sCompilePath;
	pDoc->m_Settings.ReadString(L"General", L"CompilePath", sCompilePath);

	std::wstring sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_StringEditPackLocation, eFileFilter_All);

	CFileDialog FileDialog(FALSE, RESEXT_UNICODE(RESEXT_GAMEDATABASE_PACKED), sCompilePath.c_str(), OFN_ENABLESIZING | OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, sFilter.c_str(), this);
	FileDialog.GetOFN().lpstrTitle = L"Compile As";
	switch(FileDialog.DoModal())
	{
	case IDOK:
		{
			HANDLE hFile = CreateFile(FileDialog.GetPathName(), GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
			if(hFile != INVALID_HANDLE_VALUE)
				CloseHandle(hFile);

			pDoc->m_Settings.WriteString(L"General", L"CompilePath", MPT2CW(FileDialog.GetPathName()));
			pDoc->SaveSettings();

			theApp.PumpMessages();
			pDoc->OnCompileDocument(FileDialog.GetPathName());
		}
		break;
	}
}

void CMainFrame::OnFileImport()
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
		return;

	if(theApp.m_bReadOnly)
	{
		if(CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONWARNING, 189, 190) == IDYES)
		{
			theApp.PumpMessages();
			theApp.OpenDocumentFile(pDoc->GetPathName());
		}
		return;
	}

	std::wstring sFilter;
	CStringEditImportMgr::GetFilter(sFilter);

	CFileDialog FileDialog(TRUE, RESEXT_UNICODE(RESEXT_STRINGEDIT_SOURCE), NULL, OFN_ENABLESIZING | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, sFilter.c_str(), this);
	switch(FileDialog.DoModal())
	{
	case IDOK:
		{
			theApp.PumpMessages();
			pDoc->OnImportDocument(FileDialog.GetPathName());
		}
		break;
	}
}

void CMainFrame::OnMove(int x, int y)
{
	CFrameWnd::OnMove(x, y);
}

bool CMainFrame::DockControlBarLeftOf(CControlBar* pBar, CControlBar* pLeftOf)
{
	RecalcLayout();

	CRect rcBar;
	pLeftOf->GetWindowRect(&rcBar);
	rcBar.OffsetRect(1, 0);

	DWORD dwStyle = pLeftOf->GetBarStyle();
	UINT nDockBarID = 0;
	if(dwStyle & CBRS_ALIGN_TOP)
		nDockBarID = AFX_IDW_DOCKBAR_TOP;
	else if(dwStyle & CBRS_ALIGN_BOTTOM)
		nDockBarID = AFX_IDW_DOCKBAR_BOTTOM;
	else if(dwStyle & CBRS_ALIGN_LEFT)
		nDockBarID = AFX_IDW_DOCKBAR_LEFT;
	else if(dwStyle & CBRS_ALIGN_RIGHT)
		nDockBarID = AFX_IDW_DOCKBAR_RIGHT;

	DockControlBar(pBar, nDockBarID, &rcBar);
	return true;
}

void CMainFrame::OnUpdateToolbarCheck(CCmdUI* pCmdUI)
{
	CControlBar* pBar = GetControlBar(pCmdUI->m_nID);
	if(pBar)
	{
		pCmdUI->SetCheck((pBar->GetStyle() & WS_VISIBLE) != 0);
		return;
	}

	pCmdUI->ContinueRouting();
}

void CMainFrame::SaveWindowPosition()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	if(!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(L"General", L"Window.Left", rcWindow.left);
		theApp.WriteProfileInt(L"General", L"Window.Right", rcWindow.right);
		theApp.WriteProfileInt(L"General", L"Window.Top", rcWindow.top);
		theApp.WriteProfileInt(L"General", L"Window.Bottom", rcWindow.bottom);
	}

	if(!IsIconic())
		theApp.WriteProfileInt(L"General", L"Zoomed", IsZoomed() == TRUE);
}

void CMainFrame::RestoreWindowPosition()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	rcWindow.left = theApp.GetProfileInt(L"General", L"Window.Left", rcWindow.left);
	rcWindow.right = theApp.GetProfileInt(L"General", L"Window.Right", rcWindow.right);
	rcWindow.top = theApp.GetProfileInt(L"General", L"Window.Top", rcWindow.top);
	rcWindow.bottom = theApp.GetProfileInt(L"General", L"Window.Bottom", rcWindow.bottom);
	SetWindowPos(NULL, rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(), SWP_NOZORDER);

	if(!theApp.m_bSilent)
	{
		if(theApp.GetProfileInt(L"General", L"Zoomed", FALSE))
			AfxGetApp()->m_nCmdShow = SW_SHOWMAXIMIZED;
		else
			AfxGetApp()->m_nCmdShow = SW_SHOW;
	}
}

void CMainFrame::OnClose()
{
	SaveBarState(L"ControlBars\\MainBarState");
	SaveWindowPosition();
	CFrameWnd::OnClose();
}

void CMainFrame::SetStatusBarText(UINT nID, const wchar_t* szText)
{
	if(!szText)
	{
#line 694
		LTASSERT(szText, "CMainFrame::SetStatusBarText");
		return;
	}

	m_wndStatusBar.SetPaneText(m_wndStatusBar.CommandToIndex(nID), szText);

	CFont* pFont = m_wndStatusBar.GetFont();
	CDC* pDC = m_wndStatusBar.GetDC();

	CDC MemoryDC;
	MemoryDC.CreateCompatibleDC(pDC);
	m_wndStatusBar.ReleaseDC(pDC);

	CFont* pOldFont = MemoryDC.SelectObject(pFont);
	CSize Size;
	{
		CString sText(szText);
		Size = MemoryDC.GetTextExtent(sText);
	}
	MemoryDC.SelectObject(pOldFont);
	MemoryDC.DeleteDC();

	m_wndStatusBar.SetPaneInfo(m_wndStatusBar.CommandToIndex(nID), nID, SBPS_NORMAL, Size.cx);
}

void CMainFrame::OnUpdateLanguages(CCmdUI* pCmdUI)
{
	CStringEditDoc* pDoc = (CStringEditDoc*)GetActiveDocument();
	if(!pDoc)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	if(pDoc->m_Languages.empty())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}
