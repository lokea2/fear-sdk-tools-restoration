#include "stdafx.h"
#include "resource.h"
#include "ProgressModalDlg.h"

DWORD GetDllVersion(LPCTSTR pszDll);
#define WM_PROGRESS_DONE (WM_APP + 25)

IMPLEMENT_DYNAMIC(CProgressModalDlg, CDialog)
BEGIN_MESSAGE_MAP(CProgressModalDlg, CDialog)
    ON_MESSAGE(WM_PROGRESS_DONE, OnProgressDone)
    ON_WM_WINDOWPOSCHANGING()
END_MESSAGE_MAP()
CProgressModalDlg::CProgressModalDlg(TThreadFn pCallback,TCancelFn pCancel,void* pUser,CWnd* pParent)
    : CDialog(IDD_PROGRESS,pParent), m_Context(this),m_pCallback(pCallback),m_pCancel(pCancel),m_pUser(pUser)
{
#line 30
    LTASSERT(m_pCallback, "CProgressModalDlg::CProgressModalDlg");
    m_pThread = NULL;
    m_hResult = S_OK;
    m_bComCtl6 = GetDllVersion(L"comctl32.dll") >= MAKELONG(0,6);
}
CProgressModalDlg::~CProgressModalDlg()
{
    if(m_pThread)
    {
        WaitForSingleObject(m_pThread->m_hThread,INFINITE);
        m_pThread->m_bAutoDelete = TRUE;
        m_pThread->Delete();
        m_pThread = NULL;
    }
}
void CProgressModalDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1070,m_Progress);
    DDX_Control(pDX,1071,m_Status);
}
UINT CProgressModalDlg::ThreadProc(void* pParam)
{
    CProgressModalDlg* pDialog = (CProgressModalDlg*)pParam;
    if(!pDialog)
        return E_INVALIDARG;
    HRESULT hResult = S_OK;
    if(pDialog->m_pCallback)
        hResult = pDialog->m_pCallback(&pDialog->m_Context,pDialog->m_pUser);
    ::PostMessage(pDialog->GetSafeHwnd(),WM_PROGRESS_DONE,hResult,0);
    return hResult;
}
BOOL CProgressModalDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_Status.SetWindowText(L"Initializing...");
    m_Progress.SetRange(0,100);
    m_Progress.SetPos(0);
    m_pThread = AfxBeginThread(ThreadProc,this,THREAD_PRIORITY_NORMAL,0,CREATE_SUSPENDED);
    m_pThread->m_bAutoDelete = FALSE;
    m_pThread->ResumeThread();
    return TRUE;
}
void CProgressModalDlg::OnCancel()
{
    m_Context.m_bCancel = true;
    if(m_pCancel)
        m_pCancel(TRUE,m_pUser);
}
LRESULT CProgressModalDlg::OnProgressDone(WPARAM wParam,LPARAM lParam)
{
    m_hResult = (HRESULT)wParam;
    if(m_Context.m_bCancel)
    {
        EndDialog(IDCANCEL);
        m_hResult = E_ABORT;
    }
    else if(FAILED(m_hResult))
        EndDialog(IDABORT);
    else
        EndDialog(IDOK);
    return 0;
}

void CProgressModalDlg::OnWindowPosChanging(WINDOWPOS* pPos)
{
    Default();
}
