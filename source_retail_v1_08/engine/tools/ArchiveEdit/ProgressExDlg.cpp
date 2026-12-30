#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ProgressExDlg.h"

IMPLEMENT_DYNAMIC(CProgressExDlg, CDialog)

BEGIN_MESSAGE_MAP(CProgressExDlg, CDialog)
	ON_MESSAGE(WM_PROGRESS_DONE, OnProgressDone)
	ON_WM_WINDOWPOSCHANGING()
END_MESSAGE_MAP()

CProgressExDlg::CProgressExDlg(TThreadFn pfnThread, TCancelFn pfnCancel, void* pUser, CWnd* pParent)
	: CDialog(IDD, pParent), m_Context(this), m_pCallback(pfnThread), m_pfnCancel(pfnCancel), m_pThreadUser(pUser), m_pCancelUser(pUser)
{
	m_pThread = NULL;
	m_hResult = S_OK;
}

CProgressExDlg::~CProgressExDlg()
{
	if(m_pThread)
	{
		WaitForSingleObject(m_pThread->m_hThread, INFINITE);
		m_pThread->m_bAutoDelete = TRUE;
		m_pThread->Delete();
		m_pThread = NULL;
	}
}

void CProgressExDlg::SetCancelFn(TCancelFn pfnCancel, void* pUser)
{
	m_pfnCancel = pfnCancel;
	m_pCancelUser = pUser;
}

void CProgressExDlg::SetThreadFn(TThreadFn pfnThread, void* pUser)
{
	m_pCallback = pfnThread;
	m_pThreadUser = pUser;
}

void CProgressExDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_ITEM_PROGRESS, m_ItemProgress);
	DDX_Control(pDX, IDC_TOTAL_PROGRESS, m_TotalProgress);
	DDX_Control(pDX, IDC_STATUS, m_Status);
	DDX_Control(pDX, IDC_TOTAL_STATUS, m_TotalStatus);
	DDX_Control(pDX, IDCANCEL, m_CancelButton);
}

UINT CProgressExDlg::ThreadProc(void* pParam)
{
	CProgressExDlg* pDialog = (CProgressExDlg*)pParam;
	if(!pDialog)
		return E_INVALIDARG;

	HRESULT hResult = S_OK;
	if(pDialog->m_pCallback)
		hResult = pDialog->m_pCallback(&pDialog->m_Context, pDialog->m_pThreadUser);

	::PostMessage(pDialog->GetSafeHwnd(), WM_PROGRESS_DONE, hResult, 0);
	return hResult;
}

BOOL CProgressExDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// a button in the task bar, when there is no main window
	if(!GetParent() || !GetParent()->IsWindowVisible())
		ModifyStyleEx(0, WS_EX_APPWINDOW, SWP_FRAMECHANGED);

	m_Status.SetPath(_T("Initializing..."));
	m_TotalStatus.SetPath(_T(""));
	m_ItemProgress.SetRange(0, 100);
	m_ItemProgress.SetPos(0);
	m_TotalProgress.SetRange(0, 100);
	m_TotalProgress.SetPos(0);
	SetWindowText(m_sTitle);
	m_CancelButton.EnableWindow();

	if(m_pCallback)
	{
		m_pThread = AfxBeginThread(ThreadProc, this, THREAD_PRIORITY_NORMAL, 0, CREATE_SUSPENDED);
		m_pThread->m_bAutoDelete = FALSE;
		m_pThread->ResumeThread();
	}
	return TRUE;
}

void CProgressExDlg::OnCancel()
{
	m_Context.m_bCancel = true;
	if(m_pfnCancel)
		m_pfnCancel(TRUE, m_pCancelUser);
	m_CancelButton.EnableWindow(FALSE);
}

LRESULT CProgressExDlg::OnProgressDone(WPARAM wParam, LPARAM lParam)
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

void CProgressExDlg::OnWindowPosChanging(WINDOWPOS* pPos)
{
	if(theApp.m_bSilent)
		pPos->flags &= ~SWP_SHOWWINDOW;
	CDialog::OnWindowPosChanging(pPos);
}
