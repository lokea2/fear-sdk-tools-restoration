//-----------------------------------------------------------------------------------------
// TexturePreviewWnd.h
//
// Shows a surface of a texture. The picture can be moved with the mouse.
//
//-----------------------------------------------------------------------------------------
#ifndef __TEXTUREPREVIEWWND_H__
#define __TEXTUREPREVIEWWND_H__

#include "gdisurface.h"

class CTextureData;

class CTexturePreviewWnd : public CStatic
{
	DECLARE_DYNAMIC(CTexturePreviewWnd)

public:

	CTexturePreviewWnd();
	virtual ~CTexturePreviewWnd();

	//the channels that can be displayed
	enum EChannel
	{
		CHANNEL_COLOR,
		CHANNEL_RED,
		CHANNEL_GREEN,
		CHANNEL_BLUE,
		CHANNEL_ALPHA
	};

	//displays a surface of the texture, which must be in the A8R8G8B8 format. Each pixel is
	//enlarged to a square with a side of nZoom
	bool			SetTexture(CTextureData* pTexture, uint32 nChannel, uint32 nSlice, uint32 nMipMap, uint32 nZoom);

protected:

	//{{AFX_VIRTUAL(CTexturePreviewWnd)
	virtual BOOL	PreCreateWindow(CREATESTRUCT& cs);
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CTexturePreviewWnd)
	afx_msg void	OnPaint();
	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg int		OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void	OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void	OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void	OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void	OnCaptureChanged(CWnd *pWnd);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:

	//creates the buffer for a window of the given size
	void			ResizeBuffer(int nWidth, int nHeight);

	//draws the picture into the buffer
	void			UpdateBuffer();

	//moves the cursor to the other side when it leaves the window
	void			WrapCursor(CPoint Cursor);

	CGDISurface		m_Buffer;
	CGDISurface		m_Image;

	bool			m_bDragging;
	CPoint			m_Offset;			//the part of the picture that is displayed
	CPoint			m_StartOffset;		//the offset when the dragging began
	CPoint			m_StartCursor;		//the cursor when the dragging began
	CPoint			m_RestoreCursor;	//where the cursor is placed at the end
};

#endif
