#ifndef __GDBEDITGDIMGR_H__
#define __GDBEDITGDIMGR_H__

// Descriptive member names are reconstructed.
class CGDBEditGDIMgr
{
public:
    CGDBEditGDIMgr();
    ~CGDBEditGDIMgr();
    bool Init();
    CMenu* GetRecordMenu();
    static CGDBEditGDIMgr* GetSingleton() { return m_pSingleton; }

    // (inline: the handle is loaded before the other arguments)
    COLORREF GetColor(int nColor) { return m_Colors[nColor]; }
    CImageList& GetTreeImages() { return m_TreeImages; }
    CImageList& GetListImages() { return m_ListImages; }
    HBRUSH GetBrush(int nBrush) { return m_Brushes[nBrush]; }
    HPEN GetWindowPen() { return m_WindowPen; }
    HPEN GetDarkBorderPen() { return m_DarkBorderPen; }
    HFONT GetNormalFont() { return m_NormalFont; }
    HFONT GetBoldFont() { return m_BoldFont; }

    COLORREF m_Colors[10];
    CBrush m_Brushes[10];
    CPen m_WindowPen, m_LightBorderPen, m_DarkBorderPen, m_SelectionPen;
    CRect m_IconRect;
    CFont m_NormalFont, m_BoldFont, m_ItalicFont, m_BoldItalicFont, m_SymbolFont, m_BoldSymbolFont;
    CImageList m_Images, m_TreeImages, m_ListImages;
    CMenu m_MainMenu, m_SchemaMenu, m_RecordMenu;
    COLORREF Darken(int nAmount, COLORREF cr);
    COLORREF Lighten(int nAmount, COLORREF cr);
private:
    static CGDBEditGDIMgr* m_pSingleton;
};

extern CGDBEditGDIMgr g_GDIMgr;	// (our name)

#endif
