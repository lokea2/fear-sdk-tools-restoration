// Reconstructed member names.
#ifndef __PROPERTIESSCHEMADLG_H__
#define __PROPERTIESSCHEMADLG_H__
#include "PropRichEditCtrl.h"
class CGDBEditSchema;
class CPropertiesSchemaDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CPropertiesSchemaDlg)
    DECLARE_MESSAGE_MAP()
public:
    CPropertiesSchemaDlg(CGDBEditSchema* pObject);
    virtual ~CPropertiesSchemaDlg();
protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual BOOL OnApply();
    bool LoadProperties();
    afx_msg void OnChanged();
    afx_msg void OnBrowse();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    CGDBEditSchema* m_pObject;
    CPropRichEditCtrl m_Name;
    CPropRichEditCtrl m_Parent;
    CPropRichEditCtrl m_Help;
    CPropRichEditCtrl m_Path;
    CButton m_Browse;
    CToolTipCtrl m_Tip;
};
#endif
