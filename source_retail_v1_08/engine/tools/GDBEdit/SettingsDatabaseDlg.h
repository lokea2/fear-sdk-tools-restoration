#ifndef __SETTINGSDATABASEDLG_H__
#define __SETTINGSDATABASEDLG_H__
class CSettingsDatabaseDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CSettingsDatabaseDlg)
    DECLARE_MESSAGE_MAP()
public:
    CSettingsDatabaseDlg();
    virtual ~CSettingsDatabaseDlg();
protected:
    virtual BOOL OnInitDialog();
    virtual BOOL OnApply();
    virtual BOOL OnSetActive();
    virtual void DoDataExchange(CDataExchange* pDX);
    afx_msg void OnGameBuild();
    afx_msg void OnFlag();
    afx_msg void OnUseGameBuild();
    void ReadSettings();
    void WriteSettings();
    CButton m_GameBuild,m_UseGameBuild;
    CEdit m_ActiveBuild;
};
#endif
