#ifndef __BUILDDLG_H__
#define __BUILDDLG_H__
class CBuildDlg : public CDialog
{
    DECLARE_DYNAMIC(CBuildDlg)
    DECLARE_MESSAGE_MAP()
public:
    CBuildDlg(CWnd* pParent = NULL);
    virtual ~CBuildDlg();
    int DoModal(DWORD dwFlags, int nBuild, LPCTSTR pszFile);
    DWORD m_dwFlags;
    int m_nBuild;
    bool m_bAdvanced;
    CRect m_rcFull, m_rcSimple;
    UINT m_nLocation;
    std::vector<std::wstring> m_Files;
    CString m_sFile;
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual void OnOK();
    afx_msg void OnBrowse();
    afx_msg void OnAdvanced();
    afx_msg void OnActiveBuild();
    afx_msg void OnGameBuild();
    bool ConfirmAdvanced();
    void LoadSettings();
    void WriteSettings();
    afx_msg void OnBuildFocus();
    afx_msg void OnLocation(UINT nID);
    afx_msg void OnAdvancedFlag(UINT nID);
    CComboBox m_File;
    CButton m_Browse, m_Sync, m_Advanced;
    CStatic m_Divider;
    CButton m_ActiveBuild, m_GameBuild;
    CEdit m_Build;
    CButton m_Submit, m_Save, m_DisplayModified;
};
#endif
