#include "stdafx.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"

IMPLEMENT_DYNAMIC(CGDBEditListViewHeader, CWnd)
BEGIN_MESSAGE_MAP(CGDBEditListViewHeader, CWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONDOWN()
    ON_WM_SETFOCUS()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
END_MESSAGE_MAP()

CString CGDBEditListViewHeader::m_sClassName;

SListViewColumn::SListViewColumn(const wchar_t* szName, int nWidth, int nImage)
{
    m_sName = szName;
    m_nImage = nImage;
    m_nWidth = nWidth;
}

CGDBEditListViewHeader::CGDBEditListViewHeader()
{
    m_dwFlags = 0;
    m_nPressedColumn = -1;
    if(m_sClassName.IsEmpty())
        m_sClassName = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW, LoadCursor(NULL, IDC_ARROW), (HBRUSH)(COLOR_WINDOW+1), NULL);
}

CGDBEditListViewHeader::~CGDBEditListViewHeader()
{
}

bool CGDBEditListViewHeader::Layout(HDLAYOUT* phdl)
{
#line 336
    LTASSERT(phdl, "CGDBEditListViewHeader::Layout");
    phdl->pwpos->cx = phdl->prc->right - phdl->prc->left;
    phdl->pwpos->cy = 20;
    phdl->pwpos->x = 0;
    phdl->pwpos->y = 0;
    return true;
}

BOOL CGDBEditListViewHeader::PreTranslateMessage(MSG* pMsg)
{
    if(IsWindow(m_ToolTip.GetSafeHwnd()))
        m_ToolTip.RelayEvent(pMsg);
    return CWnd::PreTranslateMessage(pMsg);
}

int CGDBEditListViewHeader::OnCreate(LPCREATESTRUCT pcs)
{
    if(CWnd::OnCreate(pcs) == -1)
        return -1;
    m_nBorderColor = GetSysColor(COLOR_BTNSHADOW);
    m_nNormalColor = g_GDIMgr.GetColor(1);
    m_Background.CreateSolidBrush(m_nBorderColor);
    m_Normal.CreateSolidBrush(m_nNormalColor);
    m_Highlight.CreateSolidBrush(g_GDIMgr.GetColor(8));
    m_Images.Create(16, 16, ILC_COLOR24 | ILC_MASK | ILC_COLOR, 0, 0);
    m_ToolTip.Create(this);
    m_ToolTip.Activate(TRUE);
    NONCLIENTMETRICS Metrics = {0};
    Metrics.cbSize = sizeof(Metrics);
    SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(Metrics), &Metrics, 0);
    Metrics.lfStatusFont.lfWeight = FW_BOLD;
    m_Font.CreateFontIndirect(&Metrics.lfStatusFont);
    return 0;
}

void CGDBEditListViewHeader::OnDestroy()
{
    CWnd::OnDestroy();
}

BOOL CGDBEditListViewHeader::OnEraseBkgnd(CDC* pDC)
{
    return TRUE;
}

void CGDBEditListViewHeader::OnSetFocus(CWnd* pWnd)
{
    CWnd::OnSetFocus(pWnd);
}

void CGDBEditListViewHeader::OnMouseMove(UINT nFlags, CPoint pt)
{
    if(m_dwFlags & 1)
    {
        if(!(m_dwFlags & 2))
        {
            CRect rc;
            GetWindowRect(&rc);
            ScreenToClient(&rc);
            if(!rc.PtInRect(pt))
            {
                ReleaseCapture();
                m_dwFlags &= ~1;
            }
        }
        Invalidate();
        Default();
    }
    else
    {
        SetCapture();
        m_dwFlags |= 1;
        Invalidate();
        Default();
    }
}

void CGDBEditListViewHeader::OnLButtonDown(UINT nFlags, CPoint pt)
{
    if(m_dwFlags & 1)
    {
        int nColumn = HitTest(pt);
        if(nColumn != -1)
        {
            if(*m_aColumns[nColumn].m_sName.c_str() || m_aColumns[nColumn].m_nImage != -1)
            {
                m_nPressedColumn = nColumn;
                m_dwFlags |= 2;
                Invalidate();
            }
        }
    }
}

void CGDBEditListViewHeader::OnLButtonUp(UINT nFlags, CPoint pt)
{
    if(m_dwFlags & 1)
    {
        int nColumn = HitTest(pt);
        if(nColumn == m_nPressedColumn)
            GetParent()->SendMessage(WM_USER+100, nColumn, 0);
        m_nPressedColumn = -1;
        m_dwFlags &= ~2;
        Invalidate();
    }
}

int CGDBEditListViewHeader::GetColumnRect(int nColumn, CRect& rc)
{
    if(nColumn < 0 || nColumn >= (int)m_aColumns.size())
        return -1;
    CRect rcClient;
    GetClientRect(&rcClient);
    int nLeft = 0;
    for(int i=0; i<m_aColumns.size(); ++i)
    {
        if(nColumn == i)
            break;
        nLeft += m_aColumns[i].m_nWidth;
    }
    rcClient.left = nLeft;
    rcClient.right = nLeft + m_aColumns[nColumn].m_nWidth - 1;
    rc = rcClient;
    return nColumn;
}

int CGDBEditListViewHeader::HitTest(CPoint pt)
{
    for(uint32 i=0; i<m_aColumns.size(); ++i)
    {
        CRect rc;
        GetColumnRect(i, rc);
        if(rc.PtInRect(pt))
            return i;
    }
    return -1;
}

void CGDBEditListViewHeader::UpdateColumns()
{
    CRect rc;
    GetClientRect(&rc);
    int nWidth = 0;
    int nStretch = 0;
    for(uint32 i=0; i<m_aColumns.size(); ++i)
    {
        if(!(m_aColumns[i].m_dwFlags & 1))
            nWidth += m_aColumns[i].m_nWidth;
        else
            ++nStretch;
    }
    if(nStretch)
    {
        int nFree = rc.Width()-nWidth;
        int nSize = 0;
        if(nFree > 0)
            nSize = nFree/nStretch;
        CRect rcTool = rc;
        for(uint32 i=0; i<m_aColumns.size(); ++i)
        {
            if(m_aColumns[i].m_dwFlags & 1)
            {
                m_aColumns[i].m_nWidth = nSize;
                rcTool.right = rcTool.left + nSize;
                m_ToolTip.SetToolRect(this, i+1000, &rcTool);
                rcTool.left += nSize;
            }
            else
            {
                rcTool.right = rcTool.left + m_aColumns[i].m_nWidth;
                m_ToolTip.SetToolRect(this, i+1000, &rcTool);
                rcTool.left += m_aColumns[i].m_nWidth;
            }
        }
    }
}

int CGDBEditListViewHeader::AddColumn(const wchar_t* szName, const wchar_t* szTip, int nWidth, int nImage)
{
    if(!szName)
        return -1;
    // (the authors do not initialise m_dwFlags of the column)
    m_aColumns.push_back(SListViewColumn(szName, nWidth+1, nImage));
    int nColumn = m_aColumns.size()-1;
    if(nWidth == -1)
        m_aColumns[nColumn].m_dwFlags |= 1;
    if(szTip)
    {
        CRect rc;
        GetClientRect(&rc);
        m_ToolTip.AddTool(this, szTip, &rc, nColumn+1000);
    }
    UpdateColumns();
    return nColumn;
}

void CGDBEditListViewHeader::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    m_Surface.Create(max(1,cx), max(1,cy), 32);
    UpdateColumns();
}

void CGDBEditListViewHeader::DrawColumn(HDC hDC, int nColumn, RECT rc, uint32 dwFlags)
{
    --rc.bottom;
    SetTextColor(hDC, GetSysColor(COLOR_BTNTEXT));
    if(((*m_aColumns[nColumn].m_sName.c_str() || m_aColumns[nColumn].m_nImage != -1) && (dwFlags & 0x40)) || m_nPressedColumn == nColumn)
    {
        FillRect(hDC, &rc, m_Highlight);
        CPen Pen(PS_SOLID, 1, GetSysColor(COLOR_BTNSHADOW));
        HGDIOBJ hPen = SelectObject(hDC, Pen);
        MoveToEx(hDC, rc.left-1, rc.top, NULL);
        LineTo(hDC, rc.left-1, rc.bottom);
        MoveToEx(hDC, rc.right, rc.top, NULL);
        LineTo(hDC, rc.right, rc.bottom);
        SelectObject(hDC, hPen);
    }
    else
        FillRect(hDC, &rc, m_Normal);
    SetBkMode(hDC, TRANSPARENT);
    HGDIOBJ hFont = SelectObject(hDC, m_Font);
    if(*m_aColumns[nColumn].m_sName.c_str() || m_aColumns[nColumn].m_nImage == -1)
    {
        rc.left += 4;
        if(m_aColumns[nColumn].m_nImage != -1)
        {
            int nImage = m_aColumns[nColumn].m_nImage;
            ImageList_Draw(m_Images.GetSafeHandle(), nImage, hDC, rc.left, rc.top + (rc.bottom - rc.top - 16) / 2, ILD_NORMAL);
            rc.left += 20;
        }
        if(((dwFlags & 0x40) && m_nPressedColumn != nColumn) || (!(dwFlags & 0x40) && m_nPressedColumn == nColumn))
        {
            OffsetRect(&rc, 1, 1);
            SetTextColor(hDC, g_GDIMgr.Darken(50, GetSysColor(COLOR_BTNFACE)));
            DrawText(hDC, m_aColumns[nColumn].m_sName.c_str(), -1, &rc, DT_SINGLELINE|DT_VCENTER|DT_WORD_ELLIPSIS);
            OffsetRect(&rc, -2, -2);
            SetTextColor(hDC, GetSysColor(COLOR_BTNTEXT));
            DrawText(hDC, m_aColumns[nColumn].m_sName.c_str(), -1, &rc, DT_SINGLELINE|DT_VCENTER|DT_WORD_ELLIPSIS);
        }
        else
            DrawText(hDC, m_aColumns[nColumn].m_sName.c_str(), -1, &rc, DT_SINGLELINE|DT_VCENTER|DT_WORD_ELLIPSIS);
    }
    else
    {
        if(((dwFlags & 0x40) && m_nPressedColumn != nColumn) || (!(dwFlags & 0x40) && m_nPressedColumn == nColumn))
        {
            HICON hIcon = m_Images.ExtractIcon(m_aColumns[nColumn].m_nImage);
            ICONINFO Info = {0};
            GetIconInfo(hIcon, &Info);
            CBrush Brush(g_GDIMgr.Darken(50, GetSysColor(COLOR_BTNFACE)));
            DrawState(hDC, Brush, NULL, (LPARAM)Info.hbmMask, 0, rc.left + (rc.right - rc.left - 16) / 2 + 1, rc.top + (rc.bottom - rc.top - 16) / 2 + 1, 16, 16, DST_BITMAP|DSS_MONO);
            DestroyIcon(hIcon);
            int nImage = m_aColumns[nColumn].m_nImage;
            ImageList_Draw(m_Images.GetSafeHandle(), nImage, hDC, rc.left + (rc.right - rc.left - 16) / 2 - 1, rc.top + (rc.bottom - rc.top - 16) / 2 - 1, ILD_NORMAL);
        }
        else
        {
            int nImage = m_aColumns[nColumn].m_nImage;
            ImageList_Draw(m_Images.GetSafeHandle(), nImage, hDC, rc.left + (rc.right - rc.left - 16) / 2, rc.top + (rc.bottom - rc.top - 16) / 2, ILD_NORMAL);
        }
    }
    SelectObject(hDC,hFont);
}

void CGDBEditListViewHeader::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    FillRect(m_Surface.GetDC(), &rc, m_Background);
    CPoint pt;
    GetCursorPos(&pt);
    for(uint32 i=0; i<m_aColumns.size(); ++i)
    {
        uint32 nFlags = 0;
        CRect rcColumn;
        GetColumnRect(i,rcColumn);
        CRect rcScreen = rcColumn;
        ClientToScreen(&rcScreen);
        if(m_nPressedColumn == -1 || m_nPressedColumn == i)
        {
            if(rcScreen.PtInRect(pt))
                nFlags = 0x40;
        }
        DrawColumn(m_Surface.GetDC(),i,rcColumn,nFlags);
    }
    HGDIOBJ hPen = SelectObject(m_Surface.GetDC(), g_GDIMgr.GetDarkBorderPen());
    MoveToEx(m_Surface.GetDC(), rc.left, rc.bottom-1, NULL);
    LineTo(m_Surface.GetDC(), rc.right, rc.bottom-1);
    SelectObject(m_Surface.GetDC(),hPen);
    BitBlt(dc,0,0,m_Surface.GetBitmap().bmWidth,m_Surface.GetBitmap().bmHeight,m_Surface.GetDC(),0,0,SRCCOPY);
}
