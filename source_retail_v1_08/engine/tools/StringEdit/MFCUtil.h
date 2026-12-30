// Helpers for MFC
#ifndef __MFCUTIL_H__
#define __MFCUTIL_H__

class CMFCUtil
{
public:
	// Shows a message from the string table. The arguments are inserted as CString::FormatMessage does it.
	// Uses the main window if there is no window.
	static int MessageBox(CWnd* pWnd, UINT nType, UINT nTitleID, UINT nMessageID, ...);
};

#endif // __MFCUTIL_H__
