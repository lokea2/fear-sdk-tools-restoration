//------------------------------------------------------------------
// MPFrameFormView.h
//
// A form view whose controls are arranged in frames
// (the names of the members and of some functions are ours, like in MPFrameDialog.h)
//------------------------------------------------------------------
#ifndef __MPFRAMEFORMVIEW_H__
#define __MPFRAMEFORMVIEW_H__

#include "mpframedialog.h"

class CMPFrameFormView : public CFormView
{
	DECLARE_DYNAMIC(CMPFrameFormView)

public:

	CMPFrameFormView(UINT nTemplateID);
	virtual ~CMPFrameFormView();

	virtual void	OnInitialUpdate();

	BOOL			Create(DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, CCreateContext* pContext);

protected:

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog()		{ return FALSE; }

	//creates the frames for the controls
	virtual bool	CreateLayout() = 0;
	virtual void	SaveLayout() = 0;

	DECLARE_MESSAGE_MAP()
	afx_msg void	OnDestroy();
	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void	OnSizing(UINT nSide, LPRECT pRect);
	afx_msg int		OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg LRESULT	OnHandleInitDialog(WPARAM wParam, LPARAM lParam);
	afx_msg void	OnNcPaint();
	afx_msg void	OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* pParams);

	CRect				m_rcWindow;		//in coordinates of the window
	CMPFrameContainerPtr	m_pContainer;
	CScrollBar			m_SizeGrip;
	CSize				m_MinSize;
};

#endif
