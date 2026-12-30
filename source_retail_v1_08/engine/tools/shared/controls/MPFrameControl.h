//------------------------------------------------------------------
// MPFrameControl.h
//
// A control in a frame: a window, or a frame of its own
//------------------------------------------------------------------
#ifndef __MPFRAMECONTROL_H__
#define __MPFRAMECONTROL_H__

class CMPFrameContainer;

class CMPFrameControl
{
public:

	enum EControlType
	{
		eControl_None,
		eControl_Window,
		eControl_Container,
		eControl_SplitContainer,
		eControl_TabContainer,
	};

	CMPFrameControl();
	virtual ~CMPFrameControl();

	//the container that the control is in
	virtual void	SetContainer(CMPFrameContainer* pContainer);

	virtual void	SetSize(int nWidth, int nHeight) = 0;
	virtual void	SetPos(int nX, int nY) = 0;
	virtual void	SetRect(CRect rcControl) = 0;

	//relative to the parent
	virtual void	GetRect(RECT* pRect) = 0;

	//the smallest size of the control
	virtual void	GetMinSize(SIZE* pSize, bool bLayout) = 0;

	virtual void	Release()										{}

	CMPFrameContainer*	GetContainer() const						{ return m_pContainer; }
	EControlType	GetControlType() const							{ return m_eType; }

protected:

	CMPFrameContainer*	m_pContainer;
	EControlType		m_eType;
};

//a window
class CMPFrameControlWnd : public CMPFrameControl
{
public:

	CMPFrameControlWnd(HWND hWnd);

	virtual void	SetContainer(CMPFrameContainer* pContainer);
	virtual void	SetSize(int nWidth, int nHeight);
	virtual void	SetPos(int nX, int nY);
	virtual void	SetRect(CRect rcControl);
	virtual void	GetRect(RECT* pRect);
	virtual void	GetMinSize(SIZE* pSize, bool bLayout);
	virtual void	Release()										{ delete this; }

private:

	HWND	m_hWnd;
	HWND	m_hParent;
	RECT	m_rcOriginal;
};

#endif
