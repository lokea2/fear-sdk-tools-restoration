// The value type Float in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEFLOATVIEW_H__
#define __GDBEDITTYPEFLOATVIEW_H__

#include "GDBEditTypeView.h"

class CGDBEditTypeFloat;
class CGDBEditTypeFloatValueDlg;

class CGDBEditTypeFloatView : public IGDBEditTypeView
{
public:
	CGDBEditTypeFloatView(CGDBEditTypeFloat* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeFloatView();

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
	CGDBEditTypeFloat* GetFloatType() const { return (CGDBEditTypeFloat*)m_pParentType; }

private:
	CGDBEditTypeFloatValueDlg*	m_pValueDlg;
};

#endif
