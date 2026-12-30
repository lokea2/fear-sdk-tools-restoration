#include "stdafx.h"
#include "GDBEditHtmlView.h"
#include <mshtmhst.h>
#include <mshtml.h>

IMPLEMENT_DYNCREATE(CGDBEditHtmlView, CHtmlView)
BEGIN_MESSAGE_MAP(CGDBEditHtmlView, CHtmlView)
    ON_WM_SIZE()
END_MESSAGE_MAP()

CGDBEditHtmlView::~CGDBEditHtmlView()
{
}

void CGDBEditHtmlView::OnInitialUpdate()
{
    CFormView::OnInitialUpdate();
    static bool bInitialized = false;
    if(!bInitialized)
    {
        Navigate2(L"about:blank");
        bInitialized = true;
    }
}

BOOL CGDBEditHtmlView::PreCreateWindow(CREATESTRUCT& cs)
{
    cs.lpszClass = AfxRegisterWndClass(0, NULL, (HBRUSH)GetStockObject(NULL_BRUSH), NULL);
    cs.style = WS_CHILD | WS_VISIBLE;
    cs.dwExStyle = WS_EX_STATICEDGE;
    return CHtmlView::PreCreateWindow(cs);
}

// CHtmlView makes the browser larger than the view to hide its border, this one does not
void CGDBEditHtmlView::OnSize(UINT nType, int cx, int cy)
{
    CFormView::OnSize(nType, cx, cy);
    if(::IsWindow(m_wndBrowser.m_hWnd))
    {
        RECT rc;
        GetClientRect(&rc);
        m_wndBrowser.SetWindowPos(NULL, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, SWP_NOACTIVATE | SWP_NOZORDER);
    }
}

HRESULT CGDBEditHtmlView::OnGetHostInfo(DOCHOSTUIINFO* pInfo)
{
    pInfo->dwFlags = 0x280004;
    return S_OK;
}

HRESULT CGDBEditHtmlView::OnShowContextMenu(DWORD dwID, LPPOINT ppt, LPUNKNOWN pReserved, LPDISPATCH pDisp)
{
    return S_FALSE;
}

void CGDBEditHtmlView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
    switch(lHint)
    {
    case 1:
        if(!pSender)
            break;
        {
        CRect rcSender;
        pSender->GetWindowRect(&rcSender);
        pSender->GetParent()->ScreenToClient(&rcSender);
        CRect rc;
        GetWindowRect(&rc);
        GetParent()->ScreenToClient(&rc);
        SetWindowPos(NULL, rcSender.left, rc.top, rcSender.Width(), rc.Height(), SWP_NOZORDER);
        }
        break;
    }
}

HRESULT CGDBEditHtmlView::NavigateMemory(HGLOBAL hMem, BOOL bDeleteOnRelease)
{
    if(!hMem)
        return E_INVALIDARG;
    IDispatch* pDisp = NULL;
    HRESULT hr = m_pBrowserApp->get_Document(&pDisp);
    if(FAILED(hr))
        return hr;
    if(!pDisp)
    {
#line 225
        LTASSERT(pDisp, "CGDBEditHtmlView::NavigateMemory");
        return E_NOINTERFACE;
    }
    IStream* pStream = NULL;
    hr = CreateStreamOnHGlobal(hMem, bDeleteOnRelease, &pStream);
    if(FAILED(hr))
    {
        pDisp->Release();
        GlobalFree(hMem);
        return hr;
    }
    IPersistStreamInit* pPersist = NULL;
    hr = pDisp->QueryInterface(IID_IPersistStreamInit, (void**)&pPersist);
    if(FAILED(hr))
    {
        pStream->Release();
        pDisp->Release();
        return hr;
    }
    hr = pPersist->InitNew();
    if(FAILED(hr))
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

HRESULT CGDBEditHtmlView::NavigateHTML(const wchar_t* pszHTML)
{
    HGLOBAL hMem = GlobalAlloc(GPTR, (wcslen(pszHTML)+1)*sizeof(wchar_t));
    HRESULT hr = S_OK;
    if(hMem)
        wcscpy((wchar_t*)hMem, pszHTML);
    else
        hr = E_OUTOFMEMORY;
    if(FAILED(hr))
        return hr;
    return NavigateMemory(hMem, TRUE);
}
