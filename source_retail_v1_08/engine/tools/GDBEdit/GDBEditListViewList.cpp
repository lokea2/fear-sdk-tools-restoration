#include "stdafx.h"
#include "GDBEditListViewList.h"
#include "BaseFrame.h"
#include "GDBEditRecord.h"
#include "GDBEdit.h"
#include "GDBEditListView.h"
#include "GDBEditTypeView.h"
#include "GDBEditGDIMgr.h"
#include "MainFrm.h"
#include <algorithm>
#include <math.h>

IMPLEMENT_DYNAMIC(CGDBEditListViewList, CWnd)
BEGIN_MESSAGE_MAP(CGDBEditListViewList, CWnd)
    ON_WM_ERASEBKGND()
    ON_WM_CREATE()
    ON_WM_LBUTTONDOWN()
    ON_WM_RBUTTONDOWN()
    ON_WM_LBUTTONDBLCLK()
    ON_CONTROL_REFLECT(LBN_SELCHANGE,UpdateSelectedView)
    ON_WM_KILLFOCUS()
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_VSCROLL()
    ON_WM_MOUSEWHEEL()
    ON_WM_SETFOCUS()
END_MESSAGE_MAP()


// The hooks of all lists: a click or a scroll in another window ends the editing
static HHOOK s_hCallWndHook = NULL;
static HHOOK s_hMouseHook = NULL;
static std::vector<CGDBEditListViewList*> s_aLists;

CString CGDBEditListViewList::m_sClassName;

inline SListViewItem& SListViewItem::operator=(const SListViewItem& Other)
{
    m_nHeight = Other.m_nHeight;
    m_dwFlags = Other.m_dwFlags;
    m_View = Other.m_View;
    return *this;
}
inline SListViewItem::SListViewItem(IGDBEditTypeView* pView,int nIndex) : m_View(pView,nIndex), m_nHeight(0), m_dwFlags(0)
{
}
inline SListViewItem::SListViewItem(const SListViewItem& Other) : m_View(Other.m_View)
{
    *this = Other;
}

static LRESULT CALLBACK CallWndHook(int nCode,WPARAM wParam,LPARAM lParam)
{
    for(uint32 i=0;i<s_aLists.size();++i)
        s_aLists[i]->OnCallWndProc(nCode,wParam,lParam);
    return CallNextHookEx(s_hCallWndHook,nCode,wParam,lParam);
}
static LRESULT CALLBACK MouseHook(int nCode,WPARAM wParam,LPARAM lParam)
{
    for(uint32 i=0;i<s_aLists.size();++i)
        s_aLists[i]->OnMouseProc(nCode,wParam,lParam);
    return CallNextHookEx(s_hMouseHook,nCode,wParam,lParam);
}

CGDBEditListViewList::CGDBEditListViewList() : m_nSelectedColumn(-1)
{
    m_pHeader = NULL;
    m_pScrollBar = NULL;
    m_pSelectedView = NULL;
    m_nSelectedItem = -1;
    m_nScroll = 0;
    m_bInMenu = false;
    m_bDropDownOpen = false;
    if(s_aLists.size() == 0)
    {
        s_hCallWndHook = SetWindowsHookEx(WH_CALLWNDPROC,CallWndHook,NULL,GetCurrentThreadId());
        s_hMouseHook = SetWindowsHookEx(WH_MOUSE,MouseHook,NULL,GetCurrentThreadId());
    }
    s_aLists.push_back(this);
    if(m_sClassName.IsEmpty())
        m_sClassName = AfxRegisterWndClass(CS_HREDRAW|CS_VREDRAW|CS_DBLCLKS,LoadCursor(NULL,IDC_ARROW),(HBRUSH)(COLOR_WINDOW+1),NULL);
}
CGDBEditListViewList::~CGDBEditListViewList()
{
    std::vector<CGDBEditListViewList*>::iterator it = std::find(s_aLists.begin(),s_aLists.end(),this);
    if(it != s_aLists.end())
        s_aLists.erase(it);
    if(s_aLists.size() == 0)
    {
        UnhookWindowsHookEx(s_hCallWndHook);
        s_hCallWndHook = NULL;
        UnhookWindowsHookEx(s_hMouseHook);
        s_hMouseHook = NULL;
    }
}
int CGDBEditListViewList::GetAttributeCount()
{
    return m_AttribList.size();
}
// The menu of the selected value
void CGDBEditListViewList::ShowValueMenu(int iIndex)
{
    CPoint pt;
    GetCursorPos(&pt);
    CMenu* pMenu = g_GDIMgr.m_MainMenu.GetSubMenu(0);
    pMenu->SetDefaultItem(0x8010,FALSE);
    m_bInMenu = true;
    pMenu->TrackPopupMenu(TPM_RIGHTBUTTON,pt.x,pt.y,GetParent()->GetParent());
    m_bInMenu = false;
}
// The menu of the attribute itself
void CGDBEditListViewList::ShowItemMenu(int iIndex)
{
    CPoint pt;
    GetCursorPos(&pt);
    CMenu* pMenu = g_GDIMgr.GetRecordMenu()->GetSubMenu(0);
    if(GetAttribute(iIndex)->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED)
    {
        pMenu->ModifyMenu(0,MF_BYPOSITION,0x81,L"&Collapse\tSpace");
        pMenu->SetDefaultItem(0x81,FALSE);
    }
    else
    {
        pMenu->ModifyMenu(0,MF_BYPOSITION,0x8062,L"&Expand\tSpace");
        pMenu->SetDefaultItem(0x8062,FALSE);
    }
    m_bInMenu = true;
    pMenu->TrackPopupMenu(TPM_RIGHTBUTTON,pt.x,pt.y,GetParent()->GetParent());
    m_bInMenu = false;
}
bool CGDBEditListViewList::SetHeader(CGDBEditListViewHeader* pHeader)
{
    if(m_pHeader)
        return false;
    m_pHeader = pHeader;
    return true;
}
bool CGDBEditListViewList::SetScrollBar(CScrollBar* pScrollBar)
{
    if(m_pScrollBar)
        return false;
    m_pScrollBar = pScrollBar;
    SCROLLINFO si = {0};
    si.cbSize = sizeof(si);
    si.fMask = SIF_PAGE;
    si.nPage = 20;
    m_pScrollBar->SetScrollInfo(&si);
    return true;
}
int CGDBEditListViewList::FindAttribute(IGDBEditTypeView* pView)
{
    for(uint32 i=0;i<m_AttribList.size();++i)
        if(m_AttribList[i].m_View.m_pView == pView)
            return i;
    return -1;
}
IGDBEditTypeView* CGDBEditListViewList::GetAttribute(int iIndex)
{
#line 1145
    LTASSERT(iIndex >= 0,"CGDBEditListViewList::GetAttribute");
    LTASSERT(iIndex < (int32)m_AttribList.size(),"CGDBEditListViewList::GetAttribute");
    return m_AttribList[iIndex].m_View.m_pView;
}
int CGDBEditListViewList::GetItemRect(int iIndex, LPRECT prcItem)
{
#line 1180
    LTASSERT(prcItem,"CGDBEditListViewList::GetItemRect");
    CRect rc;
    GetClientRect(&rc);
    int nBottom = 20*m_nScroll;
    uint32 i;
    for(i=0;i<m_AttribList.size();++i)
    {
        nBottom += m_AttribList[i].m_nHeight;
        if(i == iIndex)
            break;
    }
    if(i == m_AttribList.size())
        return -1;
    rc.bottom = nBottom;
    rc.top = nBottom-m_AttribList[i].m_nHeight;
    *prcItem = rc;
    return i;
}
int CGDBEditListViewList::HitTest(CPoint pt)
{
    CRect rc;
    GetClientRect(&rc);
    if(!rc.PtInRect(pt))
        return -1;
    for(uint32 i=0;i<m_AttribList.size();++i)
    {
        CRect rcItem;
        GetItemRect(i,&rcItem);
        if(rcItem.PtInRect(pt))
            return i;
    }
    return -1;
}
void CGDBEditListViewList::UpdateScrollBar()
{
    if(!m_pScrollBar)
        return;
    CRect rc;
    GetClientRect(&rc);
    uint32 nHeight = 0;
    for(uint32 i=0;i<m_AttribList.size();++i)
        nHeight += m_AttribList[i].m_nHeight;
    m_nMaxScroll = nHeight-rc.Height();
    if(m_nMaxScroll <= 0)
    {
        m_nScroll = 0;
        m_pScrollBar->SetScrollPos(0,FALSE);
        m_pScrollBar->EnableScrollBar(ESB_DISABLE_BOTH);
        return;
    }
    m_nMaxScroll = max(m_nMaxScroll,20);
    int nSteps = m_nMaxScroll/20;
    if(m_nMaxScroll%20)
        ++nSteps;
    m_nMaxScroll = nSteps;
    m_pScrollBar->EnableScrollBar(ESB_ENABLE_BOTH);
    int nPage = rc.Height()/20;
    int nLines = nHeight/20;
    nPage = min(nLines,nPage);
    int nMax = nLines-1;
    SCROLLINFO si = {0};
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE|SIF_PAGE;
    si.nPage = min(nPage,nMax+1);
    si.nMax = nMax;
    si.nMin = 0;
    m_pScrollBar->SetScrollInfo(&si);
    m_nScroll = max(-m_nMaxScroll,m_nScroll);
    m_nScroll = min(0,max(-m_nMaxScroll,m_nScroll));
    m_pScrollBar->SetScrollPos(-m_nScroll);
    Invalidate();
}
void CGDBEditListViewList::MakeRectVisible(LPRECT prcArea)
{
    if(!prcArea)
    {
#line 1504
        LTASSERT(prcArea,"CGDBEditListViewList::MakeRectVisible");
        return;
    }
    CRect rcArea(prcArea),rc;
    GetClientRect(&rc);
    rc.OffsetRect(0,-20*m_nScroll);
    if(rc.left <= rcArea.left && rc.right >= rcArea.right && rc.top <= rcArea.top && rc.bottom >= rcArea.bottom)
        return;
    if(rc.top > rcArea.top)
    {
        int nOffset = rc.top-rcArea.top;
        if(nOffset)
            m_nScroll += nOffset/20;
    }
    else if(rc.bottom < rcArea.bottom)
    {
        int nOffset = rc.bottom-rcArea.bottom;
        if(nOffset)
            m_nScroll += (int)floor(nOffset*0.05f);
    }
    else
    {
#line 1540
        LTERROR("CGDBEditListViewList::MakeRectVisible");
    }
    m_nScroll = min(0,max(-m_nMaxScroll,m_nScroll));
    m_pScrollBar->SetScrollPos(-m_nScroll);
    Invalidate();
}
void CGDBEditListViewList::MeasureAttribute(int iIndex)
{
#line 1098
    LTASSERT(iIndex >= 0,"CGDBEditListViewList::MeasureAttribute");
    LTASSERT(iIndex < (int32)m_AttribList.size(),"CGDBEditListViewList::MeasureAttribute");
    if(iIndex < 0 || iIndex >= (int32)m_AttribList.size())
        return;
    int nHeight = m_AttribList[iIndex].m_nHeight;
    MEASUREITEMSTRUCT Measure = {0};
    Measure.itemID = iIndex;
    Measure.itemData = (ULONG_PTR)m_AttribList[iIndex].m_View.m_pView;
    Measure.itemHeight = m_AttribList[iIndex].m_nHeight;
    m_AttribList[iIndex].m_View.m_pView->MeasureItem(&Measure,this);
    m_AttribList[iIndex].m_nHeight = Measure.itemHeight;
    if(nHeight != Measure.itemHeight)
    {
        UpdateScrollBar();
        Invalidate();
    }
}
void CGDBEditListViewList::MeasureAttribute(IGDBEditTypeView* pView)
{
    int iIndex = FindAttribute(pView);
    if(iIndex >= 0)
        MeasureAttribute(iIndex);
}
// Remembers the view of the selected attribute, the previous one loses its selection
void CGDBEditListViewList::UpdateSelectedView()
{
    IGDBEditTypeView* pView = NULL;
    if(m_nSelectedItem != -1)
        pView = GetAttribute(m_nSelectedItem);
    if(m_pSelectedView != pView)
    {
        if(m_pSelectedView)
            m_pSelectedView->ClearSelected();
        m_pSelectedView = pView;
    }
}
// Scrolls to the part of the selected attribute that is edited
bool CGDBEditListViewList::MakeSelectionVisible()
{
    if(m_nSelectedItem < 0)
        return false;
    IGDBEditTypeView* pView = GetAttribute(m_nSelectedItem);
    if(!pView)
        return false;
    CRect rc;
    GetItemRect(m_nSelectedItem,&rc);
    rc.OffsetRect(0,-20*m_nScroll);
    pView->AdjustEditRect(rc);
    MakeRectVisible(&rc);
    return true;
}
int CGDBEditListViewList::AddAttribute(IGDBEditTypeView* pView)
{
    int iIndex = m_AttribList.size();
    m_AttribList.push_back(SListViewItem(pView,iIndex));
    MEASUREITEMSTRUCT Measure = {0};
    Measure.itemData = (ULONG_PTR)pView;
    Measure.itemID = iIndex;
    Measure.itemHeight = 20;
    pView->MeasureItem(&Measure,this);
    m_AttribList[iIndex].m_nHeight = Measure.itemHeight;
    Invalidate();
    UpdateScrollBar();
    return iIndex;
}
int CGDBEditListViewList::InsertAttribute(int iIndex,IGDBEditTypeView* pView)
{
#line 1023
    LTASSERT(iIndex >= 0,"CGDBEditListViewList::DeleteAttribute");
    if(iIndex >= (int32)m_AttribList.size())
    {
        iIndex = m_AttribList.size();
        m_AttribList.push_back(SListViewItem(pView,iIndex));
    }
    else
    {
        m_AttribList.insert(m_AttribList.begin()+iIndex,SListViewItem(pView,iIndex));
        for(uint32 i=iIndex+1;i<m_AttribList.size();++i)
        {
            SListViewItem& Item = m_AttribList[i];
            SListViewRef& Ref = Item.m_View;
            ++Ref.m_nIndex;
        }
    }
    MEASUREITEMSTRUCT Measure = {0};
    Measure.itemData = (ULONG_PTR)pView;
    Measure.itemID = iIndex;
    Measure.itemHeight = 20;
    pView->MeasureItem(&Measure,this);
    m_AttribList[iIndex].m_nHeight = Measure.itemHeight;
    if(m_nSelectedItem == iIndex)
        ++m_nSelectedItem;
    Invalidate();
    UpdateScrollBar();
    return iIndex;
}
bool CGDBEditListViewList::AddItem(IGDBEditTypeView* pView)
{
    if(!pView)
    {
#line 222
        LTASSERT(pView,"CGDBEditListViewList::AddItem");
        return false;
    }
    if(AddAttribute(pView) != -1)
        return true;
    return false;
}
bool CGDBEditListViewList::InsertItem(IGDBEditTypeView* pView,int iIndex)
{
    if(!pView)
    {
#line 235
        LTASSERT(pView,"CGDBEditListViewList::InsertItem");
        return false;
    }
    if(InsertAttribute(iIndex,pView) != -1)
        return true;
    return false;
}
void CGDBEditListViewList::DeleteAttribute(int iIndex)
{
#line 1082
    LTASSERT(iIndex >= 0,"CGDBEditListViewList::DeleteAttribute");
    LTASSERT(iIndex < (int32)m_AttribList.size(),"CGDBEditListViewList::DeleteAttribute");
    m_AttribList.erase(m_AttribList.begin()+iIndex);
    if(m_nSelectedItem == iIndex)
        SetSelection(max(0,m_nSelectedItem-1));
    Invalidate();
    UpdateScrollBar();
}
bool CGDBEditListViewList::RemoveView(IGDBEditTypeView* pView)
{
    if(m_pSelectedView == pView)
        m_pSelectedView = NULL;
    int iIndex = FindAttribute(pView);
    if(iIndex == -1)
        return false;
    DeleteAttribute(iIndex);
    return true;
}
void CGDBEditListViewList::DeleteAll()
{
    while(m_AttribList.size())
        DeleteAttribute(0);
}
void CGDBEditListViewList::SetSelection(int iIndex)
{
    if(iIndex == m_nSelectedItem)
        return;
    if(m_nSelectedItem != -1 && m_nSelectedItem < (int32)m_AttribList.size())
        m_AttribList[m_nSelectedItem].m_dwFlags &= ~(ODS_SELECTED|ODS_FOCUS);
    if(iIndex == -1)
    {
        m_nSelectedItem = -1;
        ((CBaseFrame*)GetParent()->GetParent())->ClearHtml();
        Invalidate();
        return;
    }
    m_nSelectedItem = max(-1,min((int32)m_AttribList.size()-1,iIndex));
    if(m_nSelectedItem != -1)
        m_AttribList[m_nSelectedItem].m_dwFlags |= ODS_SELECTED|ODS_FOCUS;
    UpdateHelp();
    UpdateSelectedView();
}
bool CGDBEditListViewList::OnViewResult(int nResult,IGDBEditTypeView* pView)
{
    int iIndex = FindAttribute(pView);
    if(iIndex == -1)
    {
        switch(nResult)
        {
        case IGDBEditTypeView::RESULT_RESIZED:
            {
                for(uint32 i=0;i<m_AttribList.size();++i)
                    MeasureAttribute(i);
            }
            break;
        case IGDBEditTypeView::RESULT_REDRAW:
            Invalidate();
            break;
        }
    }
    else
    {
        switch(nResult)
        {
        case IGDBEditTypeView::RESULT_RESIZED:
            MeasureAttribute(iIndex);
            break;
        case IGDBEditTypeView::RESULT_REDRAW:
            Invalidate();
            break;
        }
    }
    return true;
}
void CGDBEditListViewList::BeginEdit(int nChar)
{
    int iIndex = m_nSelectedItem;
    if(iIndex == -1)
        return;
    CGDBEditListView* pParent = (CGDBEditListView*)GetParent();
    if(!pParent)
        return;
    IGDBEditTypeView* pView = GetAttribute(iIndex);
    if(!pView)
        return;
    int nItem = pView->GetSelected();
    if(nItem == -1 || !pView->CanEdit() || (pParent->m_dwFlags & CGDBEditListView::FLAG_EDITING))
        return;
    CRect rcItem;
    GetItemRect(iIndex,&rcItem);
    CRect rc = pView->GetSubItemRect(rcItem,nItem);
    rc.InflateRect(-1,0);
    ++rc.top;
    --rc.bottom;
    pView->SkipItemNumber(rc);
    pParent->m_dwFlags |= CGDBEditListView::FLAG_EDITING;
    pParent->m_pEditView = pView;
    int nResult = pView->BeginEdit(this,rc,nChar,-1);
    switch(nResult)
    {
    case 4:
        MeasureAttribute(m_nSelectedItem);
    case IGDBEditTypeView::RESULT_CHANGED:
        pParent->m_dwFlags &= ~CGDBEditListView::FLAG_EDITING;
        Invalidate();
        break;
    default:
        OnViewResult(nResult,pView);
        break;
    }
}
void CGDBEditListViewList::EndEdit(bool bClearSelection,bool bUnused)
{
    if(!::IsWindow(GetSafeHwnd()))
        return;
    CGDBEditListView* pParent = (CGDBEditListView*)GetParent();
    if(!pParent)
        return;
    if((pParent->m_dwFlags & CGDBEditListView::FLAG_EDITING) && pParent->m_pEditView)
    {
        IGDBEditTypeView* pView = pParent->m_pEditView;
        pParent->m_dwFlags &= ~CGDBEditListView::FLAG_EDITING;
        int nResult = pView->EndEdit(this);
        if(bClearSelection)
            pView->ClearSelected();
        if(nResult)
            OnViewResult(nResult,pView);
    }
}
// Is the window neither in the list nor one of its editing windows?
bool CGDBEditListViewList::IsForeignWindow(HWND hWnd)
{
    if(::IsChild(GetSafeHwnd(),hWnd))
        return false;
    for(uint32 i=0;i<m_aEditWindows.size();++i)
    {
        if(m_aEditWindows[i]->GetSafeHwnd() == hWnd)
            return false;
        if(::IsChild(m_aEditWindows[i]->GetSafeHwnd(),hWnd))
            return false;
    }
    return true;
}
LRESULT CGDBEditListViewList::OnCallWndProc(int nCode,WPARAM wParam,LPARAM lParam)
{
    if(!::IsWindow(GetSafeHwnd()) || m_bDropDownOpen)
        return 0;
    CWPSTRUCT* pMsg = (CWPSTRUCT*)lParam;
    switch(pMsg->message)
    {
    case WM_ACTIVATEAPP:
        if(::GetParent(pMsg->hwnd) || wParam)
            break;
        if(IsForeignWindow(pMsg->hwnd))
        {
            EndEdit(true,true);
            Invalidate();
        }
        break;
    case WM_HSCROLL:
    case WM_VSCROLL:
        if(IsForeignWindow(pMsg->hwnd))
        {
            EndEdit(true,true);
            Invalidate();
        }
        break;
    }
    return 0;
}
LRESULT CGDBEditListViewList::OnMouseProc(int nCode,WPARAM wParam,LPARAM lParam)
{
    if(!::IsWindow(GetSafeHwnd()) || m_bDropDownOpen)
        return 0;
    MOUSEHOOKSTRUCT* pMouse = (MOUSEHOOKSTRUCT*)lParam;
    switch(wParam)
    {
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONDBLCLK:
    case WM_NCMBUTTONDOWN:
    case WM_NCMBUTTONDBLCLK:
        if(IsForeignWindow(pMouse->hwnd))
        {
            EndEdit(true,false);
            Invalidate();
        }
        break;
    }
    return 0;
}
void CGDBEditListViewList::DrawSingleAttribute(int iIndex,DRAWITEMSTRUCT* pDraw)
{
    HDC hDC = NULL;
#line 171
    LTASSERT(iIndex >= 0,"CGDBEditListViewList::DrawSingleAttribute");
    LTASSERT(iIndex < (int32)m_AttribList.size(),"CGDBEditListViewList::DrawSingleAttribute");
    SDrawItem Draw;
    GetItemRect(iIndex,&Draw.rcItem);
    CRect rcItem(&Draw.rcItem);
    CRect rcClient;
    GetClientRect(&rcClient);
    CRect rcIntersect;
    if(!rcIntersect.IntersectRect(&rcItem,&rcClient))
        return;
    if(pDraw)
    {
        Draw.hDC = pDraw->hDC;
        Draw.itemAction = ODA_DRAWENTIRE;
    }
    else
    {
        hDC = ::GetDC(GetSafeHwnd());
        Draw.hDC = hDC;
        Draw.itemAction = ODA_SELECT;
    }
    Draw.hwndItem = GetSafeHwnd();
    Draw.itemState = m_AttribList[iIndex].m_dwFlags;
    Draw.itemData = (ULONG_PTR)m_AttribList[iIndex].m_View.m_pView;
    Draw.itemID = iIndex;
    m_AttribList[iIndex].m_View.m_pView->DrawItem(&Draw,this);
    m_AttribList[iIndex].m_View.m_pView->DrawItemFrame(&Draw,this);
    if(hDC)
        ::ReleaseDC(GetSafeHwnd(),hDC);
}
void CGDBEditListViewList::OnPaint()
{
    CPaintDC dc(this);
    DRAWITEMSTRUCT Draw = {0};
    CRect rc;
    GetClientRect(&rc);
    CRect rcIcons(rc);
    rcIcons.right = 18;
    rc.left = 18;
    m_Surface.GetCDC()->FillSolidRect(&rc,GetSysColor(COLOR_WINDOW));
    m_Surface.GetCDC()->FillSolidRect(&rcIcons,g_GDIMgr.GetColor(1));
    HDC hDC = m_Surface.GetDC();
    Draw.hDC = hDC;
    CRect rcItem(rc);
    rcItem.OffsetRect(0,-20*m_nScroll);
    for(uint32 i=0;i<m_AttribList.size();++i)
        DrawSingleAttribute(i,&Draw);
    CPen Pen(PS_SOLID,1,GetSysColor(COLOR_BTNSHADOW));
    HGDIOBJ hPen = SelectObject(hDC,Pen);
    MoveToEx(hDC,rcIcons.right,rcIcons.top,NULL);
    LineTo(hDC,rcIcons.right,rcIcons.bottom);
    SelectObject(hDC,hPen);
    BitBlt(dc,0,0,m_Surface.GetBitmap().bmWidth,m_Surface.GetBitmap().bmHeight,m_Surface.GetDC(),0,0,SRCCOPY);
}
int CGDBEditListViewList::OnCreate(LPCREATESTRUCT pcs)
{
    return CWnd::OnCreate(pcs)==-1 ? -1 : 0;
}
BOOL CGDBEditListViewList::OnEraseBkgnd(CDC* pDC)
{
    return TRUE;
}
void CGDBEditListViewList::OnSize(UINT nType,int cx,int cy)
{
    EndEdit(false,true);
    CWnd::OnSize(nType,cx,cy);
    m_Surface.Create(max(1,cx),max(1,cy),32);
    UpdateScrollBar();
    for(uint32 i=0;i<m_AttribList.size();++i)
        MeasureAttribute(i);
}
void CGDBEditListViewList::OnVScroll(UINT nCode,UINT nPos,CScrollBar* pScrollBar)
{
    EndEdit(false,true);
    switch(nCode)
    {
    case SB_TOP:
        m_nScroll = 0;
        break;
    case SB_BOTTOM:
        m_nScroll = -m_nMaxScroll;
        break;
    case SB_LINEDOWN:
        --m_nScroll;
        break;
    case SB_LINEUP:
        ++m_nScroll;
        break;
    case SB_PAGEDOWN:
        m_nScroll -= 5;
        break;
    case SB_PAGEUP:
        m_nScroll += 5;
        break;
    case SB_THUMBPOSITION:
        m_nScroll = -(int)nPos;
        break;
    case SB_THUMBTRACK:
        m_nScroll = -(int)nPos;
        break;
    }
    m_nScroll = min(0,max(-m_nMaxScroll,m_nScroll));
    m_nScroll = min(0,max(-m_nMaxScroll,m_nScroll));
    m_pScrollBar->SetScrollPos(-m_nScroll);
    Invalidate();
}
BOOL CGDBEditListViewList::OnMouseWheel(UINT nFlags,short zDelta,CPoint pt)
{
    CGDBEditListView* pParent = (CGDBEditListView*)GetParent();
    if(pParent && !((pParent->m_dwFlags & CGDBEditListView::FLAG_EDITING) && pParent->m_pEditView) && m_pScrollBar->IsWindowEnabled())
    {
        EndEdit(false,true);
        m_nScroll += zDelta/WHEEL_DELTA;
        m_nScroll = min(0,max(-m_nMaxScroll,m_nScroll));
        m_nScroll = min(0,max(-m_nMaxScroll,m_nScroll));
        m_pScrollBar->SetScrollPos(-m_nScroll);
        Invalidate();
    }
    return CWnd::OnMouseWheel(nFlags,zDelta,pt);
}
void CGDBEditListViewList::OnLButtonDown(UINT nFlags,CPoint pt)
{
    if(m_bInMenu)
    {
        CWnd::OnLButtonDown(nFlags,pt);
        return;
    }
    int iIndex = HitTest(pt);
    SetSelection(iIndex);
    if(iIndex != -1)
    {
        IGDBEditTypeView* pView = GetAttribute(iIndex);
        if(pView)
        {
            CRect rc;
            GetItemRect(iIndex,&rc);
            int nResult = pView->OnLButtonDown(pt,rc,this);
            switch(nResult)
            {
            case IGDBEditTypeView::RESULT_NONE:
                break;
            case IGDBEditTypeView::RESULT_EDITING:
                return;
            default:
                OnViewResult(nResult,pView);
                return;
            }
        }
    }
    else
        EndEdit(false,true);
    CWnd::OnLButtonDown(nFlags,pt);
}
void CGDBEditListViewList::OnRButtonDown(UINT nFlags,CPoint pt)
{
    if(m_bInMenu)
    {
        CWnd::OnRButtonDown(nFlags,pt);
        return;
    }
    int iIndex = HitTest(pt);
    if(iIndex != -1)
    {
        IGDBEditTypeView* pView = GetAttribute(iIndex);
        if(pView)
        {
            SetSelection(iIndex);
            CRect rc;
            GetItemRect(iIndex,&rc);
            int nResult = pView->OnRButtonDown(pt,rc,this);
            switch(nResult)
            {
            case IGDBEditTypeView::RESULT_NONE:
                break;
            case IGDBEditTypeView::RESULT_EDITING:
                return;
            default:
                OnViewResult(nResult,pView);
                return;
            }
            int nSelected = pView->GetSelected();
            if(nSelected == -1)
                ShowItemMenu(iIndex);
            else
                ShowValueMenu(iIndex);
        }
    }
    CWnd::OnRButtonDown(nFlags,pt);
}
void CGDBEditListViewList::OnLButtonDblClk(UINT nFlags,CPoint pt)
{
    if(m_bInMenu)
    {
        CWnd::OnLButtonDblClk(nFlags,pt);
        return;
    }
    int iIndex = HitTest(pt);
    SetSelection(iIndex);
    if(iIndex != -1)
    {
        IGDBEditTypeView* pView = GetAttribute(iIndex);
        if(pView)
        {
            CRect rc;
            GetItemRect(iIndex,&rc);
            int nResult = pView->OnLButtonDblClk(pt,rc,this);
            switch(nResult)
            {
            case IGDBEditTypeView::RESULT_EDITING:
                return;
            default:
                OnViewResult(nResult,pView);
                break;
            }
        }
    }
    CWnd::OnLButtonDblClk(nFlags,pt);
}
void CGDBEditListViewList::OnSetFocus(CWnd* pWnd)
{
    CWnd::OnSetFocus(pWnd);
}
void CGDBEditListViewList::OnKillFocus(CWnd* pWnd)
{
    if(m_pSelectedView && !IsChild(pWnd))
    {
        m_pSelectedView->ClearSelected();
        m_pSelectedView=NULL;
    }
    CWnd::OnKillFocus(pWnd);
}
BOOL CGDBEditListViewList::OnKey(UINT nChar,UINT nRepCnt,UINT nFlags)
{
    if(GetSelected() != -1)
    {
        int nResult = m_AttribList[GetSelected()].m_View.GetView()->OnKeyDown(nChar,nRepCnt,nFlags,this);
        if(nResult)
        {
            if(OnViewResult(nResult,m_AttribList[GetSelected()].m_View.GetView()))
                return TRUE;
        }
    }
    switch(nChar)
    {
    case VK_DOWN:
        if(GetAsyncKeyState(VK_CONTROL))
            break;
        {
            if(GetSelected() != -1)
            {
                int nItem = GetSelected();
                IGDBEditTypeView* pView = GetAttribute(nItem);
                if(pView && (pView->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED))
                {
                    if(pView->SelectNext())
                        Invalidate(FALSE);
                    else
                    {
                        if(nItem+1 < GetAttributeCount())
                        {
                            pView->ClearSelected();
                            SetSelection(nItem+1);
                            pView = GetAttribute(GetSelected());
                            if(pView && (pView->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED))
                                pView->SelectNext();
                            Invalidate(FALSE);
                        }
                    }
                }
                else
                {
                    if(nItem+1 < GetAttributeCount())
                    {
                        SetSelection(nItem+1);
                        pView = GetAttribute(GetSelected());
                        if(pView && (pView->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED))
                            pView->SelectNext();
                        Invalidate(FALSE);
                    }
                }
            }
            else
            {
                if(GetAttributeCount() > 0)
                {
                    SetSelection(0);
                    IGDBEditTypeView* pView = GetAttribute(GetSelected());
                    if(pView && (pView->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED))
                        pView->SelectNext();
                    Invalidate(FALSE);
                }
            }
        }
        MakeSelectionVisible();
        break;
    case VK_UP:
        if(GetAsyncKeyState(VK_CONTROL))
            break;
        {
            if(GetSelected() != -1)
            {
                int nItem = GetSelected();
                IGDBEditTypeView* pView = GetAttribute(nItem);
                if(pView && (pView->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED))
                {
                    if(pView->SelectPrev())
                        Invalidate(FALSE);
                    else
                    {
                        if(nItem > 0)
                        {
                            pView->ClearSelected();
                            SetSelection(nItem-1);
                            pView = GetAttribute(GetSelected());
                            if(pView && (pView->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED))
                                pView->SelectPrev();
                            Invalidate(FALSE);
                        }
                    }
                }
                else
                {
                    if(nItem > 0)
                    {
                        SetSelection(nItem-1);
                        pView = GetAttribute(GetSelected());
                        if(pView && (pView->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED))
                            pView->SelectPrev();
                        Invalidate(FALSE);
                    }
                }
            }
            else
            {
                if(GetAttributeCount() > 0)
                {
                    SetSelection(GetAttributeCount()-1);
                    IGDBEditTypeView* pView = GetAttribute(GetSelected());
                    if(pView && (pView->m_dwFlags & IGDBEditTypeView::FLAG_EXPANDED))
                        pView->SelectPrev();
                    Invalidate(FALSE);
                }
            }
        }
        MakeSelectionVisible();
        break;
    case VK_LEFT:
        if(GetSelected() != -1)
        {
            IGDBEditTypeView* pView = GetAttribute(GetSelected());
            if(pView)
            {
                pView->SetExpanded(false);
                OnViewResult(IGDBEditTypeView::RESULT_RESIZED,pView);
            }
        }
        break;
    case VK_RIGHT:
        if(GetSelected() != -1)
        {
            IGDBEditTypeView* pView = GetAttribute(GetSelected());
            if(pView)
            {
                pView->SetExpanded(true);
                OnViewResult(IGDBEditTypeView::RESULT_RESIZED,pView);
            }
        }
        break;
    case VK_RETURN:
    case VK_F3:
        BeginEdit(1);
        return TRUE;
    case VK_SPACE:
        if(GetSelected() != -1)
        {
            IGDBEditTypeView* pView = GetAttribute(GetSelected());
            if(pView)
            {
                pView->SetExpanded(!pView->IsExpanded());
                OnViewResult(IGDBEditTypeView::RESULT_RESIZED,pView);
            }
        }
        break;
    case VK_HOME:
        OnVScroll(SB_TOP,0,NULL);
        break;
    case VK_END:
        OnVScroll(SB_BOTTOM,0,NULL);
        break;
    case VK_PRIOR:
        OnVScroll(SB_PAGEUP,0,NULL);
        break;
    case VK_NEXT:
        OnVScroll(SB_PAGEDOWN,0,NULL);
        break;
    case VK_TAB:
        {
            CView* pTreeView = ((CMainFrame*)AfxGetMainWnd())->m_pTreeView;
            ((CFrameWnd*)AfxGetMainWnd())->SetActiveView(pTreeView);
        }
        break;
    }
    return FALSE;
}
BOOL CGDBEditListViewList::TranslateMessage(MSG* pMsg)
{
    switch(pMsg->message)
    {
    case WM_KEYDOWN:
        return OnKey(pMsg->wParam,LOWORD(pMsg->lParam),pMsg->lParam);
    case WM_MOUSEWHEEL:
        return OnMouseWheel(LOWORD(pMsg->wParam),HIWORD(pMsg->wParam),CPoint((short)LOWORD(pMsg->lParam),(short)HIWORD(pMsg->lParam)));
    }
    return FALSE;
}

// Shows the help of the selected attribute
void CGDBEditListViewList::UpdateHelp()
{
    if (m_nSelectedItem == -1)
        return;
    IGDBEditTypeView* pView = m_AttribList[m_nSelectedItem].m_View.m_pView;
    CGDBEditType* pAttrib = pView->GetParentType();
    CString sHelp;
    pAttrib->GetHelp(this, sHelp);
    CString sHtml;
    theApp.FormatAttribHtml(sHtml, pAttrib->GetName(), sHelp, pAttrib->GetComment(), pAttrib->m_pParentRecord->GetComment());
    ((CBaseFrame*)GetParent()->GetParent())->ShowHtml(sHtml);
}

struct SCompareAttributes
{
    SCompareAttributes(GDBEditCompareViewsFn pFn,uint32 n1,uint32 n2) : m_pFn(pFn), m_n1(n1), m_n2(n2) {}
    bool operator()(const SListViewItem& A,const SListViewItem& B) const { return m_pFn(A.m_View,B.m_View,m_n1,m_n2) < 0; }

    GDBEditCompareViewsFn m_pFn;
    uint32 m_n1;
    uint32 m_n2;
};
bool CGDBEditListViewList::Sort(GDBEditCompareViewsFn pFn,uint32 n1,uint32 n2)
{
    std::sort(m_AttribList.begin(),m_AttribList.end(),SCompareAttributes(pFn,n1,n2));
    for(uint32 i=0;i<m_AttribList.size();++i)
        m_AttribList[i].m_View.m_pView->SortChildren(pFn,n1,n2);
    Invalidate();
    return true;
}
