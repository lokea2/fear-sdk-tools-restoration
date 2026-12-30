#ifndef __FUNCTIONBUTTON_H__
#define __FUNCTIONBUTTON_H__

#include <afxwin.h>

class CEffectPropertySet;

// The class and member names are inferred from the function editor button.
class CFunctionButton : public CButton
{
public:
	CFunctionButton(CEffectPropertySet* pProps, unsigned int nProp);
	virtual ~CFunctionButton();

protected:
	afx_msg void OnClicked();
	DECLARE_MESSAGE_MAP()

private:
	CEffectPropertySet* m_pProps;
	unsigned int m_nProp;
};

#endif
