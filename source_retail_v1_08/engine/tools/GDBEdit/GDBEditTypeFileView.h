// The value type File in the list. (File, class, GetExpandedHeight and DrawItem_Expanded are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEFILEVIEW_H__
#define __GDBEDITTYPEFILEVIEW_H__

#include "GDBEditTypeView.h"
#include "GDBEditTypeFileSelectDlg.h"

class CGDBEditTypeFile;
class CGDBEditTypeFileValueDlg;

class CGDBEditTypeFileView : public IGDBEditTypeView
{
public:
	CGDBEditTypeFileView(CGDBEditTypeFile* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeFileView();
	virtual int GetCollapsedHeight();
	virtual void OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual int MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList);

	virtual const wchar_t*	GetTypeText() const { return m_pParentType->GetDisplayTypeName(); }
	virtual CWnd*			GetValueDlg() const;
	virtual int				GetExpandedHeight();
	virtual int				DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int				OnKeyDown(uint32 nChar, uint32 nRepCnt, uint32 nFlags, CGDBEditListViewList* pList);
	virtual int				BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem);
	virtual int				EndEdit(CGDBEditListViewList* pList);

protected:
	int		DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList);
	int		DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc);
	CGDBEditTypeFile* GetFileType() const { return (CGDBEditTypeFile*)m_pParentType; }

private:
	CGDBEditTypeFileSelectDlg m_SelectDlg;
	CGDBEditTypeFileValueDlg*	m_pValueDlg;
};

#endif
