#ifndef USE_DOCKFRAMEWND
#define USE_DOCKFRAMEWND

#include "afxpriv.h"
#include "mrcpriv.h"

/////////////////////////////////////////////////////////////////////////////
// CSizeDockFrame window
class CDEDockFrameWnd : public CMiniDockFrameWnd
{
private:
    DECLARE_DYNCREATE(CDEDockFrameWnd)

	CDEDockFrameWnd::CDEDockFrameWnd()
	{
		m_pFloatingFrameClass = RUNTIME_CLASS(CDEDockFrameWnd);
	}

    //{{AFX_VIRTUAL(CMiniDockFrameWnd)
    protected:    
    //}}AFX_VIRTUAL

    
	//{{AFX_MSG(CMiniDockFrameWnd)    	
    afx_msg void OnClose();		
	//}}AFX_MSG

    DECLARE_MESSAGE_MAP()
};

#endif
