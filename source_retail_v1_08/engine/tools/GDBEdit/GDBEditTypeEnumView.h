// The value type String in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEENUMVIEW_H__
#define __GDBEDITTYPEENUMVIEW_H__

#include "GDBEditTypeView.h"

class CGDBEditTypeEnum;
class CGDBEditTypeEnumValueDlg;

class CGDBEditTypeEnumView : public IGDBEditTypeView
{
public:
	CGDBEditTypeEnumView(CGDBEditTypeEnum* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeEnumView();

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
	CGDBEditTypeEnum* GetEnumType() const { return (CGDBEditTypeEnum*)m_pParentType; }

private:
	CGDBEditTypeEnumValueDlg*	m_pValueDlg;
};

#endif
