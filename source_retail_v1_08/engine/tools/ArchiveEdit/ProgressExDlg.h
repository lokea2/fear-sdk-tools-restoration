// CProgressExDlg: like CProgressDlg, with one bar for the current file and one for the whole work
#ifndef __PROGRESSEXDLG_H__
#define __PROGRESSEXDLG_H__

#include "ProgressDlg.h"

class CProgressExDlg;

// what the thread gets to show its progress
struct CProgressExEvents
{
	CProgressExEvents(CProgressExDlg* pProgress) : m_pProgress(pProgress), m_bCancel(false) {}

	void SetTitle(LPCTSTR pszTitle);
	void SetStatus(LPCTSTR pszStatus);
	void SetOperation(LPCTSTR pszStatus);
	void SetRangeStatus(int nMin, int nMax);
	void SetPositionStatus(int nPos);
	void SetRangeOperation(int nMin, int nMax);
	void SetPositionOperation(int nPos);

	CProgressExDlg*	m_pProgress;
	bool			m_bCancel;
};

class CProgressExDlg : public CDialog
{
	DECLARE_DYNAMIC(CProgressExDlg)

public:
	typedef HRESULT (*TThreadFn)(CProgressExEvents* pContext, void* pUser);
	typedef HRESULT (*TCancelFn)(bool bCancel, void* pUser);

	CProgressExDlg(TThreadFn pfnThread, TCancelFn pfnCancel, void* pUser, CWnd* pParent = NULL);
	virtual ~CProgressExDlg();

	virtual void SetCancelFn(TCancelFn pfnCancel, void* pUser);
	virtual void SetThreadFn(TThreadFn pfnThread, void* pUser);

	enum { IDD = IDD_PROGRESSEX };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnCancel();

	afx_msg LRESULT OnProgressDone(WPARAM wParam, LPARAM lParam);
	afx_msg void OnWindowPosChanging(WINDOWPOS* pPos);
	DECLARE_MESSAGE_MAP()

	static UINT ThreadProc(void* pParam);

public:
	CWinThread*		m_pThread;
	CProgressExEvents	m_Context;
	CString			m_sTitle;
	TThreadFn		m_pCallback;
	TCancelFn		m_pfnCancel;
	void*			m_pThreadUser;
	void*			m_pCancelUser;
	HRESULT			m_hResult;
	CProgressCtrl	m_ItemProgress;
	CProgressCtrl	m_TotalProgress;
	CPathEdit		m_Status;
	CPathEdit		m_TotalStatus;
	CButton			m_CancelButton;
};

inline void CProgressExEvents::SetTitle(LPCTSTR pszTitle)
{
	if(!m_pProgress || !IsWindow(m_pProgress->GetSafeHwnd()))
		return;

	if(m_pProgress->GetParent() && m_pProgress->GetParent()->IsWindowVisible())
		m_pProgress->SetWindowText(pszTitle ? pszTitle : _T(""));
	else
	{
		CString sTitle(_T("ArchiveEdit - "));
		sTitle += pszTitle ? pszTitle : _T("");
		m_pProgress->SetWindowText(sTitle);
	}
}

inline void CProgressExEvents::SetStatus(LPCTSTR pszStatus)
{
	if(m_pProgress && IsWindow(m_pProgress->m_Status.GetSafeHwnd()))
		m_pProgress->m_Status.SetPath(pszStatus ? pszStatus : _T(""));
}

inline void CProgressExEvents::SetOperation(LPCTSTR pszStatus)
{
	if(m_pProgress && IsWindow(m_pProgress->m_TotalStatus.GetSafeHwnd()))
		m_pProgress->m_TotalStatus.SetPath(pszStatus ? pszStatus : _T(""));
}

inline void CProgressExEvents::SetRangeStatus(int nMin, int nMax)
{
	if(m_pProgress && IsWindow(m_pProgress->m_ItemProgress.GetSafeHwnd()))
		m_pProgress->m_ItemProgress.SetRange32(nMin, nMax);
}

inline void CProgressExEvents::SetPositionStatus(int nPos)
{
	if(m_pProgress && IsWindow(m_pProgress->m_ItemProgress.GetSafeHwnd()))
		m_pProgress->m_ItemProgress.SetPos(nPos);
}

inline void CProgressExEvents::SetRangeOperation(int nMin, int nMax)
{
	if(m_pProgress && IsWindow(m_pProgress->m_TotalProgress.GetSafeHwnd()))
		m_pProgress->m_TotalProgress.SetRange32(nMin, nMax);
}

inline void CProgressExEvents::SetPositionOperation(int nPos)
{
	if(m_pProgress && IsWindow(m_pProgress->m_TotalProgress.GetSafeHwnd()))
		m_pProgress->m_TotalProgress.SetPos(nPos);
}

#endif
