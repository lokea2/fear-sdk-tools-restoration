#ifndef __GDBEDITTYPERECORDLINKVIEW_H__
#define __GDBEDITTYPERECORDLINKVIEW_H__

#include "GDBEditTypeView.h"
#include "GDBEditTypeRecordLinkSelectDlg.h"

class CGDBEditTypeRecordLink;
class CGDBEditRecord;

class CGDBEditTypeRecordLinkView : public IGDBEditTypeView
{
public:
	CGDBEditTypeRecordLinkView(CGDBEditTypeRecordLink* pParentType, CGDBEditListViewList* pList);
	virtual ~CGDBEditTypeRecordLinkView();
	virtual void OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual const wchar_t* GetTypeText() const;
	virtual CWnd* GetValueDlg() const;
	virtual int GetCollapsedHeight();
	virtual int GetExpandedHeight();
	virtual int DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList);
	virtual int MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList);
	virtual int BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem);
	virtual int EndEdit(CGDBEditListViewList* pList);
	CGDBEditTypeRecordLink* GetLink() const { return (CGDBEditTypeRecordLink*)m_pParentType; }
	void SetSelectedRecord(CGDBEditRecord* pRecord);
protected:
	int DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList);
	int DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc);
private:
	CGDBEditTypeRecordLinkSelectDlg	m_SelectDlg;	// the buttons "open" and "browse" of the selected value
	CDialog*						m_pValueDlg;	// never created
};

#endif
