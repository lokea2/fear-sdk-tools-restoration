//------------------------------------------------------------------
// MFCUtil.cpp
//
// Helpers for MFC (older than the file of StringEdit: works without a window; the file name is ours)
//------------------------------------------------------------------
#include "stdafx.h"
#include "../StringEdit/MFCUtil.h"

int CMFCUtil::MessageBox(CWnd* pWnd, UINT nType, UINT nTitleID, UINT nMessageID, ...)
{
	if(!pWnd)
		pWnd = AfxGetMainWnd();

	CString sTitle;
	sTitle.FormatMessage(nTitleID);

	CString sFormat;
	sFormat.LoadString(nMessageID);

	va_list Args;
	va_start(Args, nMessageID);

	CString sMessage;
	sMessage.FormatMessageV(sFormat, &Args);
	va_end(Args);

	if(pWnd)
		return pWnd->MessageBox(sMessage, sTitle, nType);
	return ::MessageBox(NULL, sMessage, sTitle, nType);
}
