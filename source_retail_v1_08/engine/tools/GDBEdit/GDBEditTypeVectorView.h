// The value type Vector in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEVECTORVIEW_H__
#define __GDBEDITTYPEVECTORVIEW_H__

#include "GDBEditTypeView.h"

class CGDBEditTypeVector;
class CGDBEditTypeVectorValueDlg;

class CGDBEditTypeVectorView : public IGDBEditTypeView
{
public:
	CGDBEditTypeVectorView(CGDBEditTypeVector* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeVectorView();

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
	CGDBEditTypeVector* GetVectorType() const { return (CGDBEditTypeVector*)m_pParentType; }

private:
	CGDBEditTypeVectorValueDlg*	m_pValueDlg;

public:
	int m_nEditChar;
};

#endif
