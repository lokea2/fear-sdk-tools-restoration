// ClassicTabCtrl.h: a tab control that is drawn without the visual styles
//
//////////////////////////////////////////////////////////////////////

#ifndef __CLASSICTABCTRL_H__
#define __CLASSICTABCTRL_H__

class CClassicTabCtrl : public CTabCtrl
{
	DECLARE_DYNAMIC(CClassicTabCtrl)

public:
	CClassicTabCtrl();
	virtual ~CClassicTabCtrl();

protected:
	// false if there are no visual styles
	bool	DisableTheme();

	virtual void PreSubclassWindow();

	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	DECLARE_MESSAGE_MAP()
};

#endif  // __CLASSICTABCTRL_H__
