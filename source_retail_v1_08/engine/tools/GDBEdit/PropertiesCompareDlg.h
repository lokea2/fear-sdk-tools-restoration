// Reconstructed member names.
#ifndef __PROPERTIESCOMPAREDLG_H__
#define __PROPERTIESCOMPAREDLG_H__
#include "PropRichEditCtrl.h"
class CGDBEditRecordCompare;
class CPropertiesCompareDlg : public CPropertyPage
{
    DECLARE_DYNAMIC(CPropertiesCompareDlg)
    DECLARE_MESSAGE_MAP()
public:
    CPropertiesCompareDlg(CGDBEditRecordCompare* pObject);
    virtual ~CPropertiesCompareDlg();
protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    bool LoadProperties();
    afx_msg void OnRecord();
    CGDBEditRecordCompare* m_pObject;
    CListBox m_Records;
    CPropRichEditCtrl m_Name;
    CPropRichEditCtrl m_Schema;
};
#endif
