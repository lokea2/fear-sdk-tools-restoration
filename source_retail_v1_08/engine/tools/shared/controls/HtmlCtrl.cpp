// HtmlCtrl.cpp: a web browser that can be used as a control in dialogs and other windows
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "htmlctrl.h"

IMPLEMENT_DYNAMIC(CHtmlCtrl, CHtmlView)

BEGIN_MESSAGE_MAP(CHtmlCtrl, CHtmlView)
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_WM_MOUSEACTIVATE()
	ON_WM_LBUTTONDBLCLK()
END_MESSAGE_MAP()

CHtmlCtrl::CHtmlCtrl() :
	m_dwHostFlags(DOCHOSTUIFLAG_NO3DBORDER | DOCHOSTUIFLAG_NO3DOUTERBORDER)
{
	m_bContextMenu = true;
}

//replaces a static control in the parent by the browser
BOOL CHtmlCtrl::CreateFromStatic(UINT nID, CWnd* pParent)
{
	CStatic wndStatic;
	if (!wndStatic.SubclassDlgItem(nID, pParent))
		return FALSE;

	// Get static control rect, convert to parent's client coords.
	CRect rc;
	wndStatic.GetWindowRect(&rc);
	pParent->ScreenToClient(&rc);

	DWORD dwStyle	= wndStatic.GetStyle() & 0xFFFF0000;
	DWORD dwExStyle	= wndStatic.GetExStyle();
	wndStatic.DestroyWindow();

	// create HTML control (CHtmlView)
	if (!Create(NULL, NULL, dwStyle, rc, pParent, nID, NULL))
		return FALSE;

	ModifyStyleEx(0, dwExStyle, SWP_FRAMECHANGED);

	// The document is needed for pages in memory
	Navigate2(_T("about:blank"));

	return TRUE;
}

// Avoid the CView handling, it uses the document and the frame
void CHtmlCtrl::OnDestroy()
{
	CWnd::OnDestroy();
}

int CHtmlCtrl::OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT nMsg)
{
	return CWnd::OnMouseActivate(pDesktopWnd, nHitTest, nMsg);
}

void CHtmlCtrl::OnInitialUpdate()
{
	CHtmlView::OnInitialUpdate();
	Navigate2(_T("about:blank"));
}

HRESULT CHtmlCtrl::OnGetHostInfo(DOCHOSTUIINFO* pInfo)
{
	pInfo->dwFlags = m_dwHostFlags;
	return S_OK;
}

HRESULT CHtmlCtrl::OnShowContextMenu(DWORD dwID, LPPOINT ppt, LPUNKNOWN pcmdtReserved, LPDISPATCH pdispReserved)
{
	// S_OK means that we have shown one ourselves
	return m_bContextMenu ? S_FALSE : S_OK;
}

//copies a page into global memory
HGLOBAL CHtmlCtrl::CopyToGlobal(const char* pszHTML)
{
	HGLOBAL hMem = GlobalAlloc(GPTR, (strlen(pszHTML) + 1) * sizeof(char));
	if (!hMem)
		return NULL;

	strcpy((char*)hMem, pszHTML);
	return hMem;
}

HGLOBAL CHtmlCtrl::CopyToGlobal(const wchar_t* pszHTML)
{
	HGLOBAL hMem = GlobalAlloc(GPTR, (wcslen(pszHTML) + 1) * sizeof(wchar_t));
	if (!hMem)
		return NULL;

	wcscpy((wchar_t*)hMem, pszHTML);
	return hMem;
}

void CHtmlCtrl::OnSize(UINT nType, int cx, int cy)
{
	CFormView::OnSize(nType, cx, cy);

	if (::IsWindow(m_wndBrowser.m_hWnd))
	{
		RECT rc;
		GetClientRect(&rc);
		m_wndBrowser.SetWindowPos(NULL, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, SWP_NOACTIVATE | SWP_NOZORDER);
	}
}

void CHtmlCtrl::OnLButtonDblClk(UINT nFlags, CPoint point)
{
}










































































//shows a page that is in memory
HRESULT CHtmlCtrl::NavigateMemory(HGLOBAL hMem, BOOL bDeleteOnRelease)
{
	if (!hMem)
		return E_INVALIDARG;

	IDispatch* pDisp = NULL;
	HRESULT hr = m_pBrowserApp->get_Document(&pDisp);
	if (FAILED(hr))
		return hr;

	if (!pDisp)
	{
		LTASSERT(pDisp, __FUNCTION__);
		return E_NOINTERFACE;
	}

	IStream* pStream = NULL;
	hr = CreateStreamOnHGlobal(hMem, bDeleteOnRelease, &pStream);
	if (FAILED(hr))
	{
		pDisp->Release();
		GlobalFree(hMem);
		return hr;
	}

	IPersistStreamInit* pPersist = NULL;
	hr = pDisp->QueryInterface(IID_IPersistStreamInit, (void**)&pPersist);
	if (FAILED(hr))
	{
		pStream->Release();
		pDisp->Release();
		return hr;
	}

	hr = pPersist->InitNew();
	if (FAILED(hr))
	{
		pPersist->Release();
		pStream->Release();
		pDisp->Release();
		return hr;
	}

	hr = pPersist->Load(pStream);

	pPersist->Release();
	pStream->Release();
	pDisp->Release();
	return hr;
}

HRESULT CHtmlCtrl::NavigateHTML(const char* pszHTML)
{
	HGLOBAL hMem = CopyToGlobal(pszHTML);
	if (!hMem)
		return E_OUTOFMEMORY;

	return NavigateMemory(hMem, TRUE);
}

HRESULT CHtmlCtrl::NavigateHTML(const wchar_t* pszHTML)
{
	HGLOBAL hMem = CopyToGlobal(pszHTML);
	if (!hMem)
		return E_OUTOFMEMORY;

	return NavigateMemory(hMem, TRUE);
}

CHtmlCtrl::~CHtmlCtrl()
{
}
