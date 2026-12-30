// Reconstructed member names.
#ifndef __PROPERTIESCATEGORYDLG_H__
#define __PROPERTIESCATEGORYDLG_H__
#include "PropRichEditCtrl.h"
class CGDBEditCategory;
class CPropertiesCategoryDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CPropertiesCategoryDlg)
    DECLARE_MESSAGE_MAP()
public:
    CPropertiesCategoryDlg(CGDBEditCategory* pObject);
    virtual ~CPropertiesCategoryDlg();
protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    bool LoadProperties();
    void GetText(CRichEditCtrl& Ctrl,std::wstring& sText);
    virtual BOOL OnApply();
    afx_msg void OnChanged();
    CGDBEditCategory* m_pObject;
    CPropRichEditCtrl m_Name;
    CPropRichEditCtrl m_Help;
    CPropRichEditCtrl m_Comment;
};
#endif
