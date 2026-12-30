// A bar that shows the help pages of the editor.
#ifndef __HTMLBAR_H__
#define __HTMLBAR_H__

#include "mrcext.h"

class CHtmlCtrl;

class CHtmlBar : public CMRCSizeDialogBar
{
	DECLARE_DYNAMIC(CHtmlBar)

public:
	CHtmlBar(int nStyle = SZBARF_DLGAUTOSIZE);
	virtual ~CHtmlBar();

	bool	Init(CWnd* pParent);

	// The bars on the edges of the frame tell how this one is docked
	BOOL	IsHorzDocked()
	{
		int nParentID = GetParent()->GetDlgCtrlID();
		return (nParentID == AFX_IDW_DOCKBAR_TOP) || (nParentID == AFX_IDW_DOCKBAR_BOTTOM);
	}
	BOOL	IsVertDocked()
	{
		int nParentID = GetParent()->GetDlgCtrlID();
		return (nParentID == AFX_IDW_DOCKBAR_LEFT) || (nParentID == AFX_IDW_DOCKBAR_RIGHT);
	}

	CHtmlCtrl*	GetHTMLCtrl()		{ return m_pHTMLCtrl; }

protected:
	CHtmlCtrl	*m_pHTMLCtrl;

	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()
};

#endif // __HTMLBAR_H__
