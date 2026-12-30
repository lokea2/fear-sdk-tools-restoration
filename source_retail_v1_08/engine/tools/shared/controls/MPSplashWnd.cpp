// MPSplashWnd.cpp: the splash screen of the Monolith tools
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "mpsplashwnd.h"

IMPLEMENT_DYNAMIC(CMPSplashWnd, CWnd)

BEGIN_MESSAGE_MAP(CMPSplashWnd, CWnd)
	ON_WM_PAINT()
	ON_WM_TIMER()
END_MESSAGE_MAP()

#define SPLASH_TIMER_ID		1

bool CMPSplashWnd::s_bEnabled = true;

CMPSplashWnd::CMPSplashWnd() :
	m_pParent(NULL),
	m_bClosing(false)
{
}

CMPSplashWnd::~CMPSplashWnd()
{
}



















bool CMPSplashWnd::Create(CWnd* pParent, UINT nBitmapID, UINT nMaskID, UINT nMask2ID)
{
	if(!s_bEnabled)
		return false;
	m_pParent = pParent;
	if(!m_Splash.Create(nBitmapID, nMaskID, nMask2ID, CMPSplashBase::eType_Default))
	{
		LTERROR("Failed to create splash screen");
		return false;
	}

	CRect rect(0, 0, 1, 1);
	CString sClassName = AfxRegisterWndClass(CS_VREDRAW | CS_HREDRAW | CS_CLASSDC | CS_SAVEBITS, ::LoadCursor(NULL, IDC_ARROW));
	if(!CWnd::CreateEx(WS_EX_DLGMODALFRAME, sClassName, "", WS_POPUP, rect, pParent, 0))
	{
		LTERROR("Failed to create window");
		return false;
	}

	return true;
}


bool CMPSplashWnd::ShowSplashScreen(UINT nTimeOut)
{
	if(!s_bEnabled)
		return false;

	m_bClosing = false;

	if(!m_Splash.Display(this, m_pParent))
	{
		LTERROR("Failed to display window");
		return false;
	}

	if(nTimeOut)
		SetTimer(SPLASH_TIMER_ID, nTimeOut, NULL);

	return true;
}

void CMPSplashWnd::HideSplashScreen(UINT nDelay)
{
	m_bClosing = true;

	if(nDelay)
	{
		SetTimer(SPLASH_TIMER_ID, nDelay, NULL);
	}
	else
	{
		DestroyWindow();
		AfxGetMainWnd()->UpdateWindow();
	}
}

void CMPSplashWnd::OnPaint()
{
	if(::IsWindow(GetSafeHwnd()))
	{
		CPaintDC dc(this);
		m_Splash.OnPaint(this, &dc);
		CWnd::OnPaint();
	}
}

//lets the user close the splash screen with a key or a mouse button
BOOL CMPSplashWnd::HandleUserInput(MSG* pMsg)
{
	if(!::IsWindow(GetSafeHwnd()))
		return FALSE;

	if(!m_bClosing)
		return FALSE;

	switch(pMsg->message)
	{
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
	case WM_LBUTTONDOWN:
	case WM_RBUTTONDOWN:
	case WM_MBUTTONDOWN:
	case WM_NCLBUTTONDOWN:
	case WM_NCRBUTTONDOWN:
	case WM_NCMBUTTONDOWN:
		HideSplashScreen(0);
		return TRUE;
	}

	return FALSE;
}

void CMPSplashWnd::OnTimer(UINT nIDEvent)
{
	switch(nIDEvent)
	{
	case SPLASH_TIMER_ID:
		KillTimer(SPLASH_TIMER_ID);
		HideSplashScreen(0);
		break;

	default:
		CWnd::OnTimer(nIDEvent);
		break;
	}
}

BOOL CMPSplashWnd::PreTranslateMessage(MSG* pMsg)
{
	if(HandleUserInput(pMsg))
		return TRUE;

	return CWnd::PreTranslateMessage(pMsg);
}
