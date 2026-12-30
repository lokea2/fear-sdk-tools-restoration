#ifndef __MPTOOLBAR_H__
#define __MPTOOLBAR_H__

#include <afxext.h>
#include <afxcmn.h>

// Reconstructed filename, nested class, and member names. CMPToolbar is from the runtime class.
class CMPToolbar : public CToolBar
{
	DECLARE_DYNAMIC(CMPToolbar)

public:
	CMPToolbar();
	virtual ~CMPToolbar();
	virtual BOOL CreateEx(CWnd* pParentWnd, DWORD dwCtrlStyle = TBSTYLE_FLAT,
		DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_ALIGN_TOP,
		CRect rcBorders = CRect(0, 0, 0, 0), UINT nID = AFX_IDW_TOOLBAR);
	virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz);
	virtual CSize CalcDynamicLayout(int nLength, DWORD nMode);
	virtual void DrawGripper(CDC* pDC, const CRect& rect);
	virtual void DrawBorders(CDC* pDC, CRect& rect);

	bool BuildImages(int nStyle) { return m_Drawer.BuildImages(nStyle); }

protected:
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	afx_msg void OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg BOOL OnDropDown(NMHDR* pNMHDR, LRESULT* pResult);
	DECLARE_MESSAGE_MAP()

public:
	// Draws the buttons of CMPToolbar and of CMPToolbarCtrl
	class CButtonDrawer
	{
	public:
		CButtonDrawer(CToolBarCtrl* pToolBar);
		~CButtonDrawer();
		bool BuildImages(int nStyle);
		void Draw(NMTBCUSTOMDRAW* pDraw);
		void SetDroppedDown(bool bDroppedDown) { m_bDroppedDown = bDroppedDown; }

	private:
		bool LightenImages(CImageList* pImages);
		bool GrayImages(CImageList* pImages);
		bool MakeDisabledImages(CImageList* pImages);
		void DrawNormal(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect);
		void DrawHot(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect, bool bWholeDropDown);
		void DrawDisabled(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect);
		void DrawChecked(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect);
		void DrawPressed(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect);
		void DrawArrow(HDC hDC, int x, int y, COLORREF color);
		void DrawDropDown(NMTBCUSTOMDRAW* pDraw, LPCRECT pRect, bool bWholeDropDown);

		CToolBarCtrl* m_pToolBar;
		CImageList m_Images;
		CImageList m_DisabledImages;
		bool m_bDroppedDown;
	};

private:
	BOOL IsDockedHorizontally() const;
	BOOL IsDockedVertically() const;
	void GetButton(int nIndex, TBBUTTON* pButton);
	void SetButton(int nIndex, TBBUTTON* pButton);
	CSize CalcButtonSize(TBBUTTON* pButtons, int nCount);
	CSize CalcLayout(DWORD nMode, int nLength = -1);

	CButtonDrawer m_Drawer;
	CRect m_GripperRect;
};

// The same look for a toolbar control of a dialog. The name is from the runtime class.
class CMPToolbarCtrl : public CToolBarCtrl
{
	DECLARE_DYNAMIC(CMPToolbarCtrl)

public:
	CMPToolbarCtrl();
	virtual ~CMPToolbarCtrl();

	bool BuildImages(int nStyle) { return m_Drawer.BuildImages(nStyle); }

protected:
	afx_msg void OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg BOOL OnDropDown(NMHDR* pNMHDR, LRESULT* pResult);
	DECLARE_MESSAGE_MAP()

private:
	CMPToolbar::CButtonDrawer m_Drawer;
};

#endif
