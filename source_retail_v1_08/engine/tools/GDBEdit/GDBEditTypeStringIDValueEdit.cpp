#include "stdafx.h"
#include "GDBEditTypeStringIDValueEdit.h"
#include "GDBEditTypeStringIDValueList.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeStringIDValueEdit, CGDBEListEdit)
BEGIN_MESSAGE_MAP(CGDBEditTypeStringIDValueEdit, CGDBEListEdit)
	ON_WM_KEYDOWN()
	ON_WM_MOUSEWHEEL()
	ON_MESSAGE(WM_CHAR, OnChar)
END_MESSAGE_MAP()

CGDBEditTypeStringIDValueEdit::CGDBEditTypeStringIDValueEdit()
{
}

CGDBEditTypeStringIDValueEdit::~CGDBEditTypeStringIDValueEdit()
{
}

// The keys that move in the drop list go to it
void CGDBEditTypeStringIDValueEdit::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	switch (nChar)
	{
	case VK_UP:
	case VK_DOWN:
	case VK_PRIOR:
	case VK_NEXT:
		GetParent()->SendMessage(WM_STRINGID_KEY, nChar, MAKELPARAM(nRepCnt, nFlags));
		break;
	default:
		Default();
		break;
	}
}

BOOL CGDBEditTypeStringIDValueEdit::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	GetParent()->SendMessage(WM_STRINGID_WHEEL, MAKEWPARAM(nFlags, zDelta), MAKELPARAM(pt.x, pt.y));
	return Default();
}

LRESULT CGDBEditTypeStringIDValueEdit::OnChar(WPARAM wParam, LPARAM lParam)
{
	if (wParam == VK_RETURN)
	{
		if (GetParent()->SendMessage(WM_STRINGID_KEY, wParam))
			return -1;
	}
	return CGDBEListEdit::OnChar(wParam, lParam);
}
