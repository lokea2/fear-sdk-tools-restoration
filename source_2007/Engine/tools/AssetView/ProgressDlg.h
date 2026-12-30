// CProgressDlg: runs a function in a thread and shows how far it is
#ifndef __PROGRESSDLG_H__
#define __PROGRESSDLG_H__

#include "PathEdit.h"

// sent by the thread to the dialog when it is done; wParam is the HRESULT
#define WM_PROGRESS_DONE		(WM_APP + 25)

class CProgressDlg;

// what the thread gets to show its progress
struct CProgressEvents
{
	CProgressEvents(CProgressDlg* pProgress) : m_pProgress(pProgress), m_bCancel(false) {}

	void SetTitle(LPCTSTR pszTitle);
	void SetStatus(LPCTSTR pszStatus);
	void SetRange(int nMin, int nMax);
	void SetPosition(int nPos);
	// for work of unknown length: moves the bar all the time, or hides it when it cannot do that
	void SetMarquee(bool bMarquee);

	CProgressDlg*	m_pProgress;
	bool			m_bCancel;
};

class CProgressDlg : public CDialog
{
	DECLARE_DYNAMIC(CProgressDlg)

public:
	typedef HRESULT (*TThreadFn)(CProgressEvents* pContext, void* pUser);
	typedef HRESULT (*TCancelFn)(bool bCancel, void* pUser);

	CProgressDlg(TThreadFn pfnThread, TCancelFn pfnCancel, void* pUser, CWnd* pParent = NULL);
	virtual ~CProgressDlg();

	enum { IDD = IDD_PROGRESS };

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
	CProgressEvents	m_Context;
	TThreadFn		m_pCallback;
	TCancelFn		m_pfnCancel;
	void*			m_pUser;
	HRESULT			m_hResult;
	CProgressCtrl	m_Progress;
	CPathEdit		m_Status;
	bool			m_bComCtl6;
};

inline void CProgressEvents::SetStatus(LPCTSTR pszStatus)
{
#line 100
	LTASSERT(m_pProgress, "CProgressEvents::SetStatus");
	if(m_pProgress && IsWindow(m_pProgress->m_Status.GetSafeHwnd()))
		m_pProgress->m_Status.SetPath(pszStatus ? pszStatus : _T(""));
}

inline void CProgressEvents::SetTitle(LPCTSTR pszTitle)
{
#line 113
	LTASSERT(m_pProgress, "CProgressEvents::SetTitle");
	if(!m_pProgress || !IsWindow(m_pProgress->GetSafeHwnd()))
		return;

	if(m_pProgress->GetParent() && m_pProgress->GetParent()->IsWindowVisible())
		m_pProgress->SetWindowText(pszTitle ? pszTitle : _T(""));
	else
	{
		//the name of the program it was copied from, as the authors have it
		CString sTitle(_T("ArchiveEdit - "));
		sTitle += pszTitle ? pszTitle : _T("");
		m_pProgress->SetWindowText(sTitle);
	}
}

inline void CProgressEvents::SetRange(int nMin, int nMax)
{
#line 134
	LTASSERT(m_pProgress, "CProgressEvents::SetRange");
	if(m_pProgress && IsWindow(m_pProgress->m_Progress.GetSafeHwnd()))
		m_pProgress->m_Progress.SetRange32(nMin, nMax);
}

inline void CProgressEvents::SetPosition(int nPos)
{
#line 146
	LTASSERT(m_pProgress, "CProgressEvents::SetPosition");
	if(m_pProgress && IsWindow(m_pProgress->m_Progress.GetSafeHwnd()))
		m_pProgress->m_Progress.SetPos(nPos);
}

inline void CProgressEvents::SetMarquee(bool bMarquee)
{
	if(bMarquee)
	{
		if(m_pProgress->m_bComCtl6)
		{
			m_pProgress->m_Progress.ModifyStyle(0, PBS_MARQUEE, SWP_FRAMECHANGED);
			m_pProgress->m_Progress.SendMessage(PBM_SETMARQUEE, TRUE, 20);
		}
		else
			m_pProgress->m_Progress.ShowWindow(SW_HIDE);
	}
	else
	{
		if(m_pProgress->m_bComCtl6)
		{
			m_pProgress->m_Progress.SendMessage(PBM_SETMARQUEE, FALSE, 20);
			m_pProgress->m_Progress.ModifyStyle(PBS_MARQUEE, 0, SWP_FRAMECHANGED);
		}
		else
			m_pProgress->m_Progress.ShowWindow(SW_SHOW);
	}
}

#endif
