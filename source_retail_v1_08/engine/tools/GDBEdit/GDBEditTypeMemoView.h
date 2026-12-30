// The value type Memo in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEMEMOVIEW_H__
#define __GDBEDITTYPEMEMOVIEW_H__

#include "GDBEditTypeView.h"

class CGDBEditTypeMemo;
class CGDBEditTypeMemoValueDlg;

class CGDBEditTypeMemoView : public IGDBEditTypeView
{
public:
	CGDBEditTypeMemoView(CGDBEditTypeMemo* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeMemoView();

	virtual const wchar_t*	GetTypeText() const { return m_pParentType->GetDisplayTypeName(); }
	virtual CWnd*			GetValueDlg() const;
	virtual int				GetCollapsedHeight();
	virtual int				GetExpandedHeight();
	virtual CRect			GetSubItemRect(CRect rc, int iItem);
	virtual void			OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual int				DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int				MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList);
	virtual int				BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem);
	virtual int				EndEdit(CGDBEditListViewList* pList);

protected:
	int		GetItemHeight(int iItem);
	int		DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList);
	int		DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc);
	CGDBEditTypeMemo* GetMemoType() const { return (CGDBEditTypeMemo*)m_pParentType; }

private:
	CGDBEditTypeMemoValueDlg*	m_pValueDlg;
};

#endif
