// The column headers above the attribute list. (File and class name are the authors'; the members are ours.)
#ifndef __GDBEDITLISTVIEWHEADER_H__
#define __GDBEDITLISTVIEWHEADER_H__

#include <string>
#include <vector>
#include "GDISurface.h"

// The columns
enum
{
	COLUMN_VALUE,
	COLUMN_NAME,
	COLUMN_TYPE,
	COLUMN_BUILD,
	COLUMN_LOCKUSER,
	COLUMN_LOCKED,
	COLUMN_INHERITED,
	COLUMN_OVERRIDE,
	COLUMN_TODO,
	COLUMN_PLACEHOLDER
};

struct SListViewColumn
{
	SListViewColumn(const wchar_t* szName, int nWidth, int nImage);
    uint32 m_dwFlags;
	std::wstring	m_sName;
	int				m_nImage;
	int				m_nWidth;
};

class CGDBEditListViewHeader : public CWnd
{
    DECLARE_DYNAMIC(CGDBEditListViewHeader)
    DECLARE_MESSAGE_MAP()
public:
    CGDBEditListViewHeader();
    virtual ~CGDBEditListViewHeader();
    bool Layout(HDLAYOUT* phdl);
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    uint32 GetNumColumns() const { return m_aColumns.size(); }
    int GetColumnRect(int nColumn, CRect& rc);
    int AddColumn(const wchar_t* szName, const wchar_t* szTip, int nWidth, int nImage);
    int HitTest(CPoint pt);
    void UpdateColumns();
    void DrawColumn(HDC hDC, int nColumn, RECT rc, uint32 dwFlags);
    static CString m_sClassName;

    std::vector<SListViewColumn> m_aColumns;
    DWORD m_dwFlags;
    COLORREF m_nBorderColor;
    COLORREF m_nNormalColor;
    CBrush m_Background, m_Normal, m_Highlight;
    CFont m_Font;
    CImageList m_Images;
    CToolTipCtrl m_ToolTip;
    CGDISurface m_Surface;
    int m_nPressedColumn;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT pcs);
    afx_msg void OnDestroy();
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnSetFocus(CWnd* pWnd);
    afx_msg void OnMouseMove(UINT nFlags, CPoint pt);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint pt);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint pt);
};

#endif
