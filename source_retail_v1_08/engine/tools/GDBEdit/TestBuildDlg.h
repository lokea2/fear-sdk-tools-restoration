#ifndef __TESTBUILDDLG_H__
#define __TESTBUILDDLG_H__
#include "PropRichEditCtrl.h"
class CTestBuildDlg : public CDialog
{
    DECLARE_DYNAMIC(CTestBuildDlg)
    DECLARE_MESSAGE_MAP()
public:
    CTestBuildDlg(CWnd* pParent=NULL);
    virtual ~CTestBuildDlg();
    void SetFile(const wchar_t* pszFile) { m_sFile = pszFile; } // Reconstructed name.
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    std::wstring m_sFile;
    CPropRichEditCtrl m_File;
    CStatic m_Icon;
};
#endif
