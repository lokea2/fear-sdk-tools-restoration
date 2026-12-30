// The right pane: the attributes of the selected record. (File and class name are the authors'; the members are ours.)
#ifndef __GDBEDITLISTVIEW_H__
#define __GDBEDITLISTVIEW_H__

#include "GDBEditListViewHeader.h"
#include "GDBEditListViewList.h"

class IGDBEditTypeView;

class CMainFrame;
class CGDBEditDoc;
class CGDBEditListView : public CView
{
    friend class CMainFrame;
    DECLARE_DYNCREATE(CGDBEditListView)
    DECLARE_MESSAGE_MAP()
public:
    CGDBEditListView();
    virtual ~CGDBEditListView();
    CGDBEditDoc* GetDocument() const { return reinterpret_cast<CGDBEditDoc*>(m_pDocument); }
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    virtual void OnInitialUpdate();
    virtual void OnDraw(CDC* pDC);
    virtual void OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);
    bool CreateHeader();
    bool CreateList();
    bool CreateScrollBar();
    afx_msg int OnCreate(LPCREATESTRUCT pcs);
    afx_msg void OnSize(UINT nType,int cx,int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnVScroll(UINT nCode,UINT nPos,CScrollBar* pScrollBar);
    afx_msg LRESULT OnColumnClick(WPARAM wParam,LPARAM lParam);
    afx_msg void OnNcCalcSize(BOOL bCalcValidRects,NCCALCSIZE_PARAMS* pParams);
    afx_msg void OnDestroy();
    afx_msg void OnMoveValueUp();
    afx_msg void OnMoveValueDown();
    afx_msg void OnEdit();
    afx_msg void OnCollapseAll();
    afx_msg void OnExpandAll();
    afx_msg void OnExpand();
    afx_msg void OnCollapse();
    afx_msg void OnProperties();
    afx_msg void OnDeleteValue();
    afx_msg void OnLock();
    afx_msg void OnPlaceHolder();
    afx_msg void OnTodo();
    afx_msg void OnInherit();
    afx_msg void OnOverride();
    afx_msg void OnDeferDelete();
    afx_msg void OnDeferDeprecate();
    afx_msg void OnDeleteImmediately();
    afx_msg void OnUpdateMoveValueUp(CCmdUI* pCmdUI);
    afx_msg void OnUpdateMoveValueDown(CCmdUI* pCmdUI);
    afx_msg void OnUpdateEdit(CCmdUI* pCmdUI);
    afx_msg void OnUpdateExpandAll(CCmdUI* pCmdUI);
    afx_msg void OnUpdateExpand(CCmdUI* pCmdUI);
    afx_msg void OnUpdateProperties(CCmdUI* pCmdUI);
    afx_msg void OnUpdateDeleteValue(CCmdUI* pCmdUI);
    afx_msg void OnUpdateLock(CCmdUI* pCmdUI);
    afx_msg void OnUpdatePlaceHolder(CCmdUI* pCmdUI);
    afx_msg void OnUpdateTodo(CCmdUI* pCmdUI);
    afx_msg void OnUpdateInherit(CCmdUI* pCmdUI);
    afx_msg void OnUpdateOverride(CCmdUI* pCmdUI);
    afx_msg void OnUpdateDefer(CCmdUI* pCmdUI);
	enum { FLAG_EDITING = 1 };

	bool	IsEditing() const { return (m_dwFlags & FLAG_EDITING) == FLAG_EDITING; }
	bool	IsEditing(const IGDBEditTypeView* pView) const { return (m_dwFlags & FLAG_EDITING) && m_pEditView == pView; }

public:
	uint32				m_dwFlags;
	IGDBEditTypeView*	m_pEditView;
	uint32				m_dwSort;
	CGDBEditListViewHeader	m_Header;
	CGDBEditListViewList	m_List;
    CScrollBar m_ScrollBar;
};

#endif
