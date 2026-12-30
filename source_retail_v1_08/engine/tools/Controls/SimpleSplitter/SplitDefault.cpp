//------------------------------------------------------------------
// SplitDefault.cpp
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

SPLITRETURN CSimpleSplitHandlerDefault::Begin(CRect rcNew, CRect rcLast)
{
	return SPLITRETURN_NOACTION;
}

SPLITRETURN CSimpleSplitHandlerDefault::End(CRect rcNew, CRect rcLast)
{
	return SPLITRETURN_NOACTION;
}

SPLITRETURN CSimpleSplitHandlerDefault::Drag(CRect rcNew, CRect rcLast)
{
	return SPLITRETURN_UPDATE;
}
