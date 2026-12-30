//------------------------------------------------------------------
// SplitXOR.cpp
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

SPLITRETURN CSimpleSplitHandlerXOR::Begin(CRect rcNew, CRect rcLast)
{
	return SPLITRETURN_NOACTION;
}

SPLITRETURN CSimpleSplitHandlerXOR::End(CRect rcNew, CRect rcLast)
{
	CDC dc;
	dc.CreateDC(_T("DISPLAY"), NULL, NULL, NULL);
	dc.PatBlt(rcLast.left, rcLast.top, rcLast.Width(), rcLast.Height(), DSTINVERT);
	return SPLITRETURN_NOACTION;
}

SPLITRETURN CSimpleSplitHandlerXOR::Drag(CRect rcNew, CRect rcLast)
{
	CDC dc;
	dc.CreateDC(_T("DISPLAY"), NULL, NULL, NULL);
	dc.PatBlt(rcLast.left, rcLast.top, rcLast.Width(), rcLast.Height(), DSTINVERT);
	dc.PatBlt(rcNew.left, rcNew.top, rcNew.Width(), rcNew.Height(), DSTINVERT);
	return SPLITRETURN_NOACTION;
}
