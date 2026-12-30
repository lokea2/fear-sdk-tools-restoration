// PreviewCtrl.h: a static control that shows a picture, with a caption above it
//
//////////////////////////////////////////////////////////////////////

#ifndef __PREVIEWCTRL_H__
#define __PREVIEWCTRL_H__

#include "gdisurface.h"
#include <string>

class CPreviewCtrl : public CStatic
{
	DECLARE_DYNAMIC(CPreviewCtrl)

public:
	enum
	{
		PREVIEW_BUFFERED			= 1,	// draw to a surface in memory first
		PREVIEW_PICTURE_BACKGROUND	= 2		// fill the rest of the window with the color of the corner of the picture
	};

	CPreviewCtrl(uint32 nFlags);
	CPreviewCtrl(HBITMAP hBitmap, uint32 nFlags);
	virtual ~CPreviewCtrl();

	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);
	virtual BOOL Create(CWnd* pParent, const RECT& rect, UINT nID);

	// Takes a copy of the picture
	bool SetBitmap(HBITMAP hBitmap);

	void SetCaption(const char* pszCaption)	{ m_sCaption = pszCaption; }

	// Makes the surface in memory as big as the window
	void ResizeSurface();

	void EnableFlags(uint32 nFlags)			{ m_nFlags |= nFlags; if(nFlags & PREVIEW_BUFFERED) ResizeSurface(); }
	uint32 GetFlags(uint32 nFlags) const	{ return m_nFlags & nFlags; }

protected:
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

private:
	// The style and the text are not up to the user of the control
	virtual BOOL Create(LPCTSTR lpszText, DWORD dwStyle, const RECT& rect, CWnd* pParent, UINT nID) { return FALSE; }

	void CreateCaptionFont();

	// Is everything drawn to the surface in memory?
	uint32 IsFlagSet(uint32 nFlag) const	{ return m_nFlags & nFlag; }

	uint32			m_nFlags;
	std::string		m_sCaption;
	COLORREF		m_BackColor;
	COLORREF		m_CaptionBackColor;
	COLORREF		m_CaptionTextColor;
	HFONT			m_hCaptionFont;
	CFont*			m_pCaptionFont;
	CGDISurface		m_Image;
	CGDISurface		m_Buffer;
};

#endif  // __PREVIEWCTRL_H__
