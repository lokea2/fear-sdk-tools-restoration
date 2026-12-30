// CMainFrameDropTarget: opens an archive that is dropped on the main window
#ifndef __MAINFRAMEDROPTARGET_H__
#define __MAINFRAMEDROPTARGET_H__

#include <afxole.h>
#include <atlbase.h>
#include <shlobj.h>

class CMainFrameDropTarget : public COleDropTarget
{
	DECLARE_DYNAMIC(CMainFrameDropTarget)

public:
	CMainFrameDropTarget();
	virtual ~CMainFrameDropTarget();

	virtual DROPEFFECT	OnDragEnter(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	virtual DROPEFFECT	OnDragOver(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	virtual BOOL		OnDrop(CWnd* pWnd, COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point);
	virtual void		OnDragLeave(CWnd* pWnd);

protected:
	DECLARE_MESSAGE_MAP()

	DROPEFFECT	GetDropEffect(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);

	CComPtr<IDropTargetHelper>	m_pDropTargetHelper;
};

#endif
