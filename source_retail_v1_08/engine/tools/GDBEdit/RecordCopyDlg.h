#ifndef __RECORDCOPYDLG_H__
#define __RECORDCOPYDLG_H__

class CRecordCopyDlg : public CDialog
{
    DECLARE_DYNAMIC(CRecordCopyDlg)
    DECLARE_MESSAGE_MAP()
public:
    CRecordCopyDlg(CWnd* pParent = NULL);
    virtual ~CRecordCopyDlg();
    int m_nCopyMethod; // reconstructed name
protected:
    virtual BOOL OnInitDialog();
    virtual void OnOK();
};
#endif
