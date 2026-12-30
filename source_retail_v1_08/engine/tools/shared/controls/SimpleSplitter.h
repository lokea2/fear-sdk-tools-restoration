//------------------------------------------------------------------
// SimpleSplitter.h
//
// A splitter bar between two child windows of any window
//
// Restored from SimpleSplitterA.lib of the FEAR SDK (engine/sdk/lib/win), which WorldEdit links. The names of
// the files, classes, functions, parameters, locals and of SPLITRETURN are the original ones (from the symbols
// and the debug build of the library); the names of the members, of the styles and of the messages are ours,
// the types are in a PDB that was not shipped.
//------------------------------------------------------------------
#ifndef __SIMPLESPLITTER_H__
#define __SIMPLESPLITTER_H__

#include <string>

class CSimpleSplitterMgr;

// The styles of a splitter. Without a direction it is found from the positions of the windows. (our names)
#define SSS_HORZ				0x0001
#define SSS_VERT				0x0002
#define SSS_NOEDGE				0x0004
#define SSS_TRACKSOLID			0x0008
#define SSS_TRACKHALFTONE		0x0010
#define SSS_CLIPCHILDREN		0x0020
#define SSS_NOTIFYPARENT		0x0040

#define SSS_DIRECTION			(SSS_HORZ | SSS_VERT)
#define SSS_TRACKMASK			(SSS_TRACKSOLID | SSS_TRACKHALFTONE)

// The messages to the parent, lParam is the splitter (our names)
#define SSM_MOVED				(WM_USER + 200)
#define SSM_BEGINTRACK			(WM_USER + 201)
#define SSM_ENDTRACK			(WM_USER + 202)

// What a split handler wants the splitter to do
enum SPLITRETURN
{
	SPLITRETURN_NOACTION	= 0,
	SPLITRETURN_UPDATE		= 1,
};

// Shows the position of the splitter while it is dragged
class CSimpleSplitHandler
{
public:
	virtual ~CSimpleSplitHandler() {}

	virtual SPLITRETURN	Begin(CRect rcNew, CRect rcLast) = 0;
	virtual SPLITRETURN	End(CRect rcNew, CRect rcLast) = 0;
	virtual SPLITRETURN	Drag(CRect rcNew, CRect rcLast) = 0;
};

// An inverted solid bar (SplitXOR.cpp)
class CSimpleSplitHandlerXOR : public CSimpleSplitHandler
{
public:
	virtual SPLITRETURN	Begin(CRect rcNew, CRect rcLast);
	virtual SPLITRETURN	End(CRect rcNew, CRect rcLast);
	virtual SPLITRETURN	Drag(CRect rcNew, CRect rcLast);
};

// A halftone bar like the MFC splitter (SplitMFC.cpp)
class CSimpleSplitHandlerMFC : public CSimpleSplitHandler
{
public:
	virtual SPLITRETURN	Begin(CRect rcNew, CRect rcLast);
	virtual SPLITRETURN	End(CRect rcNew, CRect rcLast);
	virtual SPLITRETURN	Drag(CRect rcNew, CRect rcLast);
};

// No bar: the windows follow the mouse (SplitDefault.cpp)
class CSimpleSplitHandlerDefault : public CSimpleSplitHandler
{
public:
	virtual SPLITRETURN	Begin(CRect rcNew, CRect rcLast);
	virtual SPLITRETURN	End(CRect rcNew, CRect rcLast);
	virtual SPLITRETURN	Drag(CRect rcNew, CRect rcLast);
};

class CSimpleSplitter : public CWnd
{
	DECLARE_DYNAMIC(CSimpleSplitter)

	friend class CSimpleSplitterMgr;

protected:
	virtual BOOL	Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, CCreateContext* pContext = NULL)
							{ return CWnd::Create(lpszClassName, lpszWindowName, dwStyle, rect, pParentWnd, nID, pContext); }
	virtual BOOL	CreateEx(DWORD dwExStyle, LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, int x, int y, int nWidth, int nHeight, HWND hWndParent, HMENU nIDorHMenu, LPVOID lpParam = NULL)
							{ return CWnd::CreateEx(dwExStyle, lpszClassName, lpszWindowName, dwStyle, x, y, nWidth, nHeight, hWndParent, nIDorHMenu, lpParam); }
	virtual BOOL	CreateEx(DWORD dwExStyle, LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, LPVOID lpParam = NULL)
							{ return CWnd::CreateEx(dwExStyle, lpszClassName, lpszWindowName, dwStyle, rect, pParentWnd, nID, lpParam); }

public:
	CSimpleSplitter();
	virtual ~CSimpleSplitter();

	BOOL	Attach(CWnd* pWndLeftTop, CWnd* pWndRightBottom, DWORD dwStyle);

private:
	// Moves the windows after the splitter was dragged
	virtual void	DragSplitterUpdate() = 0;

public:
	// Moves the windows and the splitter for the ratio, into the rectangle or the area that the windows had
	virtual void	RecalcLayout(CRect* pRect, HDWP hDWP) = 0;

	virtual HCURSOR	GetCursor() = 0;
	virtual void	SetCursor(HCURSOR hCursor) = 0;

	// (not used by the library, our names)
	float	GetRatio() const			{ return m_fRatio; }
	void	SetRatio(float fRatio)		{ m_fRatio = min(1.0f, max(0.0f, fRatio)); RecalcLayout(NULL, NULL); }
	BYTE	GetSize() const				{ return m_nSize; }
	void	SetSize(BYTE nSize)			{ m_nSize = nSize; }

	DWORD	TestStyle(DWORD dwStyle)	{ return m_dwStyle & dwStyle; }

	DWORD	TestFlag(DWORD dwFlag)		{ return m_dwFlags & dwFlag; }
	void	SetFlag(DWORD dwFlag)		{ m_dwFlags |= dwFlag; }
	void	ClearFlag(DWORD dwFlag)		{ m_dwFlags &= ~dwFlag; }

	afx_msg void OnPaint();
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);

protected:
	// the flags (our name)
	enum { FLAG_DRAGGING = 1 };

	DECLARE_MESSAGE_MAP()

	CSimpleSplitHandlerXOR		m_SplitHandlerXOR;
	CSimpleSplitHandlerMFC		m_SplitHandlerMFC;
	CSimpleSplitHandlerDefault	m_SplitHandlerDefault;

	DWORD				m_dwFlags;
	std::basic_string<TCHAR>	m_sClassName;
	DWORD				m_dwStyle;
	CWnd*				m_pWndLeftTop;
	CWnd*				m_pWndRightBottom;
	BYTE				m_nSize;
	CBrush*				m_pBrush;

	// While dragging
	CPoint				m_ptClick;
	WORD				m_nMinSizeLeftTop;
	WORD				m_nMinSizeRightBottom;
	CRect				m_rcNew;
	CRect				m_rcLast;
	DWORD				m_dwParentStyle;

	float				m_fRatio;
	CSimpleSplitHandler*	m_pSplitHandler;
	CSimpleSplitterMgr*		m_pSplitterMgr;
};

// The windows are one above the other
class CSimpleSplitterHorz : public CSimpleSplitter
{
	DECLARE_DYNAMIC(CSimpleSplitterHorz)

public:
	CSimpleSplitterHorz();
	virtual ~CSimpleSplitterHorz();

	virtual void	RecalcLayout(CRect* pRect, HDWP hDWP);
	virtual HCURSOR	GetCursor()					{ return m_hCursor; }
	virtual void	SetCursor(HCURSOR hCursor)	{ m_hCursor = hCursor; }

	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);

protected:
	DECLARE_MESSAGE_MAP()

	HCURSOR		m_hCursor;

private:
	virtual void	DragSplitterUpdate();
};

// The windows are side by side
class CSimpleSplitterVert : public CSimpleSplitter
{
	DECLARE_DYNAMIC(CSimpleSplitterVert)

public:
	CSimpleSplitterVert();
	virtual ~CSimpleSplitterVert();

	virtual void	RecalcLayout(CRect* pRect, HDWP hDWP);
	virtual HCURSOR	GetCursor()					{ return m_hCursor; }
	virtual void	SetCursor(HCURSOR hCursor)	{ m_hCursor = hCursor; }

	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);

protected:
	DECLARE_MESSAGE_MAP()

	HCURSOR		m_hCursor;

private:
	virtual void	DragSplitterUpdate();
};

// Creates a splitter of the right direction between the two windows (init.cpp)
CSimpleSplitter* CreateSimpleSplitter(CWnd* pWndLeftTop, CWnd* pWndRightBottom, DWORD dwStyle);

// Deletes a splitter (our name)
inline void DestroySimpleSplitter(CSimpleSplitter* pSplitter)
{
	if(pSplitter)
		delete pSplitter;
}

#endif
