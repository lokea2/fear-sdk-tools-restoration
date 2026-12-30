//------------------------------------------------------------------
//
//   FILE	  : WindowToolTip.h
//
//   PURPOSE  : A tool tip that shows a text for a whole child window
//
//   The names in this file are ours. The exe only shows a class that is derived from CToolTipCtrl
//   and has an AddTool() of its own.
//
//------------------------------------------------------------------

#ifndef __WINDOWTOOLTIP_H__
#define __WINDOWTOOLTIP_H__

#include <afxcmn.h>

class CWindowToolTip : public CToolTipCtrl
{
	public :

		void AddTool(CWnd* pWnd, const char* pszText)
		{
			TOOLINFO ToolInfo;
			ToolInfo.cbSize		= sizeof(ToolInfo);
			ToolInfo.uFlags		= TTF_IDISHWND | TTF_SUBCLASS;
			ToolInfo.hwnd		= pWnd->GetParent()->GetSafeHwnd();
			ToolInfo.uId		= (UINT)pWnd->m_hWnd;
			ToolInfo.hinst		= AfxGetInstanceHandle();
			ToolInfo.lpszText	= (LPSTR)pszText;

			SendMessage(TTM_ADDTOOL, 0, (LPARAM)&ToolInfo);
		}
};

#endif // __WINDOWTOOLTIP_H__
