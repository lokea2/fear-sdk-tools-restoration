//------------------------------------------------------------------
// init.cpp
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

CSimpleSplitter* CreateSimpleSplitter(CWnd* pWndLeftTop, CWnd* pWndRightBottom, DWORD dwStyle)
{
	CRect rcLT;
	CRect rcRB;
	CSimpleSplitter* pSplit;

	ASSERT(pWndLeftTop && pWndRightBottom);
	// one direction at most
	ASSERT((dwStyle & SSS_DIRECTION) != SSS_DIRECTION);
	// both windows need the same parent
	ASSERT(pWndLeftTop->GetParent() == pWndRightBottom->GetParent());

	pWndLeftTop->GetWindowRect(&rcLT);
	pWndRightBottom->GetWindowRect(&rcRB);

	// without a direction it is found from the positions of the windows
	if(!(dwStyle & SSS_DIRECTION))
	{
		if(abs(rcLT.left - rcRB.left) < abs(rcLT.top - rcRB.top))
			dwStyle |= SSS_HORZ;
		else
			dwStyle |= SSS_VERT;
	}

	switch(dwStyle & SSS_DIRECTION)
	{
	case SSS_HORZ:
		pSplit = new CSimpleSplitterHorz;
		break;

	case SSS_VERT:
		pSplit = new CSimpleSplitterVert;
		break;
	}

	pSplit->Attach(pWndLeftTop, pWndRightBottom, dwStyle);
	return pSplit;
}
