#ifndef __EXTERNALMODIFICATIONDLG_H__
#define __EXTERNALMODIFICATIONDLG_H__
#include "PropRichEditCtrl.h"
class CExternalModificationDlg : public CDialog
{
    DECLARE_DYNAMIC(CExternalModificationDlg)
    DECLARE_MESSAGE_MAP()
public:
    CExternalModificationDlg(CWnd* pParent=NULL);
    virtual ~CExternalModificationDlg();
    virtual int DoModal(const wchar_t* pszFile)
    {
        m_sFile = pszFile;
        return CDialog::DoModal();
    }
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnClose();
    afx_msg void OnYes();
    afx_msg void OnNo();
    std::wstring m_sFile;
    CPropRichEditCtrl m_File;
    CStatic m_Icon;
};
#endif
