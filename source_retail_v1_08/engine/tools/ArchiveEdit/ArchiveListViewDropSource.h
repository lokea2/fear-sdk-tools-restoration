#ifndef __ARCHIVELISTVIEWDROPSOURCE_H__
#define __ARCHIVELISTVIEWDROPSOURCE_H__

#include <afxole.h>

class CArchiveListView;

class CArchiveListViewDropSource : public COleDropSource
{
	DECLARE_DYNAMIC(CArchiveListViewDropSource)

public:
	CArchiveListViewDropSource(CArchiveListView* pView);
	virtual ~CArchiveListViewDropSource();

	virtual BOOL	OnBeginDrag(CWnd* pWnd);
	virtual SCODE	QueryContinueDrag(BOOL bEscapePressed, DWORD dwKeyState);
	virtual SCODE	GiveFeedback(DROPEFFECT dropEffect);

protected:
	DECLARE_MESSAGE_MAP()

	CArchiveListView*	m_pView;

public:
	// where the drag began; the list sets and reads them
	CPoint	m_ptDragScreen;
	CPoint	m_ptDrag;
};

#endif
