#ifndef __GDBEDITTYPECOLORVIEW_H__
#define __GDBEDITTYPECOLORVIEW_H__

#include "GDBEditTypeView.h"
#include "MPColorDialog.h"

class CGDBEditTypeColor;

class CGDBEditTypeColorView : public IGDBEditTypeView
{
public:
	CGDBEditTypeColorView(CGDBEditTypeColor* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeColorView();
	virtual void OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual const wchar_t* GetTypeText() const;
	virtual CWnd* GetValueDlg() const { return NULL; }
	virtual int GetCollapsedHeight();
	virtual int GetExpandedHeight();
	virtual int DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList);
	virtual int BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem);
	virtual int EndEdit(CGDBEditListViewList* pList);
protected:
	int DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList);
	int DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc);
private:
	int m_nColorEditing;
	CMPColor m_Color;
};

#endif
