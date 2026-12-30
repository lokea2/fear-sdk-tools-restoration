// The splash screen of the Monolith tools.
#ifndef __MPSPLASHWND_H__
#define __MPSPLASHWND_H__

#include "mpsplashbase.h"

class CMPSplashWnd : public CWnd
{
	DECLARE_DYNAMIC(CMPSplashWnd)

public:
	CMPSplashWnd();
	virtual ~CMPSplashWnd();

	bool	Create(CWnd* pParent, UINT nBitmapID, UINT nMaskID, UINT nMask2ID);

	// The times are in milliseconds, 0 for no limit
	bool	ShowSplashScreen(UINT nTimeOut);
	void	HideSplashScreen(UINT nDelay);

	//lets the user close the splash screen with a key or a mouse button
	BOOL	HandleUserInput(MSG* pMsg);

	static void	EnableSplashScreen(bool bEnable)	{ s_bEnabled = bEnable; }

protected:
	CMPSplashBase	m_Splash;
	CWnd			*m_pParent;
	bool			m_bClosing;

	static bool		s_bEnabled;

	// The splash screen is created with the function above
	virtual BOOL	Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, CCreateContext* pContext = NULL)
							{ return CWnd::Create(lpszClassName, lpszWindowName, dwStyle, rect, pParentWnd, nID, pContext); }
	virtual BOOL	CreateEx(DWORD dwExStyle, LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, int x, int y, int nWidth, int nHeight, HWND hWndParent, HMENU nIDorHMenu, LPVOID lpParam = NULL)
							{ return CWnd::CreateEx(dwExStyle, lpszClassName, lpszWindowName, dwStyle, x, y, nWidth, nHeight, hWndParent, nIDorHMenu, lpParam); }
	virtual BOOL	CreateEx(DWORD dwExStyle, LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, LPVOID lpParam = NULL)
							{ return CWnd::CreateEx(dwExStyle, lpszClassName, lpszWindowName, dwStyle, rect, pParentWnd, nID, lpParam); }

	virtual BOOL	PreTranslateMessage(MSG* pMsg);

	afx_msg void	OnPaint();
	afx_msg void	OnTimer(UINT nIDEvent);

	DECLARE_MESSAGE_MAP()
};

#endif // __MPSPLASHWND_H__
