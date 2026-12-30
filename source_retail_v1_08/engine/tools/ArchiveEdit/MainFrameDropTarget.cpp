#include "stdafx.h"
#include "MainFrameDropTarget.h"
#include "resourceextensions.h"

IMPLEMENT_DYNAMIC(CMainFrameDropTarget, COleDropTarget)

BEGIN_MESSAGE_MAP(CMainFrameDropTarget, COleDropTarget)
END_MESSAGE_MAP()

CMainFrameDropTarget::CMainFrameDropTarget()
{
	CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC_SERVER, IID_IDropTargetHelper, (void**)&m_pDropTargetHelper);
}

CMainFrameDropTarget::~CMainFrameDropTarget()
{
}

BOOL CMainFrameDropTarget::OnDrop(CWnd* pWnd, COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point)
{
	if(m_pDropTargetHelper)
	{
		POINT Point = point;
		m_pDropTargetHelper->Drop(pDataObject->GetIDataObject(FALSE), &Point, dropEffect);
	}

	if(!pDataObject->IsDataAvailable(CF_HDROP))
		return FALSE;

	HDROP hDrop = (HDROP)pDataObject->GetGlobalData(CF_HDROP);
	if(!hDrop)
		return FALSE;

	if(DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0) != 1)
		return FALSE;

	TCHAR szFile[1024];
	DragQueryFile(hDrop, 0, szFile, LTARRAYSIZE(szFile));
	DragFinish(hDrop);

	if(!CResExtUtil::IsFileOfType(szFile, RESEXT_UNICODE(RESEXT_ARCHIVE)))
		return FALSE;

	if(pWnd)
	{
		CDocument* pDoc = ((CFrameWnd*)pWnd)->GetActiveDocument();
		if(pDoc)
		{
			pDoc->OnOpenDocument(szFile);
			return TRUE;
		}
	}

	return FALSE;
}

DROPEFFECT CMainFrameDropTarget::GetDropEffect(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	if(pDataObject->IsDataAvailable(CF_HDROP))
	{
		HDROP hDrop = (HDROP)pDataObject->GetGlobalData(CF_HDROP);
		if(hDrop)
		{
			if(DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0) != 1)
				return DROPEFFECT_NONE;

			TCHAR szFile[1024];
			DragQueryFile(hDrop, 0, szFile, LTARRAYSIZE(szFile));
			DragFinish(hDrop);

			return CResExtUtil::IsFileOfType(szFile, RESEXT_UNICODE(RESEXT_ARCHIVE)) ? DROPEFFECT_COPY : DROPEFFECT_NONE;
		}
	}

	return DROPEFFECT_NONE;
}

DROPEFFECT CMainFrameDropTarget::OnDragEnter(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	DROPEFFECT dropEffect = GetDropEffect(pDataObject, dwKeyState, point);
	if(m_pDropTargetHelper)
	{
		POINT Point = point;
		m_pDropTargetHelper->DragEnter(pWnd->GetSafeHwnd(), pDataObject->GetIDataObject(FALSE), &Point, dropEffect);
	}

	return dropEffect;
}

DROPEFFECT CMainFrameDropTarget::OnDragOver(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	DROPEFFECT dropEffect = GetDropEffect(pDataObject, dwKeyState, point);
	if(m_pDropTargetHelper)
	{
		POINT Point = point;
		m_pDropTargetHelper->DragOver(&Point, dropEffect);
	}

	return dropEffect;
}

void CMainFrameDropTarget::OnDragLeave(CWnd* pWnd)
{
	if(m_pDropTargetHelper)
		m_pDropTargetHelper->DragLeave();
}
