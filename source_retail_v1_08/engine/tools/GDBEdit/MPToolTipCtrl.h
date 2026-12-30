#ifndef __MPTOOLTIPCTRL_H__
#define __MPTOOLTIPCTRL_H__
class CMPToolTipCtrl : public CToolTipCtrl
{
    DECLARE_DYNAMIC(CMPToolTipCtrl)
    DECLARE_MESSAGE_MAP()
public:
    CMPToolTipCtrl();
    virtual ~CMPToolTipCtrl();
    bool ShowTip(HWND hWnd,const wchar_t* pszTitle,const wchar_t* pszText,UINT nIcon,WORD x,WORD y,UINT nTime);
    void HideTip();
    TOOLINFO m_ToolInfo;
    bool m_bVisible;
    wchar_t m_szTitle[64];
    wchar_t m_szText[128];
protected:
    afx_msg void OnLButtonDown(UINT nFlags,CPoint pt);
    afx_msg void OnTimer(UINT nIDEvent);
    afx_msg void OnPop(NMHDR* pNMHDR,LRESULT* pResult);
};
#endif
