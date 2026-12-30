// The value type Boolean in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEBOOLEANVIEW_H__
#define __GDBEDITTYPEBOOLEANVIEW_H__

#include "GDBEditTypeView.h"

class CGDBEditTypeBoolean;
class CGDBEditTypeBooleanValueDlg;

class CGDBEditTypeBooleanView : public IGDBEditTypeView
{
public:
	CGDBEditTypeBooleanView(CGDBEditTypeBoolean* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeBooleanView();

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
	CGDBEditTypeBoolean* GetBooleanType() const { return (CGDBEditTypeBoolean*)m_pParentType; }

private:
	CGDBEditTypeBooleanValueDlg*	m_pValueDlg;
};

#endif
