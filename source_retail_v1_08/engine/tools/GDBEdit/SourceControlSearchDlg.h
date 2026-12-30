#ifndef __SOURCECONTROLSEARCHDLG_H__
#define __SOURCECONTROLSEARCHDLG_H__

class CGDBEditRecord;
class CGDBEditCategory;
class CGDBEditSchema;
class CGDBEditSourceControlFile;
class CSourceControlSearchDlg : public CDialog
{
    DECLARE_DYNAMIC(CSourceControlSearchDlg)
    DECLARE_MESSAGE_MAP()
public:
    CSourceControlSearchDlg(CWnd* pParent=NULL);
    virtual ~CSourceControlSearchDlg();
    bool AddRecord(CGDBEditRecord* pRecord,int nStatus=-1);
    bool AddCategory(CGDBEditCategory* pCategory,int nStatus=-1);
    bool AddSchema(CGDBEditSchema* pSchema,int nStatus=-1);
    bool AddOtherFile(CGDBEditSourceControlFile* pFile,int nStatus=-1);
protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    bool RestoreWindowPosition();
    bool SaveWindowPosition();
    afx_msg void OnListClick(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnListKey(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnDeleteItem(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnDestroy();
    afx_msg LRESULT OnSelect(WPARAM wParam,LPARAM lParam);
    afx_msg void OnFind();
    afx_msg void OnSearchMode();
    afx_msg void OnSize(UINT nType,int cx,int cy);
    afx_msg void OnSizing(UINT nSide,LPRECT pRect);
    afx_msg void OnColumnClick(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnAdd();
    afx_msg void OnSubmit();
    afx_msg void OnRevert();

    // An object of the list (our names)
    enum EItem { ITEM_CATEGORY, ITEM_RECORD, ITEM_SCHEMA, ITEM_FILE };
    struct SItem
    {
        SItem(EItem eType,void* pObject) : m_eType(eType),m_pObject(pObject) {}
        const wchar_t* GetFileName();
        const wchar_t* GetName();
        // Our names: the four functions were inlined
        CGDBEditCategory* GetCategory() { return (CGDBEditCategory*)m_pObject; }
        CGDBEditRecord* GetRecord() { return (CGDBEditRecord*)m_pObject; }
        CGDBEditSchema* GetSchema() { return (CGDBEditSchema*)m_pObject; }
        CGDBEditSourceControlFile* GetFile() { return (CGDBEditSourceControlFile*)m_pObject; }
        EItem m_eType;
        void* m_pObject;            // the type depends on m_eType
    };
    enum ESort
    {
        SORT_NONE,
        SORT_TYPE_UP, SORT_TYPE_DOWN,
        SORT_NAME_UP, SORT_NAME_DOWN,
        SORT_STATUS_UP, SORT_STATUS_DOWN,
        SORT_FILE_UP, SORT_FILE_DOWN
    };
    typedef std::vector<CGDBEditSourceControlFile*> TOtherFileList;
    void FindCheckedOut();
    void FindNotManaged();
    static bool FindCheckedOutSchema(CGDBEditSchema* pSchema,void* pUser);
    static bool FindCheckedOutCategory(CGDBEditCategory* pCategory,void* pUser);
    static bool FindCheckedOutRecord(CGDBEditRecord* pRecord,void* pUser);
    static bool FindCheckedOutFile(CGDBEditSourceControlFile* pFile,void* pUser);
    static bool FindNotManagedSchema(CGDBEditSchema* pSchema,void* pUser);
    static bool FindNotManagedCategory(CGDBEditCategory* pCategory,void* pUser);
    static bool FindNotManagedRecord(CGDBEditRecord* pRecord,void* pUser);
    static bool FindNotManagedFile(CGDBEditSourceControlFile* pFile,void* pUser);
    void ClearSort();
    int CompareStatus(SItem* pItem1,SItem* pItem2);
    static int CALLBACK CompareItems(SItem* pItem1,SItem* pItem2,CSourceControlSearchDlg* pDlg);
    void MoveLine(CWnd* pControl,int nWidth,int nHeight);
    void MoveButton(CWnd* pControl,int nWidth,int nHeight);
    void ResizeCombo(CWnd* pControl,int nWidth,int nHeight);
    void RepositionControls(int cx,int cy);
    CSize m_MinSize;	// the smallest size
    int m_nSortMode;
    CListCtrl m_List;
    CComboBox m_FindText;
    CButton m_Find,m_Close,m_Schemas,m_Categories,m_Records,m_Other,m_Add,m_Submit,m_Revert;
    CStatic m_SearchLine,m_ResultLine;
    CScrollBar m_Grip;
};
#endif
