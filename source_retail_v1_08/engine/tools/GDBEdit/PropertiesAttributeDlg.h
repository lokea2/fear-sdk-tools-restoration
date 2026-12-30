// Reconstructed member names.
#ifndef __PROPERTIESATTRIBUTEDLG_H__
#define __PROPERTIESATTRIBUTEDLG_H__
#include "PropRichEditCtrl.h"
class CGDBEditAttrib;
class CPropertiesAttributeDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CPropertiesAttributeDlg)
    DECLARE_MESSAGE_MAP()
public:
    CPropertiesAttributeDlg(CGDBEditAttrib* pObject);
    virtual ~CPropertiesAttributeDlg();
protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    bool LoadProperties();
    void GetText(CRichEditCtrl& Ctrl,std::wstring& sText);
    virtual BOOL OnApply();
    afx_msg void OnChanged();
    afx_msg void OnBuildKillFocus();
    CGDBEditAttrib* m_pObject;
    CPropRichEditCtrl m_Name;
    CPropRichEditCtrl m_Lock;
    CPropRichEditCtrl m_Build;
    CPropRichEditCtrl m_Comment;
    CListBox m_Values;
};
#endif
