#ifndef __PROGRESSMODALDLG_H__
#define __PROGRESSMODALDLG_H__

class CProgressModalDlg;
class CProgressEvents
{
public:
    CProgressEvents(CProgressModalDlg* pProgress) : m_pProgress(pProgress), m_bCancel(false) {}
    void SetStatus(LPCTSTR pszStatus);
    void SetTitle(LPCTSTR pszTitle);
    void SetRange(int nMin, int nMax);
    void SetPosition(int nPos);
    CProgressModalDlg* m_pProgress;
    bool m_bCancel;
};

class CProgressModalDlg : public CDialog
{
    DECLARE_DYNAMIC(CProgressModalDlg)
    DECLARE_MESSAGE_MAP()
public:
    typedef HRESULT (*TThreadFn)(CProgressEvents*, void*);
    typedef HRESULT (*TCancelFn)(bool, void*);
    CProgressModalDlg(TThreadFn pCallback, TCancelFn pCancel, void* pUser, CWnd* pParent = NULL);
    virtual ~CProgressModalDlg();
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual void OnCancel();
    afx_msg LRESULT OnProgressDone(WPARAM wParam, LPARAM lParam);
    afx_msg void OnWindowPosChanging(WINDOWPOS* pPos);
    static UINT ThreadProc(void* pParam);

    // Reconstructed member names.
    CWinThread* m_pThread;
    CProgressEvents m_Context;
    TThreadFn m_pCallback;
    TCancelFn m_pCancel;
    void* m_pUser;
    HRESULT m_hResult;
    CProgressCtrl m_Progress;
    CStatic m_Status;
    bool m_bComCtl6;
};

inline void CProgressEvents::SetStatus(LPCTSTR pszStatus)
{
#line 94
    LTASSERT(m_pProgress, "CProgressEvents::SetStatus");
    if(m_pProgress && ::IsWindow(m_pProgress->m_Status.GetSafeHwnd()))
        m_pProgress->m_Status.SetWindowText(pszStatus ? pszStatus : _T(""));
}
inline void CProgressEvents::SetTitle(LPCTSTR pszTitle)
{
#line 107
    LTASSERT(m_pProgress, "CProgressEvents::SetTitle");
    if(m_pProgress && ::IsWindow(m_pProgress->GetSafeHwnd()))
        m_pProgress->SetWindowText(pszTitle ? pszTitle : _T(""));
}
inline void CProgressEvents::SetRange(int nMin, int nMax)
{
    if(m_pProgress && ::IsWindow(m_pProgress->m_Progress.GetSafeHwnd()))
        m_pProgress->m_Progress.SetRange32(nMin,nMax);
}
inline void CProgressEvents::SetPosition(int nPos)
{
#line 131
    LTASSERT(m_pProgress, "CProgressEvents::SetPosition");
    if(m_pProgress && ::IsWindow(m_pProgress->m_Progress.GetSafeHwnd()))
        m_pProgress->m_Progress.SetPos(nPos);
}
#endif
