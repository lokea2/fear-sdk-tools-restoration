// The value type Struct in the list. (File, class, CreateViews, UpdateView, DrawItem_Expanded and GetSelectedAttribute are the
// authors' names; the rest is ours.)
#ifndef __GDBEDITTYPESTRUCTVIEW_H__
#define __GDBEDITTYPESTRUCTVIEW_H__

#include "GDBEditTypeStruct.h"
#include "GDBEditTypeView.h"
#include "GDBEditListViewList.h"

class CGDBEditListView;

// A child view of the list. (The destructor of the reference is called without its table in the exe: it is a member.)
struct SStructChildView
{
	SStructChildView(IGDBEditTypeView* pView, int nIndex) : m_View(pView, nIndex) {}
	IGDBEditTypeView* GetView() const { return m_View.GetView(); }

	SListViewRef	m_View;
};

class CGDBEditTypeStructView : public IGDBEditTypeView
{
public:
	typedef std::vector<SStructChildView>	TViewList;

	CGDBEditTypeStructView(CGDBEditTypeStruct* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeStructView();
	virtual int GetCollapsedHeight();
	virtual int MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList);
	virtual int OnKeyDown(uint32 nChar, uint32 nRepCnt, uint32 nFlags, CGDBEditListViewList* pList);

	virtual void			DrawAddLine(SDrawItem* pDraw, CRect rc, CGDBEditListViewList* pList);
	virtual bool			DrawItemNumber(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect& rc);
	virtual void			ClearSelected();
	virtual bool			SelectNext();
	virtual bool			SelectPrev();
	virtual CGDBEditType*	GetSelectedAttribute() const;
	virtual void			AdjustEditRect(CRect& rc);
	virtual const wchar_t*	GetTypeText() const { return m_pParentType->GetDisplayTypeName(); }
	virtual CWnd*			GetValueDlg() const { return NULL; }
	virtual int				GetExpandedHeight();
	virtual void			OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual int				HitTest(CPoint pt, CRect rc);
	virtual CRect			GetSubItemRect(CRect rc, int nItem);
	virtual int				DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int				OnLButtonDown(CPoint pt, CRect rc, CGDBEditListViewList* pList);
	virtual int				OnRButtonDown(CPoint pt, CRect rc, CGDBEditListViewList* pList);
	virtual int				OnLButtonDblClk(CPoint pt, CRect rc, CGDBEditListViewList* pList);
	virtual int				BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem);
	virtual int				EndEdit(CGDBEditListViewList* pList);
	virtual bool			CanEdit();
	virtual bool			SortChildren(GDBEditCompareViewsFn pFn, uint32 n1, uint32 n2);
	virtual int				GetValueHeight(uint32 nValue, uint32 nChild);

	int		GetSelectedChild() const { return m_nSelectedChild; }
	void	CreateViews();
	void	DeleteViews();

protected:
	bool	UpdateView(CGDBEditListView* pListView);
	bool	CheckViews();
	int		DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList);
	int		DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nValue, CRect rc);
	uint32	HitTestValue(CPoint pt, CRect rc);
	bool	SelectAt(CPoint pt, const CRect& rc, CGDBEditListViewList* pList, int& nResult);
	bool	GetChildRect(int nChild, CRect& rc, bool bSkipNumber);

private:
	int						m_nSelectedChild;
	std::vector<TViewList*>	m_aValues;
};

#endif
