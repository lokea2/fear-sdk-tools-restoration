#ifndef __DEFERDELETEATTRIBDLG_H__
#define __DEFERDELETEATTRIBDLG_H__
class CDeferDeleteAttribDlg : public CDialog
{
    DECLARE_DYNAMIC(CDeferDeleteAttribDlg)
    DECLARE_MESSAGE_MAP()
public:
    CDeferDeleteAttribDlg(CWnd* pParent=NULL);
    virtual ~CDeferDeleteAttribDlg();
    int m_nBuild;
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual void OnOK();
    afx_msg BOOL OnHelpInfo(HELPINFO* pHelpInfo);
    CEdit m_Build;
};
#endif
