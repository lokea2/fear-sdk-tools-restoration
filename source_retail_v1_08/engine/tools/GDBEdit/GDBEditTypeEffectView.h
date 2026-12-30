// The value type Effect in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEEFFECTVIEW_H__
#define __GDBEDITTYPEEFFECTVIEW_H__

#include "GDBEditTypeView.h"

class CGDBEditTypeEffect;
class CGDBEditTypeEffectValueDlg;

class CGDBEditTypeEffectView : public IGDBEditTypeView
{
public:
	CGDBEditTypeEffectView(CGDBEditTypeEffect* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeEffectView();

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
	CGDBEditTypeEffect* GetEffectType() const { return (CGDBEditTypeEffect*)m_pParentType; }

private:
	CGDBEditTypeEffectValueDlg*	m_pValueDlg;
};

#endif
