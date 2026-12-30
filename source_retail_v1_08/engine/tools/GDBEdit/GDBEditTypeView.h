// How an attribute is shown and edited in the list. (IGDBEditTypeView, GetSubItemRect, BeginDrawValue, GetExpandedHeight,
// DrawItem_Expanded and m_pParentType are the authors' names, from the asserts; the rest is ours.)
#ifndef __GDBEDITTYPEVIEW_H__
#define __GDBEDITTYPEVIEW_H__

#include <string>
#include "GDBEditType.h"

class CGDBEditListViewList;
class SListViewRef;

typedef int (*GDBEditCompareViewsFn)(const SListViewRef& A, const SListViewRef& B, uint32 n1, uint32 n2);

// Compares two views for sorting (our name)

// What the list passes to the views for drawing
struct SDrawItem : public DRAWITEMSTRUCT
{
	enum { FLAG_NO_ICON = 1 };
	SDrawItem() : m_dwFlags(0) { memset((DRAWITEMSTRUCT*)this, 0, sizeof(DRAWITEMSTRUCT)); }
	uint32	m_dwFlags;
};

class IGDBEditTypeView : public CGDBEditRef
{
public:
	// Values of m_nSelected besides an index
	enum { ITEM_NONE = -1, ITEM_ADD = -2 };
	enum { FLAG_EXPANDED = 1 };

	// What a click or a key did
	enum { RESULT_NONE = 0, RESULT_RESIZED = 1, RESULT_EDITING = 2, RESULT_CHANGED = 3, RESULT_DIALOG = 4, RESULT_REDRAW = 5 };
	// The actions of GetUndoText
	enum { ACTION_ADD, ACTION_MODIFY, ACTION_DELETE };

	IGDBEditTypeView(CGDBEditType* pParentType);
	virtual ~IGDBEditTypeView();

	virtual void			DrawAddLine(SDrawItem* pDraw, CRect rc, CGDBEditListViewList* pList);
	virtual bool			DrawItemNumber(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect& rc);
	virtual void			DrawItemBackground(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc);
	virtual int				GetSelected() const { return m_nSelected; }
	virtual int				SetSelected(int nItem) { return m_nSelected = nItem; }
	virtual void			ClearSelected() { m_nSelected = ITEM_NONE; }
	virtual bool			SelectNext();
	virtual bool			SelectPrev();
	virtual CGDBEditType*	GetSelectedAttribute() const { return m_pParentType; }
	virtual void			AdjustEditRect(CRect& rc);
	virtual const wchar_t*	GetTypeText() const = 0;
	virtual CWnd*			GetValueDlg() const = 0;
	virtual int				GetCollapsedHeight();
	virtual int				GetExpandedHeight();
	virtual void			MoveValueDlg(CRect rc, CRect rcList)
	{
		CWnd* pWnd = GetValueDlg();
		if (pWnd)
			pWnd->SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	}
	virtual void			OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual int				HitTest(CPoint pt, CRect rc);
	virtual CRect			GetSubItemRect(CRect rc, int nItem);
	virtual int				DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int				DrawItemFrame(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int				MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList);
	virtual int				OnKeyDown(uint32 nChar, uint32 nRepCnt, uint32 nFlags, CGDBEditListViewList* pList);
	virtual int				OnLButtonDown(CPoint pt, CRect rc, CGDBEditListViewList* pList);
	virtual int				OnRButtonDown(CPoint pt, CRect rc, CGDBEditListViewList* pList);
	virtual int				OnLButtonDblClk(CPoint pt, CRect rc, CGDBEditListViewList* pList);
	virtual int				BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem) = 0;
	virtual int				EndEdit(CGDBEditListViewList* pList) = 0;
	virtual bool			CanEdit()
	{
		if (!GetParentType())
			return false;
		return GetParentType()->CanEdit();
	}
	virtual void			GetUndoText(std::wstring& sText, uint32 nValue, int nAction);
	virtual int				BeginDrawValue(HDC hDC, uint32 nValue);
	virtual BOOL			EndDrawValue(HDC hDC, int nSaved) { return ::RestoreDC(hDC, nSaved); }
	virtual void			SkipItemNumber(CRect& rc) { rc.left += 22; }
	virtual bool			SortChildren(GDBEditCompareViewsFn pFn, uint32 n1, uint32 n2) { return true; }

	bool					IsExpanded() const { return (m_dwFlags & FLAG_EXPANDED) == FLAG_EXPANDED; }
	void					SetExpanded(bool bExpanded)
	{
		if (!bExpanded)
		{
			m_dwFlags &= ~FLAG_EXPANDED;
			SetSelected(ITEM_NONE);
		}
		else
			m_dwFlags |= FLAG_EXPANDED;
	}
	CGDBEditType*			GetParentType() const { return m_pParentType; }	// the authors' name (assert)
	CGDBEditListViewList*	GetList() const { return m_pList; }

protected:
	int		DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc);
	void	DrawColumns(SDrawItem* pDraw, CRect rc, CGDBEditListViewList* pList);
	int		DrawItem_Collapsed(SDrawItem* pDraw, CGDBEditListViewList* pList);
	int		DrawItem_ExpandedHeader(SDrawItem* pDraw, CGDBEditListViewList* pList);
	void	DrawBuildLine(SDrawItem* pDraw, CRect rc, CGDBEditListViewList* pList);
	bool	IsFirstBuild();
	bool	IsLastBuild();
	int		GetDeleteState();

public:
	bool	SetPlaceHolder(bool bSet);
	bool	SetTodo(bool bSet);
	bool	SetOverride(bool bSet);
	bool	SetInherited(bool bSet);
	void	SetLocked(bool bLock, bool bAsk);
	CPoint	GetClickPoint() const { return m_ptClick; }		// our name

protected:
	bool	OnClickColumn(CPoint pt, CRect rc, CGDBEditListViewList* pList);
	int		OnClick(CPoint pt, CRect rc, CGDBEditListViewList* pList);

public:
	uint32					m_dwFlags;
	CGDBEditType*			m_pParentType;
	CGDBEditListViewList*	m_pList;
	int						m_nSelected;
	int						m_nEditing;
	CPoint					m_ptClick;
};

#endif
