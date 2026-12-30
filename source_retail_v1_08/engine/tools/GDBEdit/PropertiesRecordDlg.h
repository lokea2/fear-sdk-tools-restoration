// Reconstructed member names.
#ifndef __PROPERTIESRECORDDLG_H__
#define __PROPERTIESRECORDDLG_H__
#include "PropRichEditCtrl.h"
class CGDBEditRecord;
class CPropertiesRecordDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CPropertiesRecordDlg)
    DECLARE_MESSAGE_MAP()
public:
    CPropertiesRecordDlg(CGDBEditRecord* pObject);
    virtual ~CPropertiesRecordDlg();
protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    bool LoadProperties();
    void GetText(CRichEditCtrl& Ctrl,std::wstring& sText);
    virtual BOOL OnApply();
    afx_msg void OnChanged();
    afx_msg void OnBrowse();
    afx_msg void OnParent();
    afx_msg void OnChild();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    CGDBEditRecord* m_pObject;
    CPropRichEditCtrl m_Name;
    CPropRichEditCtrl m_Comment;
    CPropRichEditCtrl m_Parent;
    CPropRichEditCtrl m_Path;
    CListBox m_Children;
    CButton m_Browse;
    CButton m_OpenParent;
    CToolTipCtrl m_Tip;
};
#endif
