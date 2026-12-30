#ifndef __VALIDATEDLG_H__
#define __VALIDATEDLG_H__
#include "GDBEditAttrib.h"

#include "ValidationCore.h"

class CValidateDlg : public CDialog
{
    DECLARE_DYNAMIC(CValidateDlg)
    DECLARE_MESSAGE_MAP()
public:
    CValidateDlg(CWnd* pParent = NULL);
    virtual ~CValidateDlg();
    int DoModal(CValidationCore* pVCore,int nBuild);
    void PopulateList(CValidationCore* pVCore);
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    afx_msg void OnItemChanging(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnScan();
    afx_msg void OnSave();
    afx_msg void OnCopy();
    afx_msg void OnOpen(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnColumnClick(NMHDR* pNMHDR,LRESULT* pResult);
    void ClearSort();
    static int CALLBACK Compare(LPARAM a,LPARAM b,LPARAM pUser);
    static int OnDatabaseNotify(uint32 nMsg,void* pData,void* pUser);
    void GetText(std::wstring& sText);
    bool BuildImages();
    void RepositionControls(int cx,int cy);
    void RestoreWindowPosition();
    void SaveWindowPosition();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnSize(UINT nType,int cx,int cy);
    afx_msg void OnSizing(UINT nSide,LPRECT pRect);
    afx_msg void OnDestroy();
    CScrollBar m_Grip;
    CListCtrl m_List;
    CButton m_Scan;
    CImageList m_Images;
    CButton m_Save,m_Copy,m_Close;
    CValidationCore m_VCore;
    int m_nWidth;
public:
    int m_nBuild;
protected:
    CToolTipCtrl m_ToolTip;
};
#endif
