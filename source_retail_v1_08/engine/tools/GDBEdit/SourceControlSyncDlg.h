#ifndef __SOURCECONTROLSYNCDLG_H__
#define __SOURCECONTROLSYNCDLG_H__

class CSourceControlSyncDlg : public CDialog
{
    DECLARE_DYNAMIC(CSourceControlSyncDlg)
    DECLARE_MESSAGE_MAP()
public:
    CSourceControlSyncDlg(CWnd* pParent = NULL);
    virtual ~CSourceControlSyncDlg();
    virtual int DoModal();
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual void OnOK();
    virtual void OnCancel();
    CStatic m_Icon;
    CButton m_Check;
};
#endif
