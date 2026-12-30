// A toolbar with the dotted gripper of the editor. (Class name reconstructed.)
#ifndef __DEDITTOOLBAR_H__
#define __DEDITTOOLBAR_H__

class CDEditToolbar : public CToolBar
{
	DECLARE_DYNAMIC(CDEditToolbar)

public:
	CDEditToolbar();
	virtual ~CDEditToolbar();

	// The bars on the edges of the frame tell how this one is docked
	BOOL	IsHorzDocked()
	{
		int nParentID = GetParent()->GetDlgCtrlID();
		return (nParentID == AFX_IDW_DOCKBAR_TOP) || (nParentID == AFX_IDW_DOCKBAR_BOTTOM);
	}
	BOOL	IsVertDocked()
	{
		int nParentID = GetParent()->GetDlgCtrlID();
		return (nParentID == AFX_IDW_DOCKBAR_LEFT) || (nParentID == AFX_IDW_DOCKBAR_RIGHT);
	}

	virtual void DrawBorders(CDC* pDC, CRect& rect);
	virtual void DrawGripper(CDC* pDC, const CRect& rect);

protected:
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	DECLARE_MESSAGE_MAP()

	// The area where the bar can be dragged
	CRect	m_rcGripper;
};

#endif // __DEDITTOOLBAR_H__
