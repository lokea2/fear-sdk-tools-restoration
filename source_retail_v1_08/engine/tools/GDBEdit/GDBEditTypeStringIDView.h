// The value type StringID in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPESTRINGIDVIEW_H__
#define __GDBEDITTYPESTRINGIDVIEW_H__

#include "GDBEditTypeView.h"

class CGDBEditTypeStringID;
class CGDBEditTypeStringIDValueDlg;

class CGDBEditTypeStringIDView : public IGDBEditTypeView
{
public:
	CGDBEditTypeStringIDView(CGDBEditTypeStringID* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeStringIDView();

	virtual const wchar_t*	GetTypeText() const { return m_pParentType->GetDisplayTypeName(); }
	virtual CWnd*			GetValueDlg() const;
	virtual int				GetCollapsedHeight();
	virtual int				GetExpandedHeight();
	virtual void			OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual int				DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int				MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList);
	virtual int				BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem);
	virtual int				EndEdit(CGDBEditListViewList* pList);
	virtual int				OnKeyDown(uint32 nChar, uint32 nRepCnt, uint32 nFlags, CGDBEditListViewList* pList);

protected:
	int		DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList);
	int		DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc);
	CGDBEditTypeStringID* GetStringIDType() const { return (CGDBEditTypeStringID*)m_pParentType; }

private:
	CGDBEditTypeStringIDValueDlg*	m_pValueDlg;
};

#endif
