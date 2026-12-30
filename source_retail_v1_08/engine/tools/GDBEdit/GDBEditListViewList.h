// Attribute list; member names recovered from the asserts or reconstructed.
#ifndef __GDBEDITLISTVIEWLIST_H__
#define __GDBEDITLISTVIEWLIST_H__
#include <vector>
#include "GDISurface.h"
#include "GDBEditTypeView.h"
class CGDBEditListViewHeader;

class SListViewRef
{
public:
    SListViewRef(IGDBEditTypeView* pView = NULL, int nIndex = 0);
    SListViewRef(const SListViewRef& Other);
    virtual ~SListViewRef();
    SListViewRef& operator=(const SListViewRef& Other);
    void Term();
    IGDBEditTypeView* GetView() const { return m_pView; }
    IGDBEditTypeView* m_pView;
    int m_nIndex;
};

inline void SListViewRef::Term()
{
    if(m_pView)
    {
        m_pView->Release();
        m_pView = NULL;
    }
}
inline SListViewRef& SListViewRef::operator=(const SListViewRef& Other)
{
    Term();
    m_pView = Other.m_pView;
    m_nIndex = Other.m_nIndex;
    if(m_pView)
        m_pView->AddRef();
    return *this;
}
inline SListViewRef::SListViewRef(IGDBEditTypeView* pView, int nIndex)
{
    m_pView = pView;
    m_nIndex = nIndex;
    if(m_pView)
        m_pView->AddRef();
}
inline SListViewRef::SListViewRef(const SListViewRef& Other) : m_pView(NULL)
{
    *this = Other;
}
inline SListViewRef::~SListViewRef()
{
    Term();
}

struct SListViewItem
{
    SListViewItem(IGDBEditTypeView* pView, int nIndex);
    SListViewItem(const SListViewItem& Other);
    virtual ~SListViewItem() {}
    SListViewItem& operator=(const SListViewItem& Other);
    SListViewRef m_View;
    int m_nHeight;
    DWORD m_dwFlags;
};

class CGDBEditListView;
class CGDBEditListViewList : public CWnd
{
    friend class CGDBEditListView;
    DECLARE_DYNAMIC(CGDBEditListViewList)
    DECLARE_MESSAGE_MAP()
public:
    CGDBEditListViewList();
    virtual ~CGDBEditListViewList();
    bool SetHeader(CGDBEditListViewHeader* pHeader);
    bool SetScrollBar(CScrollBar* pScrollBar);
    IGDBEditTypeView* GetAttribute(int iIndex);
    int FindAttribute(IGDBEditTypeView* pView);
    bool AddItem(IGDBEditTypeView* pView);
    bool InsertItem(IGDBEditTypeView* pView, int iIndex);
    bool RemoveView(IGDBEditTypeView* pView);
    void MeasureAttribute(int iIndex);
    void MeasureAttribute(IGDBEditTypeView* pView);
    bool OnViewResult(int nResult, IGDBEditTypeView* pView);
    void BeginEdit(int nChar);
    void EndEdit(bool bClearSelection, bool bUnused);
    bool Sort(GDBEditCompareViewsFn pFn, uint32 n1, uint32 n2);
    int GetAttributeCount();
    int GetSelected() const { return m_nSelectedItem; }    // (the name is ours)
    afx_msg void UpdateSelectedView();
    bool MakeSelectionVisible();
    LRESULT OnCallWndProc(int nCode, WPARAM wParam, LPARAM lParam);
    LRESULT OnMouseProc(int nCode, WPARAM wParam, LPARAM lParam);
    int GetItemRect(int iIndex, LPRECT prcItem);
    int HitTest(CPoint pt);
    void MakeRectVisible(LPRECT prcArea);
    void UpdateScrollBar();
    void SetSelection(int iIndex);
    void DeleteAttribute(int iIndex);
    void DeleteAll();
    BOOL TranslateMessage(MSG* pMsg);
    void DrawSingleAttribute(int iIndex, DRAWITEMSTRUCT* pDraw);
    void UpdateHelp();
    // The windows outside the list that belong to it: a click in them does not end the editing. (The names are ours.)
    void AddEditWindow(CWnd* pWnd)
    {
        if(std::find(m_aEditWindows.begin(),m_aEditWindows.end(),pWnd) == m_aEditWindows.end())
            m_aEditWindows.push_back(pWnd);
    }
    void RemoveEditWindow(CWnd* pWnd)
    {
        std::vector<CWnd*>::iterator it = std::find(m_aEditWindows.begin(),m_aEditWindows.end(),pWnd);
        if(it != m_aEditWindows.end())
            m_aEditWindows.erase(it);
    }
    static CString m_sClassName;

public:
    CGDBEditListViewHeader* m_pHeader;
    CScrollBar* m_pScrollBar;
    IGDBEditTypeView* m_pSelectedView;
    int m_nScroll;
    int m_nMaxScroll;
    int m_nSelectedColumn;
    std::vector<SListViewItem> m_AttribList;
    std::vector<CWnd*> m_aEditWindows;    // windows outside the list that belong to it
    int m_nSelectedItem;
    CGDISurface m_Surface;
    bool m_bInMenu;          // the mouse messages are ignored
    bool m_bDropDownOpen;    // the hooks do not end the editing

protected:
    bool IsForeignWindow(HWND hWnd);
    void ShowValueMenu(int iIndex);
    void ShowItemMenu(int iIndex);
    int AddAttribute(IGDBEditTypeView* pView);
    int InsertAttribute(int iIndex, IGDBEditTypeView* pView);
    BOOL OnKey(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg int OnCreate(LPCREATESTRUCT pcs);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType,int cx,int cy);
    afx_msg void OnVScroll(UINT nCode,UINT nPos,CScrollBar* pScrollBar);
    afx_msg BOOL OnMouseWheel(UINT nFlags,short zDelta,CPoint pt);
    afx_msg void OnLButtonDown(UINT nFlags,CPoint pt);
    afx_msg void OnRButtonDown(UINT nFlags,CPoint pt);
    afx_msg void OnLButtonDblClk(UINT nFlags,CPoint pt);
    afx_msg void OnSetFocus(CWnd* pWnd);
    afx_msg void OnKillFocus(CWnd* pWnd);
};
#endif
