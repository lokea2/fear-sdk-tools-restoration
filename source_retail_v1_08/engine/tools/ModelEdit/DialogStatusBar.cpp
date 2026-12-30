// DialogStatusBar.cpp: a status bar for a dialog, after the DLGCBR32 sample of MFC
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "DialogStatusBar.h"
#include <afxpriv.h>

IMPLEMENT_DYNAMIC(CDialogStatusBar, CStatusBar)

BEGIN_MESSAGE_MAP(CDialogStatusBar, CStatusBar)
	//{{AFX_MSG_MAP(CDialogStatusBar)
	//}}AFX_MSG_MAP
	ON_MESSAGE(WM_IDLEUPDATECMDUI, OnIdleUpdateCmdUI)
END_MESSAGE_MAP()

CDialogStatusBar::CDialogStatusBar()
{
}

CDialogStatusBar::~CDialogStatusBar()
{
}

LRESULT CDialogStatusBar::OnIdleUpdateCmdUI(WPARAM wParam, LPARAM)
{
	if (IsWindowVisible())
	{
		CFrameWnd* pParent = (CFrameWnd*)GetParent();
		if (pParent)
			OnUpdateCmdUI(pParent, (BOOL)wParam);
	}
	return 0L;
}
