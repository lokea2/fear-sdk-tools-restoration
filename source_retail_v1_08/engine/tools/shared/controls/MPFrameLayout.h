//------------------------------------------------------------------
// MPFrameLayout.h
//
// The layouts that arrange the controls of a frame
//------------------------------------------------------------------
#ifndef __MPFRAMELAYOUT_H__
#define __MPFRAMELAYOUT_H__

#include <vector>

class CMPFrameContainer;

class CMPFrameLayout
{
public:

	enum ELayoutType
	{
		eLayout_Absolute,
		eLayout_Border,
	};

	CMPFrameLayout(CMPFrameContainer* pContainer);
	virtual ~CMPFrameLayout()								{}

	virtual void	Release()								{ delete this; }

	//the controls of the container changed
	virtual void	OnInsertControl(uint32 nControl)		{}
	virtual void	OnRemoveControl(uint32 nControl)		{}

	//moves all the controls
	virtual void	Arrange() = 0;

	//the area of all the controls
	virtual void	GetSize(CRect* pRect, bool bLayout);

	ELayoutType		GetLayoutType() const					{ return m_eType; }

protected:

	ELayoutType			m_eType;
	CMPFrameContainer*	m_pContainer;
};

//the controls stay at their places
class CMPFrameLayoutAbsolute : public CMPFrameLayout
{
public:

	CMPFrameLayoutAbsolute(CMPFrameContainer* pContainer);

	virtual void	Arrange();
};

//the controls are at the borders or fill the rest
class CMPFrameLayoutBorder : public CMPFrameLayout
{
public:

	enum EPosition
	{
		ePosition_Top,
		ePosition_Right,
		ePosition_Bottom,
		ePosition_Left,
		ePosition_Center,

		ePosition_Count
	};

	CMPFrameLayoutBorder(CMPFrameContainer* pContainer);
	virtual ~CMPFrameLayoutBorder();

	virtual void	OnInsertControl(uint32 nControl);
	virtual void	OnRemoveControl(uint32 nControl);
	virtual void	Arrange();

	virtual void	SetPosition(uint32 nControl, EPosition ePosition);

private:

	std::vector<EPosition>	m_Positions;
};

#endif
