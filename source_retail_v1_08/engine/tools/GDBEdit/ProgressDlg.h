#ifndef __PROGRESSDLG_H__
#define __PROGRESSDLG_H__
class CProgressDlg : public CDialog
{
    DECLARE_DYNAMIC(CProgressDlg)
    DECLARE_MESSAGE_MAP()
public:
    CProgressDlg(CWnd* pParent=NULL);
    virtual ~CProgressDlg();
    void Show(LPCTSTR pszTitle,LPCTSTR pszStatus,CWnd* pParent);
    bool PumpMessages();
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual void OnCancel();
public:
    CString m_sTitle,m_sStatus;
    bool m_bCancel;
    CProgressCtrl m_Progress;
    CStatic m_Status;
};
#endif
