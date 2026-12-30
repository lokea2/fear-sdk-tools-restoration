#include "bdefs.h"
#include "resource.h"

//#include "texturedlg.h"
//#include "edithelpers.h"
//#include "projectbar.h"
#include "dedockframewnd.h"
#include "mainfrm.h"


IMPLEMENT_DYNCREATE(CDEDockFrameWnd, CMiniDockFrameWnd)


BEGIN_MESSAGE_MAP(CDEDockFrameWnd, CMiniDockFrameWnd)
	//{{AFX_MSG_MAP(CDEDockFrameWnd)    
    ON_WM_CLOSE()	
	//}}AFX_MSG_MAP
    // Global help commands
END_MESSAGE_MAP()


/************************************************************************/
void CDEDockFrameWnd::OnClose()
{
	// The first entry of a dock bar is always empty, so the bar of this window is the second one
	if(m_wndDockBar.m_arrBars.GetSize() > 1)
	{
		CControlBar* pBar = (CControlBar*)m_wndDockBar.m_arrBars[1];

		if(pBar)
			GetParentFrame()->ShowControlBar(pBar, FALSE, FALSE);
	}
}
