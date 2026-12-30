#include "stdafx.h"
#include "PropRichEditCtrl.h"

IMPLEMENT_DYNAMIC(CPropRichEditCtrl,CRichEditCtrl)
BEGIN_MESSAGE_MAP(CPropRichEditCtrl,CRichEditCtrl)
    ON_WM_CREATE()
    ON_WM_GETDLGCODE()
END_MESSAGE_MAP()
CPropRichEditCtrl::CPropRichEditCtrl()
{
}
CPropRichEditCtrl::~CPropRichEditCtrl()
{
}
UINT CPropRichEditCtrl::OnGetDlgCode()
{
    return (UINT)Default() & ~DLGC_HASSETSEL;
}
void CPropRichEditCtrl::Init()
{
    SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    if(GetStyle()&ES_READONLY)
        SetBackgroundColor(FALSE,GetSysColor(COLOR_BTNFACE));
}
int CPropRichEditCtrl::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if(Default()==-1)
        return -1;
    Init();
    return 0;
}
