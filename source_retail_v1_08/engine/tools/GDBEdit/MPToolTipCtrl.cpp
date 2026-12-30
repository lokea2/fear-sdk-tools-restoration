#include "stdafx.h"
#include "MPToolTipCtrl.h"

IMPLEMENT_DYNAMIC(CMPToolTipCtrl,CToolTipCtrl)
BEGIN_MESSAGE_MAP(CMPToolTipCtrl,CToolTipCtrl)
    ON_WM_LBUTTONDOWN()
    ON_WM_TIMER()
    ON_NOTIFY_REFLECT(TTN_POP,OnPop)
END_MESSAGE_MAP()
CMPToolTipCtrl::CMPToolTipCtrl()
{
}
CMPToolTipCtrl::~CMPToolTipCtrl()
{
}
bool CMPToolTipCtrl::ShowTip(HWND hWnd,const wchar_t* pszTitle,const wchar_t* pszText,UINT nIcon,WORD x,WORD y,UINT nTime)
{
    if(::GetForegroundWindow()!=hWnd)
        return false;
    LTStrCpy(m_szTitle,pszTitle,LTARRAYSIZE(m_szTitle));
    LTStrCpy(m_szText,pszText,LTARRAYSIZE(m_szText));
    SendMessage(TTM_SETTITLE,nIcon,(LPARAM)m_szTitle);
    memset(&m_ToolInfo,0,sizeof(m_ToolInfo));
    m_ToolInfo.cbSize=sizeof(m_ToolInfo);
    m_ToolInfo.uFlags=TTF_TRACK;
    m_ToolInfo.hwnd=hWnd;
    m_ToolInfo.lpszText=m_szText;
    SendMessage(TTM_ADDTOOL,0,(LPARAM)&m_ToolInfo);
    SendMessage(TTM_TRACKPOSITION,0,MAKELPARAM(x,y));
    SendMessage(TTM_TRACKACTIVATE,TRUE,(LPARAM)&m_ToolInfo);
    SetTimer(20,nTime,NULL);
    m_bVisible=true;
    return true;
}
void CMPToolTipCtrl::HideTip()
{
    SendMessage(TTM_TRACKACTIVATE,FALSE,(LPARAM)&m_ToolInfo);
    if(m_bVisible)
        SendMessage(TTM_DELTOOL,0,(LPARAM)&m_ToolInfo);
}
void CMPToolTipCtrl::OnLButtonDown(UINT nFlags,CPoint pt)
{
    if(m_bVisible)
        HideTip();
    Default();
}
void CMPToolTipCtrl::OnTimer(UINT nIDEvent)
{
    if(nIDEvent==20)
    {
        if(::IsWindow(GetSafeHwnd()))
        {
            SendMessage(TTM_TRACKACTIVATE,FALSE,(LPARAM)&m_ToolInfo);
            if(m_bVisible)
                SendMessage(TTM_DELTOOL,0,(LPARAM)&m_ToolInfo);
        }
        KillTimer(20);
    }
    Default();
}
void CMPToolTipCtrl::OnPop(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    m_bVisible=false;
}
