#include "stdafx.h"
#include "ArchiveListViewDropSource.h"

IMPLEMENT_DYNAMIC(CArchiveListViewDropSource, COleDropSource)

BEGIN_MESSAGE_MAP(CArchiveListViewDropSource, COleDropSource)
END_MESSAGE_MAP()

CArchiveListViewDropSource::CArchiveListViewDropSource(CArchiveListView* pView)
{
	m_pView = pView;
}

CArchiveListViewDropSource::~CArchiveListViewDropSource()
{
}

BOOL CArchiveListViewDropSource::OnBeginDrag(CWnd* pWnd)
{
	return COleDropSource::OnBeginDrag(pWnd);
}

SCODE CArchiveListViewDropSource::QueryContinueDrag(BOOL bEscapePressed, DWORD dwKeyState)
{
	return COleDropSource::QueryContinueDrag(bEscapePressed, dwKeyState);
}

SCODE CArchiveListViewDropSource::GiveFeedback(DROPEFFECT dropEffect)
{
	return COleDropSource::GiveFeedback(dropEffect);
}
