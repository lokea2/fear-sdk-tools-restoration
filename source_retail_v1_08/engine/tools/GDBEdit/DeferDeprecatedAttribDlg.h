#ifndef __DEFERDEPRECATEDATTRIBDLG_H__
#define __DEFERDEPRECATEDATTRIBDLG_H__
class CDeferDeprecatedAttribDlg : public CDialog
{
    DECLARE_DYNAMIC(CDeferDeprecatedAttribDlg)
    DECLARE_MESSAGE_MAP()
public:
    CDeferDeprecatedAttribDlg(CWnd* pParent=NULL);
    virtual ~CDeferDeprecatedAttribDlg();
    int m_nBuild;
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual void OnOK();
    CEdit m_Build;
};
#endif
