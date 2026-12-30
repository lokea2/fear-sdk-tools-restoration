#include "stdafx.h"
#include "resource.h"
#include "ProgressDlg.h"
#include <shlwapi.h>

DWORD GetDllVersion(LPCTSTR pszDll)
{
	DWORD dwVersion = 0;
	HMODULE hDll = LoadLibrary(pszDll);
	if(hDll)
	{
		DLLGETVERSIONPROC pfnGetVersion = (DLLGETVERSIONPROC)GetProcAddress(hDll, "DllGetVersion");
		if(pfnGetVersion)
		{
			DLLVERSIONINFO Info;
			ZeroMemory(&Info, sizeof(Info));
			Info.cbSize = sizeof(Info);
			HRESULT hResult = pfnGetVersion(&Info);
			if(SUCCEEDED(hResult))
				dwVersion = MAKELONG(Info.dwMinorVersion, Info.dwMajorVersion);
		}
		FreeLibrary(hDll);
	}
	return dwVersion;
}

IMPLEMENT_DYNAMIC(CProgressDlg, CDialog)

BEGIN_MESSAGE_MAP(CProgressDlg, CDialog)
	ON_MESSAGE(WM_PROGRESS_DONE, OnProgressDone)
	ON_WM_WINDOWPOSCHANGING()
END_MESSAGE_MAP()

CProgressDlg::CProgressDlg(TThreadFn pfnThread, TCancelFn pfnCancel, void* pUser, CWnd* pParent)
	: CDialog(IDD, pParent), m_Context(this), m_pCallback(pfnThread), m_pfnCancel(pfnCancel), m_pUser(pUser)
{
#line 34
	LTASSERT(m_pCallback, "CProgressDlg::CProgressDlg");

	m_pThread = NULL;
	m_hResult = S_OK;
	m_bComCtl6 = GetDllVersion(_T("comctl32.dll")) >= MAKELONG(0, 6);
}

CProgressDlg::~CProgressDlg()
{
	if(m_pThread)
	{
		WaitForSingleObject(m_pThread->m_hThread, INFINITE);
		m_pThread->m_bAutoDelete = TRUE;
		m_pThread->Delete();
		m_pThread = NULL;
	}
}

void CProgressDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_PROGRESS, m_Progress);
	DDX_Control(pDX, IDC_STATUS, m_Status);
}

UINT CProgressDlg::ThreadProc(void* pParam)
{
	CProgressDlg* pDialog = (CProgressDlg*)pParam;
	if(!pDialog)
		return E_INVALIDARG;

	HRESULT hResult = S_OK;
	if(pDialog->m_pCallback)
		hResult = pDialog->m_pCallback(&pDialog->m_Context, pDialog->m_pUser);

	::PostMessage(pDialog->GetSafeHwnd(), WM_PROGRESS_DONE, hResult, 0);
	return hResult;
}

BOOL CProgressDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// a button in the task bar, when there is no main window
	if(!GetParent() || !GetParent()->IsWindowVisible())
		ModifyStyleEx(0, WS_EX_APPWINDOW, SWP_FRAMECHANGED);

	m_Status.SetPath(_T("Initializing..."));
	m_Progress.SetRange(0, 100);
	m_Progress.SetPos(0);

	m_pThread = AfxBeginThread(ThreadProc, this, THREAD_PRIORITY_NORMAL, 0, CREATE_SUSPENDED);
	m_pThread->m_bAutoDelete = FALSE;
	m_pThread->ResumeThread();
	return TRUE;
}

void CProgressDlg::OnCancel()
{
	m_Context.m_bCancel = true;
	if(m_pfnCancel)
		m_pfnCancel(TRUE, m_pUser);
}

LRESULT CProgressDlg::OnProgressDone(WPARAM wParam, LPARAM lParam)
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

void CProgressDlg::OnWindowPosChanging(WINDOWPOS* pPos)
{
	CDialog::OnWindowPosChanging(pPos);
}
