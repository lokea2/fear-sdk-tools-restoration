#ifndef __INSERTCATEGORYDLG_H__
#define __INSERTCATEGORYDLG_H__
#include "HtmlCtrl.h"
class CGDBEditCategory;
class CGDBEditSchema;
class CSimpleSplitter;

// Member names reconstructed.
class CInsertCategoryDlg : public CDialog
{
    DECLARE_DYNAMIC(CInsertCategoryDlg)
    DECLARE_MESSAGE_MAP()
public:
    CInsertCategoryDlg(CWnd* pParent=NULL);
    virtual ~CInsertCategoryDlg();
    // The dialog needs its arguments: it does not run without them.
    virtual INT_PTR DoModal() { return 0; }
    virtual int DoModal(CGDBEditCategory* pParent);
    CGDBEditSchema* m_pSchema;
    CGDBEditCategory* m_pParent;
    bool m_bSystem;
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual void OnOK();
    bool PopulateSchemas();
    void RestoreWindowPosition();
    void SaveWindowPosition();
    void RepositionControls(int cx,int cy);
    void OnSchemaSelected();
    afx_msg void OnSchemaSelChange();	// our name
    afx_msg void OnSchemaDoubleClick();
    afx_msg void OnVirtual();
    afx_msg void OnSystem();
    afx_msg void OnSize(UINT nType,int cx,int cy);
    afx_msg void OnDestroy();
    afx_msg void OnSizing(UINT nSide,LPRECT pRect);

    CHtmlCtrl m_Help;
    CListBox m_Schemas;
    CScrollBar m_Grip;
    CSimpleSplitter* m_pSplitter;
    CButton m_OK,m_Cancel;
};
#endif
