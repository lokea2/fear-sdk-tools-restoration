//------------------------------------------------------------------
// MFCUtil.cpp
//
// Helpers for MFC
//------------------------------------------------------------------
#include "stdafx.h"
#include "bdefs.h"
#include "MFCUtil.h"

int CMFCUtil::MessageBox(CWnd* pWnd, UINT nType, UINT nTitleID, UINT nMessageID, ...)
{
	if(!pWnd)
	{
		pWnd = AfxGetMainWnd();
		if(!pWnd)
		{
#line 28
			LTASSERT(pWnd, "CMFCUtil::MessageBox");
			return IDABORT;
		}
	}

	CString sTitle;
	sTitle.FormatMessage(nTitleID);

	CString sFormat;
	sFormat.LoadString(nMessageID);

	va_list Args;
	va_start(Args, nMessageID);

	CString sMessage;
	sMessage.FormatMessageV(sFormat, &Args);
	va_end(Args);

	return pWnd->MessageBox(sMessage, sTitle, nType);
}
