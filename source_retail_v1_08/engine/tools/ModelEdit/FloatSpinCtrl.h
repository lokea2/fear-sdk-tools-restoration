// FloatSpinCtrl.h: a spin button for real values
// (the name of this file is not known)
//
//////////////////////////////////////////////////////////////////////

#ifndef __FLOATSPINCTRL_H__
#define __FLOATSPINCTRL_H__

// the integer range of the control, mapped to m_fMin .. m_fMax
#define SPIN_RANGE	10000000

class CFloatSpinCtrl : public CSpinButtonCtrl
{
	DECLARE_DYNAMIC(CFloatSpinCtrl)

public:
	CFloatSpinCtrl();
	virtual ~CFloatSpinCtrl();

	void	SetRange(float fMin, float fMax);
	void	GetRange(float& fMin, float& fMax) const;

	// sets the position, returns the old one
	double	SetPos(float fPos, bool bUpdateBuddy);
	double	GetPos();

protected:
	virtual void PreSubclassWindow();

	void	UpdateBuddy();

	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void VScroll(UINT nSBCode, UINT nPos);
	DECLARE_MESSAGE_MAP()

	double	m_fMin;
	double	m_fMax;
};

#endif  // __FLOATSPINCTRL_H__
