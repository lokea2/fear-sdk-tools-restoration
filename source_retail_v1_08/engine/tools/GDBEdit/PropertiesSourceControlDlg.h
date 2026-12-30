// Reconstructed member names.
#ifndef __PROPERTIESSOURCECONTROLDLG_H__
#define __PROPERTIESSOURCECONTROLDLG_H__
#include "PropRichEditCtrl.h"
class CGDBEditRecord;
class CPropertiesSourceControlDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CPropertiesSourceControlDlg)
    DECLARE_MESSAGE_MAP()
public:
    CPropertiesSourceControlDlg(CGDBEditRecord* pObject);
    virtual ~CPropertiesSourceControlDlg();
protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    bool LoadProperties();
    afx_msg void OnMenu();
    afx_msg void OnHistory();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    CGDBEditRecord* m_pObject;
    CPropRichEditCtrl m_Path;
    CPropRichEditCtrl m_Status;
    CPropRichEditCtrl m_Comment;
    CListCtrl m_Users;
    CListCtrl m_History;
    CButton m_HistoryButton;
    CButton m_Menu;
    CToolTipCtrl m_Tip;
};
#endif
