#ifndef AFX_SEQUENCERWND_H__2CDEAF84_9394_11D2_9B4C_0060971BDAD8__INCLUDED_
#define AFX_SEQUENCERWND_H__2CDEAF84_9394_11D2_9B4C_0060971BDAD8__INCLUDED_

// CSequencerWnd window
class CSequencerWnd : public CWnd
{
public:
	CSequencerWnd();
	virtual ~CSequencerWnd();

protected:
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	DECLARE_MESSAGE_MAP()

private:
	// Member names are inferred from the splitter behavior.
	bool m_bCollapsed;
	bool m_bTracking;
	bool m_bDragging;
	CPoint m_ptAnchor;
	CBitmap m_Band;
	CBitmap m_Grip;
	CBitmap m_Fill;
};

#endif
