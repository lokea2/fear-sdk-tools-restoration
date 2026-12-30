#ifndef __EXTERNALDELETIONDLG_H__
#define __EXTERNALDELETIONDLG_H__
#include "PropRichEditCtrl.h"
class CExternalDeletionDlg : public CDialog
{
    DECLARE_DYNAMIC(CExternalDeletionDlg)
    DECLARE_MESSAGE_MAP()
public:
    CExternalDeletionDlg(CWnd* pParent=NULL);
    virtual ~CExternalDeletionDlg();
    virtual int DoModal(const wchar_t* pszFile)
    {
        m_sFile = pszFile;
        return CDialog::DoModal();
    }
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    afx_msg void OnClose();
    afx_msg void OnYes();
    afx_msg void OnNo();
    std::wstring m_sFile;
    CPropRichEditCtrl m_File;
    CStatic m_Icon;
};
#endif
