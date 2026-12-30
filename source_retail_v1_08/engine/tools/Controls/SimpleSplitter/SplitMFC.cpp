//------------------------------------------------------------------
// SplitMFC.cpp
//
// (restored from SimpleSplitterA.lib of the FEAR SDK, see SimpleSplitter.h)
//------------------------------------------------------------------
#include "stdafx.h"
#include "SimpleSplitter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

SPLITRETURN CSimpleSplitHandlerMFC::Begin(CRect rcNew, CRect rcLast)
{
	return SPLITRETURN_NOACTION;
}

SPLITRETURN CSimpleSplitHandlerMFC::End(CRect rcNew, CRect rcLast)
{
	CDC dc;
	dc.CreateDC(_T("DISPLAY"), NULL, NULL, NULL);
	CBrush* pBrush = CDC::GetHalftoneBrush();
	HGDIOBJ brOld = ::SelectObject(dc.m_hDC, pBrush->m_hObject);
	dc.PatBlt(rcLast.left, rcLast.top, rcLast.Width(), rcLast.Height(), PATINVERT);
	::SelectObject(dc.m_hDC, brOld);
	return SPLITRETURN_NOACTION;
}

SPLITRETURN CSimpleSplitHandlerMFC::Drag(CRect rcNew, CRect rcLast)
{
	CDC dc;
	dc.CreateDC(_T("DISPLAY"), NULL, NULL, NULL);
	CBrush* pBrush = CDC::GetHalftoneBrush();
	HGDIOBJ brOld = ::SelectObject(dc.m_hDC, pBrush->m_hObject);
	dc.PatBlt(rcLast.left, rcLast.top, rcLast.Width(), rcLast.Height(), PATINVERT);
	dc.PatBlt(rcNew.left, rcNew.top, rcNew.Width(), rcNew.Height(), PATINVERT);
	::SelectObject(dc.m_hDC, brOld);
	return SPLITRETURN_NOACTION;
}
