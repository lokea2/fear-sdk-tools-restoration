#ifndef __SETTINGSBASEDLG_H__
#define __SETTINGSBASEDLG_H__
class CSettingsBaseDlg : public CPropertySheet
{
    DECLARE_DYNAMIC(CSettingsBaseDlg)
    DECLARE_MESSAGE_MAP()
public:
    CSettingsBaseDlg(LPCTSTR szCaption,CWnd* pParent=NULL,UINT nPage=0);
    virtual ~CSettingsBaseDlg();
    virtual int DoModal();
protected:
    virtual BOOL OnInitDialog();
};
#endif
