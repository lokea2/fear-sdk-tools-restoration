#include "stdafx.h"
#include "resource.h"
#include "ProgressDlg.h"

IMPLEMENT_DYNAMIC(CProgressDlg,CDialog)
BEGIN_MESSAGE_MAP(CProgressDlg,CDialog)
END_MESSAGE_MAP()
CProgressDlg::CProgressDlg(CWnd* pParent) : CDialog(IDD_PROGRESS,pParent)
{
    m_bCancel=false;
}
CProgressDlg::~CProgressDlg()
{
}
void CProgressDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1070,m_Progress);
    DDX_Control(pDX,1071,m_Status);
}
void CProgressDlg::Show(LPCTSTR pszTitle,LPCTSTR pszStatus,CWnd* pParent)
{
    m_bCancel=false;
    m_sStatus=pszStatus;
    m_sTitle=pszTitle;
    Create(IDD_PROGRESS,pParent);
    UpdateWindow();
    ShowWindow(SW_SHOW);
}
bool CProgressDlg::PumpMessages()
{
    MSG msg;
    while(PeekMessage(&msg,NULL,0,0,PM_REMOVE))
    {
        if(!IsDialogMessage(&msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return m_bCancel;
}
void CProgressDlg::OnCancel()
{
    m_bCancel=true;
    CDialog::OnCancel();
}
BOOL CProgressDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    SetWindowText(m_sTitle);
    m_Status.SetWindowText(m_sStatus);
    m_Progress.SetRange(0,100);
    m_Progress.SetPos(0);
    CenterWindow();
    return TRUE;
}
