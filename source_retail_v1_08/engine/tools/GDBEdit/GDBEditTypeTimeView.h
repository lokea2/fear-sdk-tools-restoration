// The value type Vector in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPETIMEVIEW_H__
#define __GDBEDITTYPETIMEVIEW_H__

#include "GDBEditTypeView.h"

class CGDBEditTypeTime;
class CGDBEditTypeTimeValueDlg;

class CGDBEditTypeTimeView : public IGDBEditTypeView
{
public:
	CGDBEditTypeTimeView(CGDBEditTypeTime* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeTimeView();

	virtual const wchar_t*	GetTypeText() const { return m_pParentType->GetDisplayTypeName(); }
	virtual CWnd*			GetValueDlg() const;
	virtual int				GetCollapsedHeight();
	virtual int				GetExpandedHeight();
	virtual void			OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual int				DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int				MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList);
	virtual int				BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem);
	virtual int				EndEdit(CGDBEditListViewList* pList);

protected:
	int		DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList);
	int		DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc);
	CGDBEditTypeTime* GetTimeType() const { return (CGDBEditTypeTime*)m_pParentType; }

private:
	CGDBEditTypeTimeValueDlg*	m_pValueDlg;

public:
	int m_nEditChar;
};

#endif
