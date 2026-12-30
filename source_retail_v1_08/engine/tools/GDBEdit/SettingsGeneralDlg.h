#ifndef __SETTINGSGENERALDLG_H__
#define __SETTINGSGENERALDLG_H__
class CSettingsGeneralDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CSettingsGeneralDlg)
    DECLARE_MESSAGE_MAP()
public:
    CSettingsGeneralDlg();
    virtual ~CSettingsGeneralDlg();
protected:
    virtual BOOL OnInitDialog();
    virtual BOOL OnApply();
    virtual void DoDataExchange(CDataExchange* pDX);
    afx_msg void OnFlag(UINT nID);
    bool ReadSettings();
    bool WriteSettings();
    CButton m_Expand;
    CButton m_OpenLast;
    CButton m_SingleActivate;
    CButton m_TrackSelect;
    CButton m_SingleExpand;
    CButton m_Prompt;
};
#endif
