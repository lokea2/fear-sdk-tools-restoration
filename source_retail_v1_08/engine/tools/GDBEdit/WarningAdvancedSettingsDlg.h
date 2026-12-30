#ifndef __WARNINGADVANCEDSETTINGSDLG_H__
#define __WARNINGADVANCEDSETTINGSDLG_H__

class CWarningAdvancedSettingsDlg : public CDialog
{
    DECLARE_DYNAMIC(CWarningAdvancedSettingsDlg)
    DECLARE_MESSAGE_MAP()
public:
    CWarningAdvancedSettingsDlg(CWnd* pParent = NULL);
    virtual ~CWarningAdvancedSettingsDlg();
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
