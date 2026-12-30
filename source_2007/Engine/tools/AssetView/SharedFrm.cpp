// SharedFrm.cpp : implementation of the CSharedFrame class
//

#include "stdafx.h"
#include "SharedFrm.h"
#include "MPToolbar.h"
#include "MPMenu.h"
#include <afxpriv.h>

//(MFC, afximpl.h)
void AFXAPI AfxCancelModes(HWND hWndRcvr);

#ifndef WM_UNINITMENUPOPUP
#define WM_UNINITMENUPOPUP	0x0125
#endif

IMPLEMENT_DYNCREATE(CSharedFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CSharedFrame, CFrameWnd)
	ON_WM_CLOSE()
	ON_WM_INITMENUPOPUP()
	ON_MESSAGE(WM_UNINITMENUPOPUP, OnUnInitMenuPopup)
	ON_WM_DRAWITEM()
	ON_WM_MEASUREITEM()
	ON_WM_DESTROY()
	ON_WM_SYSCOMMAND()
END_MESSAGE_MAP()

CSharedFrame::CSharedFrame()
{
	m_bAccelerators = true;
}

CSharedFrame::~CSharedFrame()
{
}

void CSharedFrame::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
	CFrameWnd::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
	g_Menu.OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
}

LRESULT CSharedFrame::OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam)
{
	g_Menu.OnUnInitMenuPopup(wParam, lParam);
	return 0;
}

void CSharedFrame::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	CFrameWnd::OnDrawItem(nIDCtl, lpDrawItemStruct);
	g_Menu.OnDrawItem(nIDCtl, lpDrawItemStruct);
}

void CSharedFrame::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct)
{
	g_Menu.OnMeasureItem(nIDCtl, lpMeasureItemStruct);
	CFrameWnd::OnMeasureItem(nIDCtl, lpMeasureItemStruct);
}

BOOL CSharedFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	if(!CFrameWnd::PreCreateWindow(cs))
		return FALSE;

	cs.style &= ~WS_VISIBLE;
	cs.dwExStyle &= ~(WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE);
	return TRUE;
}

//the start of CFrameWnd::OnClose
void CSharedFrame::OnClose()
{
	if(m_lpfnCloseProc != NULL)
		(*m_lpfnCloseProc)(this);

	CDocument* pDocument = GetActiveDocument();
	if(pDocument != NULL)
	{
		if(!pDocument->CanCloseFrame(this))
			return;

		if(pDocument->m_bAutoDelete)
		{
			//see if there is another frame for the document
			BOOL bOtherFrame = FALSE;
			POSITION pos = pDocument->GetFirstViewPosition();
			while(pos != NULL)
			{
				CView* pView = pDocument->GetNextView(pos);
				if(pView->GetParentFrame() != this)
				{
					bOtherFrame = TRUE;
					break;
				}
			}
			if(!bOtherFrame)
			{
				pDocument->OnCloseDocument();
				AfxPostQuitMessage(0);
				return;
			}

			pDocument->PreCloseFrame(this);
		}
	}

	AfxPostQuitMessage(0);
}

void CSharedFrame::OnDestroy()
{
	SaveWindowPosition();
	CFrameWnd::OnDestroy();
}

void CSharedFrame::OnSysCommand(UINT nID, LPARAM lParam)
{
	//keep the size of the window that is not zoomed
	if(nID == SC_MAXIMIZE)
		SaveWindowPosition();

	CFrameWnd::OnSysCommand(nID, lParam);
}

BOOL CSharedFrame::OnToolbarCheck(UINT nID)
{
	CControlBar* pBar = GetControlBar(nID);
	if(pBar)
	{
		ShowControlBar(pBar, (pBar->GetStyle() & WS_VISIBLE) == 0, FALSE);
		return TRUE;
	}
	return FALSE;
}

void CSharedFrame::RestoreWindowPosition()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	CWinApp* pApp = AfxGetApp();
	if(!pApp)
		return;

	rcWindow.left = pApp->GetProfileInt("General", "Window.Left", rcWindow.left);
	rcWindow.right = pApp->GetProfileInt("General", "Window.Right", rcWindow.right);
	rcWindow.top = pApp->GetProfileInt("General", "Window.Top", rcWindow.top);
	rcWindow.bottom = pApp->GetProfileInt("General", "Window.Bottom", rcWindow.bottom);
	SetWindowPos(NULL, rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(), SWP_NOZORDER);

	if(pApp->GetProfileInt("General", "Zoomed", FALSE))
		pApp->m_nCmdShow = SW_SHOWMAXIMIZED;
}

void CSharedFrame::SaveWindowPosition()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	CWinApp* pApp = AfxGetApp();
	if(!pApp)
		return;

	if(!IsZoomed() && !IsIconic())
	{
		pApp->WriteProfileInt("General", "Window.Left", rcWindow.left);
		pApp->WriteProfileInt("General", "Window.Right", rcWindow.right);
		pApp->WriteProfileInt("General", "Window.Top", rcWindow.top);
		pApp->WriteProfileInt("General", "Window.Bottom", rcWindow.bottom);
	}

	if(!IsIconic())
		pApp->WriteProfileInt("General", "Zoomed", IsZoomed() == TRUE);
}

//CFrameWnd::PreTranslateMessage, but the accelerators can be switched off
BOOL CSharedFrame::PreTranslateMessage(MSG* pMsg)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	if(pMsg->message == WM_LBUTTONDOWN || pMsg->message == WM_NCLBUTTONDOWN)
		AfxCancelModes(pMsg->hwnd);

	if(CWnd::PreTranslateMessage(pMsg))
		return TRUE;

	if(m_bAccelerators && pMsg->message >= WM_KEYFIRST && pMsg->message <= 0x0108)	//WM_KEYLAST of the older platform SDK
	{
		HACCEL hAccel = GetDefaultAccelerator();
		return hAccel != NULL && ::TranslateAccelerator(m_hWnd, hAccel, pMsg);
	}
	return FALSE;
}

//CWnd::RepositionBars, but the frame gets the room that is left over first
void CSharedFrame::RepositionBars(UINT nIDFirst, UINT nIDLast, UINT nIDLeftOver, UINT nFlags, LPRECT lpRectParam, LPCRECT lpRectClient, BOOL bStretch)
{
#line 316
	ASSERT(nFlags == 0 || (nFlags & ~reposNoPosLeftOver) == reposQuery || (nFlags & ~reposNoPosLeftOver) == reposExtra);

	AFX_SIZEPARENTPARAMS layout;
	HWND hWndLeftOver = NULL;

	layout.bStretch = bStretch;
	layout.sizeTotal.cx = layout.sizeTotal.cy = 0;
	if(lpRectClient != NULL)
		layout.rect = *lpRectClient;
	else
		GetClientRect(&layout.rect);

	if((nFlags & ~reposNoPosLeftOver) != reposQuery)
		layout.hDWP = ::BeginDeferWindowPos(8);
	else
		layout.hDWP = NULL;

	for(HWND hWndChild = ::GetTopWindow(m_hWnd); hWndChild != NULL; hWndChild = ::GetNextWindow(hWndChild, GW_HWNDNEXT))
	{
		UINT nIDC = (UINT)(WORD)::GetDlgCtrlID(hWndChild);
		CWnd* pWnd = CWnd::FromHandlePermanent(hWndChild);
		if(nIDC == nIDLeftOver)
			hWndLeftOver = hWndChild;
		else if(nIDC >= nIDFirst && nIDC <= nIDLast && pWnd != NULL)
			::SendMessage(hWndChild, WM_SIZEPARENT, 0, (LPARAM)&layout);
	}

	if((nFlags & ~reposNoPosLeftOver) == reposQuery)
	{
#line 352
		ASSERT(lpRectParam != NULL);
		if(bStretch)
			::CopyRect(lpRectParam, &layout.rect);
		else
		{
			lpRectParam->left = lpRectParam->top = 0;
			lpRectParam->right = layout.sizeTotal.cx;
			lpRectParam->bottom = layout.sizeTotal.cy;
		}
		return;
	}

	if(nIDLeftOver != 0 && hWndLeftOver != NULL)
	{
		CWnd* pLeftOver = CWnd::FromHandle(hWndLeftOver);
		if((nFlags & ~reposNoPosLeftOver) == reposExtra)
		{
#line 371
			ASSERT(lpRectParam != NULL);
			layout.rect.left += lpRectParam->left;
			layout.rect.top += lpRectParam->top;
			layout.rect.right -= lpRectParam->right;
			layout.rect.bottom -= lpRectParam->bottom;
		}

		OnLayoutLeftOver(&layout.rect);

		if((nFlags & reposNoPosLeftOver) != reposNoPosLeftOver)
			pLeftOver->CalcWindowRect(&layout.rect);
	}

	if(layout.hDWP != NULL)
		::EndDeferWindowPos(layout.hDWP);
}

int CSharedFrame::CreateToolbar(CMPToolbar* pToolBar, CImageList* pImages, LPCTSTR szName, UINT nID, WORD nToolBar, WORD nBitmap, COLORREF crMask)
{
	if(!pToolBar->CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 1, 0, 1), nID)
		|| !pToolBar->LoadToolBar(nToolBar))
		return -1;

	pToolBar->SetWindowText(szName);

	HBITMAP hBitmap = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(nBitmap), IMAGE_BITMAP, 0, 0, 0);
	CBitmap Bitmap;
	Bitmap.Attach(hBitmap);
	pImages->Create(16, 16, ILC_COLOR24 | ILC_MASK, 1, 0);
	pImages->Add(&Bitmap, crMask);
	Bitmap.Detach();
	DeleteObject(hBitmap);

	pToolBar->GetToolBarCtrl().SetImageList(pImages);
	pToolBar->BuildImages(0);
	g_Menu.AddToolBar(pToolBar);
	return 1;
}

void CSharedFrame::OnUpdateToolbarCheck(CCmdUI* pCmdUI)
{
	CControlBar* pBar = GetControlBar(pCmdUI->m_nID);
	if(pBar)
	{
		pCmdUI->SetCheck((pBar->GetStyle() & WS_VISIBLE) != 0);
		return;
	}
	pCmdUI->ContinueRouting();
}

void CSharedFrame::SetStatusBarText(UINT nID, LPCTSTR szText)
{
	if(!szText)
	{
#line 472
		LTASSERT(szText, "CSharedFrame::SetStatusBarText");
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

//CFrameWnd::RecalcLayout with the own RepositionBars
void CSharedFrame::RecalcLayout(BOOL bNotify)
{
	if(m_bInRecalcLayout)
		return;

	m_bInRecalcLayout = TRUE;
	m_nIdleFlags &= ~(idleLayout | idleNotify);

	if(GetStyle() & FWS_SNAPTOBARS)
	{
		CRect rect(0, 0, 32767, 32767);
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposQuery, &rect, &rect, FALSE);
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder, &rect, TRUE);
		CalcWindowRect(&rect);
		SetWindowPos(NULL, 0, 0, rect.Width(), rect.Height(), SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOZORDER);
	}
	else
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder, NULL, TRUE);

	m_bInRecalcLayout = FALSE;
}
