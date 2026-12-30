#ifndef __SETTINGSBUILDDLG_H__
#define __SETTINGSBUILDDLG_H__
class CSettingsBuildDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CSettingsBuildDlg)
    DECLARE_MESSAGE_MAP()
public:
    CSettingsBuildDlg();
    virtual ~CSettingsBuildDlg();
protected:
    virtual BOOL OnInitDialog();
    virtual BOOL OnApply();
    virtual void DoDataExchange(CDataExchange* pDX);
    afx_msg void OnFlag(UINT nID);
    void ReadSettings();
    void WriteSettings();
    CButton m_GameBuild;
    CButton m_ForceSave;
};
#endif
