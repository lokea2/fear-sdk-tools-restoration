#ifndef __OVERRIDEDLG_H__
#define __OVERRIDEDLG_H__
#include <vector>

// Member names reconstructed.
class COverrideDlg : public CDialog
{
    DECLARE_DYNAMIC(COverrideDlg)
    DECLARE_MESSAGE_MAP()
public:
    COverrideDlg(CWnd* pParent=NULL);
    virtual ~COverrideDlg();
    virtual int DoModal(const wchar_t* szDatabase,const wchar_t* szConstraints);
    CString GetDatabasePath() const { return m_sDatabase; }
    CString GetConstraintsPath() const { return m_sConstraints; }
public:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual void OnOK();
    bool ValidatePaths();
    void ReadPaths();
    void WritePaths();
    afx_msg void OnBrowseDatabase();
    afx_msg void OnBrowseConstraints();
    std::vector<CString> m_aDatabasePaths,m_aConstraintsPaths;
    CString m_sDatabase,m_sConstraints;
    CComboBox m_Database,m_Constraints;
    CButton m_BrowseDatabase,m_BrowseConstraints;
};
#endif
