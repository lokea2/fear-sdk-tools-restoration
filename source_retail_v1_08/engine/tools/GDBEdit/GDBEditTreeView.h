#ifndef __GDBEDITTREEVIEW_H__
#define __GDBEDITTREEVIEW_H__
#include "GDBEditCategory.h"
#include "GDBEditRecord.h"

// Tree data and member names reconstructed.
class CMainFrame;
class CGDBEditTreeView : public CTreeView
{
    friend class CMainFrame;
    DECLARE_DYNCREATE(CGDBEditTreeView)
    DECLARE_MESSAGE_MAP()
public:
    CGDBEditTreeView();
    virtual ~CGDBEditTreeView();
    virtual void OnInitialUpdate();
    virtual void OnUpdate(CView* pSender,LPARAM lHint,CObject* pHint);
    bool BuildTree();
    HTREEITEM FindItem(CGDBEditRef* pObject);
    // inline in the original too: the compiler does not rely on the registers it leaves alone, as it does for the functions of GDBEditTreeView.cpp
    void RemoveItem(CGDBEditRef* pObject)
    {
        std::vector<STreeItem>::iterator it=std::find(m_Items.begin(),m_Items.end(),pObject);
        if(it!=m_Items.end())
            m_Items.erase(it);
    }
    HTREEITEM InsertCategory(CGDBEditCategory* pCategory,HTREEITEM hParent);
    HTREEITEM InsertRecord(CGDBEditRecord* pRecord,HTREEITEM hParent);
    void DisplayCutAllChildren(HTREEITEM hItem,bool bCut);
    bool IsItemVisible(HTREEITEM hItem);
    bool UpdateDragCursor();
    bool IsDestinationValid(CGDBEditCategory* pCategorySrc,CGDBEditCategory* pCategoryDest,int nOperation);
    bool IsDestinationValid(CGDBEditRecord* pRecordSrc,CGDBEditCategory* pCategoryDest,int nOperation);
    static int OnDatabaseNotify(uint32 nMessage,void* pData,void* pUser);
    static int OnAppNotify(uint32 nMessage,void* pData,void* pUser);
    void ApplySettings();
    void UpdateChildren(HTREEITEM hParent);
    void UpdateItem(CGDBEditCategory* pCategory,bool bForce);
    void UpdateItem(CGDBEditRecord* pRecord,bool bForce);
    void ActivateRecord();
    struct STreeData
    {
        enum { DATABASE, CATEGORY, RECORD };
        HTREEITEM m_hItem;
        int m_nType;
        CGDBEditRef* m_pObject;
        explicit STreeData(HTREEITEM hItem) : m_hItem(hItem), m_nType(DATABASE), m_pObject(NULL) {}
        STreeData(HTREEITEM hItem,int nType,CGDBEditRef* pObject);
        ~STreeData()
        {
            switch(m_nType)
            {
            case CATEGORY:
            case RECORD:
                m_pObject->Release();
                break;
            }
        }
    };
    struct STreeItem
    {
        HTREEITEM m_hItem;
        CGDBEditRef* m_pObject;
        bool operator==(const CGDBEditRef* pObject) const { return m_pObject==pObject; }
    };
protected:
    void CreateImages();
    static int CALLBACK CompareItems(LPARAM lParam1,LPARAM lParam2,LPARAM lParamSort);
    void SortChildren(HTREEITEM hParent, LPARAM lParamSort = 0);
    // The category an object dropped on the item goes to
    static CGDBEditCategory* GetDestination(STreeData* pData)
    {
        CGDBEditCategory* pCategory=NULL;
        switch(pData->m_nType)
        {
        case STreeData::CATEGORY:
            pCategory=static_cast<CGDBEditCategory*>(pData->m_pObject);
            break;
        case STreeData::RECORD:
            if(pData->m_pObject)
                pCategory=static_cast<CGDBEditRecord*>(pData->m_pObject)->m_pParent;
            break;
        }
        return pCategory;
    }
    afx_msg int OnCreate(LPCREATESTRUCT pcs);
    afx_msg void OnDestroy();
    afx_msg void OnDeleteItem(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnItemExpanded(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnDblClick(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnRClick(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnBeginDrag(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnMouseMove(UINT nFlags,CPoint pt);
    afx_msg void OnLButtonUp(UINT nFlags,CPoint pt);
    afx_msg void OnTimer(UINT nIDEvent);
    afx_msg void OnEndLabelEdit(NMHDR* pNMHDR,LRESULT* pResult);

    afx_msg void OnItemExpanding(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnBeginLabelEdit(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnKeyDown(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnGetInfoTip(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnSelChanged(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnDestroyClipboard();
    afx_msg void OnExpand();
    afx_msg void OnOpen();
    afx_msg void OnOpenWindow();
    afx_msg void OnRename();
    afx_msg void OnDelete();
    afx_msg void OnInsertCategory();
    afx_msg void OnInsertRecord();
    afx_msg void OnProperties();
    afx_msg void OnCheckIn();
    afx_msg void OnSubmit();
    afx_msg void OnUndoCheckOut();
    afx_msg void OnGetLatest();
    afx_msg void OnAddToSourceControl();
    afx_msg void OnCheckOut();
    afx_msg void OnSourceControlReserved();
    afx_msg void OnCheckOutForDelete();
    afx_msg void OnHistory();
    afx_msg void OnCut();
    afx_msg void OnCopy();
    afx_msg void OnPaste();
    afx_msg void OnValidate();
    afx_msg void OnSave();
    afx_msg void OnQuickClone();
    afx_msg void OnQuickReference();
    afx_msg void OnUpdateExpand(CCmdUI* pCmdUI);
    afx_msg void OnUpdateOpen(CCmdUI* pCmdUI);
    afx_msg void OnUpdateRename(CCmdUI* pCmdUI);
    afx_msg void OnUpdateDelete(CCmdUI* pCmdUI);
    afx_msg void OnUpdateInsertCategory(CCmdUI* pCmdUI);
    afx_msg void OnUpdateInsertRecord(CCmdUI* pCmdUI);
    afx_msg void OnUpdateProperties(CCmdUI* pCmdUI);
    afx_msg void OnUpdatePendingChanges(CCmdUI* pCmdUI);
    afx_msg void OnUpdateGetLatest(CCmdUI* pCmdUI);
    afx_msg void OnUpdateAddToSourceControl(CCmdUI* pCmdUI);
    afx_msg void OnUpdateCheckOut(CCmdUI* pCmdUI);
    afx_msg void OnUpdateCheckOutForDelete(CCmdUI* pCmdUI);
    afx_msg void OnUpdateHistory(CCmdUI* pCmdUI);
    afx_msg void OnUpdateCopyCut(CCmdUI* pCmdUI);
    afx_msg void OnUpdatePaste(CCmdUI* pCmdUI);
    afx_msg void OnUpdateSave(CCmdUI* pCmdUI);
    afx_msg void OnUpdateQuickCopy(CCmdUI* pCmdUI);

    // What the tree puts into the clipboard, for this process only
    enum { CLIPBOARD_COPY, CLIPBOARD_CUT };
    struct SClipboardData
    {
        CGDBEditTreeView* m_pTree;
        CGDBEditRef* m_pObject;
        int m_nOperation;
        DWORD m_nProcessId;
    };
    // The states of an item in source control
    enum
    {
        ITEM_STATE_UNKNOWN,
        ITEM_STATE_NOT_MANAGED,
        ITEM_STATE_CHECKED_IN,
        ITEM_STATE_CHECKED_OUT,
        ITEM_STATE_OTHER_USER,
        ITEM_STATE_IMPORTED,
        ITEM_STATE_IMPORTED_CHECKED_OUT
    };
    STreeData* GetSelectedData();
    bool UpdateItemImage(CGDBEditCategory* pCategory);
    bool UpdateItemChildren(CGDBEditCategory* pCategory);
    int GetItemState(CGDBEditCategory* pCategory);
    int GetItemState(CGDBEditRecord* pRecord);
    int GetItemSourceState(CGDBEditCategory* pCategory);
    int GetItemSourceState(CGDBEditRecord* pRecord);
    void UpdateItemText(CGDBEditRecord* pRecord,bool bForce);
    void UpdateItemText(CGDBEditCategory* pCategory,bool bForce);
    void GetIconTip(NMTVGETINFOTIP* pTip,STreeData* pData);
    void GetStateTip(NMTVGETINFOTIP* pTip,STreeData* pItemData);
    CMenu* GetRecordMenu(CGDBEditRecord* pRecord);
    CMenu* GetCategoryMenu(CGDBEditCategory* pCategory);
    bool SetClipboardText(const char* szText);
    bool SetClipboardText(const wchar_t* szText);
    bool IsCompatibleClipboardFormat(STreeData* pItemData);
    bool CopyCategory(SClipboardData* pData);
    bool MoveCategory(SClipboardData* pData);
    bool CopyRecord(SClipboardData* pData);
    bool MoveRecord(SClipboardData* pData);

    std::vector<STreeItem> m_Items;
    HTREEITEM m_hRoot;
    HTREEITEM m_hDragItem;
    CImageList* m_pDragImageList;
    bool m_bDrag;
    bool m_bLoading;
    bool m_bUpdating;
    bool m_bDoubleClick;
    UINT m_nRecordClipboardFormat;
    UINT m_nCategoryClipboardFormat;
    CGDBEditRef* m_pCutObject;
    TVHITTESTINFO m_HitTest;    // what the mouse was on, for the tool tip (our name)
    CMenu m_RecordMenu;
    CMenu m_RecordMenuCheckedIn;
    CMenu m_RecordMenuCheckedOut;
    CMenu m_RecordMenuOtherUser;
    CMenu m_RecordMenuNotManaged;
    CMenu m_RecordMenuImported;
    CMenu m_CategoryMenu;
    CMenu m_CategoryMenuCheckedIn;
    CMenu m_CategoryMenuCheckedOut;
    CMenu m_CategoryMenuOtherUser;
    CMenu m_CategoryMenuNotManaged;
    CMenu m_CategoryMenuImported;
public:
    CImageList m_Images,m_StateImages;
    int m_nImages[11];
};
#endif
