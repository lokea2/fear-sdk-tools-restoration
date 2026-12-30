#ifndef __GDBEDITHTMLVIEW_H__
#define __GDBEDITHTMLVIEW_H__
#include <afxhtml.h>

// Member names reconstructed.
class CMainFrame;
class CGDBEditHtmlView : public CHtmlView
{
    friend class CMainFrame;
    DECLARE_DYNCREATE(CGDBEditHtmlView)
    DECLARE_MESSAGE_MAP()
public:
    virtual ~CGDBEditHtmlView();
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
    virtual void OnInitialUpdate();
    virtual void OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);
    virtual HRESULT OnGetHostInfo(DOCHOSTUIINFO* pInfo);
    virtual HRESULT OnShowContextMenu(DWORD dwID, LPPOINT ppt, LPUNKNOWN pReserved, LPDISPATCH pDisp);
    HRESULT NavigateMemory(HGLOBAL hMem, BOOL bDeleteOnRelease);
    HRESULT NavigateHTML(const wchar_t* pszHTML);
protected:
    afx_msg void OnSize(UINT nType, int cx, int cy);
};
#endif
