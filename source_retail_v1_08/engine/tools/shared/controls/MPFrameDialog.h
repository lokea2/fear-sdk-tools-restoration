//------------------------------------------------------------------
// MPFrameDialog.h
//
// A dialog whose controls are arranged in frames, with a grip to change its size
//------------------------------------------------------------------
#ifndef __MPFRAMEDIALOG_H__
#define __MPFRAMEDIALOG_H__

#include "mpframecontainer.h"

//releases the container when the dialog is destroyed
class CMPFrameContainerPtr
{
public:

	CMPFrameContainerPtr() : m_pContainer(NULL)					{}
	~CMPFrameContainerPtr()										{ if(m_pContainer) m_pContainer->Release(); }

	CMPFrameContainer*	operator=(CMPFrameContainer* pContainer)	{ m_pContainer = pContainer; return pContainer; }
	CMPFrameContainer*	operator->() const						{ return m_pContainer; }
	operator			CMPFrameContainer*() const				{ return m_pContainer; }

private:

	CMPFrameContainer*	m_pContainer;
};

class CMPFrameDialog : public CDialog
{
	DECLARE_DYNAMIC(CMPFrameDialog)

public:

	CMPFrameDialog(LPCTSTR pszTemplate, CWnd* pParent);
	CMPFrameDialog(UINT nTemplateID, CWnd* pParent);
	virtual ~CMPFrameDialog();

protected:

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	//creates the frames for the controls
	virtual bool	CreateLayout() = 0;
	virtual void	SaveLayout() = 0;

	afx_msg void	OnDestroy();
	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void	OnSizing(UINT nSide, LPRECT pRect);

	DECLARE_MESSAGE_MAP()

	CMPFrameContainerPtr	m_pContainer;
	CScrollBar				m_SizeGrip;
	CSize					m_MinSize;
};

#endif
