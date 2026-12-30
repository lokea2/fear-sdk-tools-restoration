#ifndef __COLORBUTTON_H__
#define __COLORBUTTON_H__

#include <afxwin.h>

// Class and member names are inferred from the color editor usage.
#include "ChangeCallback.h"

class CColorButton : public CButton
{
public:
	CColorButton();
	virtual ~CColorButton();

	virtual BOOL Create(LPCTSTR pszText, DWORD dwStyle, const RECT& rc, CWnd* pParent, UINT nID);
	virtual void DrawItem(LPDRAWITEMSTRUCT pDrawItem);
	void SetColor(unsigned int nRed, unsigned int nGreen, unsigned int nBlue);

	unsigned int GetRed() const { return m_nRed; }
	unsigned int GetGreen() const { return m_nGreen; }
	unsigned int GetBlue() const { return m_nBlue; }

	SChangeCallback m_Callback;
	unsigned int m_nRed;
	unsigned int m_nGreen;
	unsigned int m_nBlue;

protected:
	afx_msg void OnClicked();
	DECLARE_MESSAGE_MAP()
};

#endif
