#include "stdafx.h"
#include "GDBEditGDIMgr.h"
#include "GDBEdit.h"

CGDBEditGDIMgr* CGDBEditGDIMgr::m_pSingleton = NULL;
CGDBEditGDIMgr g_GDIMgr;

// Names reconstructed from the color calculations.
COLORREF CGDBEditGDIMgr::Darken(int nAmount, COLORREF cr)
{
    int r = MulDiv(GetRValue(cr), 255-nAmount, 255);
    int g = MulDiv(GetGValue(cr), 255-nAmount, 255);
    int b = MulDiv(GetBValue(cr), 255-nAmount, 255);
    return RGB(r,g,b);
}
COLORREF CGDBEditGDIMgr::Lighten(int nAmount, COLORREF cr)
{
    int r = GetRValue(cr) + MulDiv(255-GetRValue(cr), nAmount, 255);
    int g = GetGValue(cr) + MulDiv(255-GetGValue(cr), nAmount, 255);
    int b = GetBValue(cr) + MulDiv(255-GetBValue(cr), nAmount, 255);
    return RGB(r,g,b);
}

CGDBEditGDIMgr::CGDBEditGDIMgr()
{
#line 29
    LTASSERT(m_pSingleton == NULL, "CGDBEditGDIMgr::CGDBEditGDIMgr");
    m_pSingleton = this;
}

CGDBEditGDIMgr::~CGDBEditGDIMgr()
{
    m_pSingleton = NULL;
}

bool CGDBEditGDIMgr::Init()
{
    m_Colors[0] = GetSysColor(COLOR_WINDOW);
    m_Colors[1] = 13160660;
    m_Colors[2] = GetSysColor(COLOR_WINDOW);
    m_Colors[3] = 15200239;
    m_Colors[4] = 14476520;
    m_Colors[5] = 13818590;
    m_Colors[1] = Darken(20, GetSysColor(COLOR_BTNFACE));
    m_Colors[3] = GetSysColor(COLOR_WINDOW);
    m_Colors[4] = Lighten(200, GetSysColor(COLOR_HIGHLIGHT));
    m_Colors[7] = Lighten(10, GetSysColor(COLOR_BTNFACE));
    m_Colors[6] = Darken(40, GetSysColor(COLOR_HIGHLIGHT));
    m_Colors[5] = Darken(10, GetSysColor(COLOR_BTNFACE));
    m_Colors[8] = Lighten(10, GetSysColor(COLOR_BTNFACE));
    m_Colors[9] = GetRValue(GetSysColor(COLOR_WINDOW)) + GetGValue(GetSysColor(COLOR_WINDOW)) + GetBValue(GetSysColor(COLOR_WINDOW)) < 384
        ? Lighten(10, GetSysColor(COLOR_WINDOW)) : Darken(10, GetSysColor(COLOR_WINDOW));
    m_Brushes[0].CreateSolidBrush(m_Colors[0]);
    m_Brushes[1].CreateSolidBrush(m_Colors[1]);
    m_Brushes[2].CreateSolidBrush(m_Colors[2]);
    m_Brushes[3].CreateSolidBrush(m_Colors[3]);
    m_Brushes[4].CreateSolidBrush(m_Colors[4]);
    m_Brushes[7].CreateSolidBrush(m_Colors[7]);
    m_Brushes[5].CreateSolidBrush(m_Colors[5]);
    m_Brushes[9].CreateSolidBrush(m_Colors[9]);
    m_SelectionPen.CreatePen(PS_SOLID,1,m_Colors[6]);
    m_WindowPen.CreatePen(PS_SOLID,1,m_Colors[0]);
    m_LightBorderPen.CreatePen(PS_SOLID,1,0xF3F5F7);
    m_DarkBorderPen.CreatePen(PS_SOLID,1,0x94A4AB);
    m_IconRect.SetRect(0,1,16,16);

    LOGFONT Symbol;
    NONCLIENTMETRICS Metrics;
    memset(&Metrics.iBorderWidth,0,sizeof(Metrics)-sizeof(Metrics.cbSize));
    Metrics.cbSize = sizeof(Metrics);
    SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(Metrics), &Metrics, 0);
    Symbol = Metrics.lfStatusFont;
    LTStrCpy(Symbol.lfFaceName, L"Symbol", LF_FACESIZE);
    HDC hDC = ::GetDC(NULL);
    Symbol.lfHeight = -MulDiv(12, GetDeviceCaps(hDC, LOGPIXELSY), 72);
    ::ReleaseDC(NULL,hDC);
    m_NormalFont.CreateFontIndirect(&Metrics.lfStatusFont);
    Metrics.lfStatusFont.lfWeight = FW_BOLD;
    m_BoldFont.CreateFontIndirect(&Metrics.lfStatusFont);
    Metrics.lfStatusFont.lfWeight = FW_NORMAL;
    Metrics.lfStatusFont.lfItalic = TRUE;
    m_ItalicFont.CreateFontIndirect(&Metrics.lfStatusFont);
    Metrics.lfStatusFont.lfWeight = FW_BOLD;
    Metrics.lfStatusFont.lfItalic = TRUE;
    m_BoldItalicFont.CreateFontIndirect(&Metrics.lfStatusFont);
    m_SymbolFont.CreateFontIndirect(&Symbol);
    Symbol.lfWeight = FW_BOLD;
    m_BoldSymbolFont.CreateFontIndirect(&Symbol);
    m_Images.Create(16,16,ILC_COLOR24 | ILC_MASK,0,0);
    m_MainMenu.LoadMenu(145);
    m_SchemaMenu.LoadMenu(182);
    m_RecordMenu.LoadMenu(247);
    CBitmap TreeBitmap;
    TreeBitmap.LoadBitmap(144);
    m_TreeImages.Create(16,16,ILC_COLOR24 | ILC_MASK,2,0);
    m_TreeImages.Add(&TreeBitmap, RGB(255,0,255));
    CBitmap ListBitmap;
    ListBitmap.LoadBitmap(150);
    m_ListImages.Create(16,16,ILC_COLOR24 | ILC_MASK,0,0);
    m_ListImages.Add(&ListBitmap,RGB(255,0,255));
    return true;
}


CMenu* CGDBEditGDIMgr::GetRecordMenu()
{
    if(theApp.m_dwFlags & 0x20)
        return &m_SchemaMenu;
    return &m_RecordMenu;
}
