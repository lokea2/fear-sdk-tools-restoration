#include "stdafx.h"
#include "PathEdit.h"

IMPLEMENT_DYNAMIC(CPathEdit, CEdit)

BEGIN_MESSAGE_MAP(CPathEdit, CEdit)
END_MESSAGE_MAP()

CPathEdit::CPathEdit()
{
	NONCLIENTMETRICS Metrics = { 0 };
	Metrics.cbSize = sizeof(Metrics);
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(Metrics), &Metrics, 0);
	m_Font.CreateFontIndirect(&Metrics.lfStatusFont);
}

CPathEdit::~CPathEdit()
{
}

void CPathEdit::SetPath(LPCTSTR pszPath)
{
	CString sPath(pszPath);
	CRect rect;
	GetClientRect(&rect);
	rect.DeflateRect(4, 0);

	LPTSTR pszText = sPath.GetBuffer();
	HDC hDC = ::GetDC(GetSafeHwnd());
	HGDIOBJ hOldFont = ::SelectObject(hDC, (HFONT)m_Font);
	::DrawText(hDC, pszText, -1, &rect, DT_CALCRECT | DT_SINGLELINE | DT_PATH_ELLIPSIS | DT_MODIFYSTRING);
	::SelectObject(hDC, hOldFont);
	::ReleaseDC(GetSafeHwnd(), hDC);
	sPath.ReleaseBuffer();

	CString sOldPath;
	GetWindowText(sOldPath);
	if(sPath != sOldPath)
		SetWindowText(sPath);
}
