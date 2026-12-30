#include "stdafx.h"
#include "GDBEListEdit.h"

IMPLEMENT_DYNAMIC(CGDBEListEdit, CRichEditCtrl)
BEGIN_MESSAGE_MAP(CGDBEListEdit, CRichEditCtrl)
    ON_MESSAGE(WM_CHAR, OnChar)
END_MESSAGE_MAP()
CGDBEListEdit::CGDBEListEdit()
{
}
CGDBEListEdit::~CGDBEListEdit()
{
}
LRESULT CGDBEListEdit::OnChar(WPARAM wParam, LPARAM lParam)
{
    if(wParam != VK_RETURN)
        return DefWindowProc(WM_CHAR, wParam, lParam);
    return -1;
}
