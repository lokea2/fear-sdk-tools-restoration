//-----------------------------------------------------------------------------------------
// TexturePreviewWnd.cpp
//
//-----------------------------------------------------------------------------------------
#include "bdefs.h"
#include "texturepreviewwnd.h"
#include "texturedata.h"

IMPLEMENT_DYNAMIC(CTexturePreviewWnd, CStatic)

//the bytes of the pixel that are used for the red, green and blue of the picture
static const uint32 s_nChannelBytes[][4] =
{
	{ 2, 1, 0 },
	{ 2, 2, 2 },
	{ 1, 1, 1 },
	{ 0, 0, 0 },
	{ 3, 3, 3 }
};

CTexturePreviewWnd::CTexturePreviewWnd() :
	m_bDragging(false)
{
	m_Offset = CPoint(0, 0);
}

CTexturePreviewWnd::~CTexturePreviewWnd()
{
}

BEGIN_MESSAGE_MAP(CTexturePreviewWnd, CStatic)
	//{{AFX_MSG_MAP(CTexturePreviewWnd)
	ON_WM_PAINT()
	ON_WM_SIZE()
	ON_WM_CREATE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_CAPTURECHANGED()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CTexturePreviewWnd::UpdateBuffer()
{
	HDC hDC = m_Buffer.GetDC();
	if(!hDC)
		return;

	CRect Rect(0, 0, m_Buffer.GetBitmap().bmWidth, m_Buffer.GetBitmap().bmHeight);
	::FillRect(hDC, &Rect, (HBRUSH)::GetStockObject(BLACK_BRUSH));

	::BitBlt(	m_Buffer.GetDC(), -m_Offset.x, -m_Offset.y, m_Image.GetBitmap().bmWidth, m_Image.GetBitmap().bmHeight,
				m_Image.GetDC(), 0, 0, SRCCOPY);
}

BOOL CTexturePreviewWnd::PreCreateWindow(CREATESTRUCT& cs)
{
	cs.lpszClass = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW | CS_OWNDC, ::LoadCursor(NULL, IDC_HAND), (HBRUSH)::GetStockObject(NULL_BRUSH), NULL);
	return CStatic::PreCreateWindow(cs);
}

void CTexturePreviewWnd::OnPaint()
{
	CPaintDC dc(this);

	HDC hBufferDC = m_Buffer.GetDC();
	if(hBufferDC)
		::BitBlt(dc.m_hDC, 0, 0, m_Buffer.GetBitmap().bmWidth, m_Buffer.GetBitmap().bmHeight, hBufferDC, 0, 0, SRCCOPY);
}

void CTexturePreviewWnd::ResizeBuffer(int nWidth, int nHeight)
{
	m_Buffer.Destroy();
	m_Buffer.Create(nWidth, nHeight, 24);
	::SetStretchBltMode(m_Buffer.GetDC(), COLORONCOLOR);
	UpdateBuffer();
}

void CTexturePreviewWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
	if(m_bDragging)
		return;

	SetCapture();

	::GetCursorPos(&m_StartCursor);
	::ShowCursor(FALSE);

	m_RestoreCursor	= m_StartCursor;
	m_StartOffset	= m_Offset;
	m_bDragging		= true;

	UpdateBuffer();
	InvalidateRect(NULL, FALSE);
}

void CTexturePreviewWnd::OnLButtonUp(UINT nFlags, CPoint point)
{
	if(m_bDragging)
	{
		CPoint Cursor;
		::GetCursorPos(&Cursor);
		m_Offset = m_StartOffset - (Cursor - m_StartCursor);

		::SetCursorPos(m_RestoreCursor.x, m_RestoreCursor.y);
		::ReleaseCapture();
	}

	CStatic::OnLButtonUp(nFlags, point);
}

void CTexturePreviewWnd::WrapCursor(CPoint Cursor)
{
	CRect ClientRect;
	GetClientRect(ClientRect);

	CRect ScreenRect = ClientRect;
	ClientToScreen(ScreenRect);

	CPoint ClientPos = Cursor;
	ScreenToClient(&ClientPos);

	if(ClientPos.x < ClientRect.left)
	{
		::SetCursorPos(ScreenRect.right, Cursor.y);
		m_StartCursor.x += ClientRect.right - ClientRect.left;
	}
	else if(ClientPos.x > ClientRect.right)
	{
		::SetCursorPos(ScreenRect.left, Cursor.y);
		m_StartCursor.x += ClientRect.left - ClientRect.right;
	}

	if(ClientPos.y < ClientRect.top)
	{
		::SetCursorPos(Cursor.x, ScreenRect.bottom);
		m_StartCursor.y += ClientRect.bottom - ClientRect.top;
	}
	else if(ClientPos.y > ClientRect.bottom)
	{
		::SetCursorPos(Cursor.x, ScreenRect.top);
		m_StartCursor.y += ClientRect.top - ClientRect.bottom;
	}
}

void CTexturePreviewWnd::OnCaptureChanged(CWnd *pWnd)
{
	if(m_bDragging)
	{
		::ShowCursor(TRUE);
		m_bDragging = false;

		UpdateBuffer();
		InvalidateRect(NULL, FALSE);
	}

	CStatic::OnCaptureChanged(pWnd);
}






























































































bool CTexturePreviewWnd::SetTexture(CTextureData* pTexture, uint32 nChannel, uint32 nSlice, uint32 nMipMap, uint32 nZoom)
{
	LTASSERT(pTexture, __FUNCTION__);
	if(!pTexture)
		return false;

	CWaitCursor WaitCursor;

	uint32 nWidth, nHeight, nPitch;
	void* pData = NULL;
	if(!pTexture->LockSurface(nSlice, nMipMap, nWidth, nHeight, nPitch, pData))
		return false;

	m_Image.Destroy();
	if(!m_Image.Create(nWidth * nZoom, nHeight * nZoom, 24))
	{
		pTexture->UnlockSurface(nSlice, nMipMap);
		return false;
	}

	uint8* pDestBits	= (uint8*)m_Image.GetBits();
	uint32 nDestPitch	= m_Image.GetPitch();
	const CTexPixelFormat& Format = pTexture->GetFormat();
	uint32 nPixelSize	= Format.m_nBytesPerPixel;

	uint32 nRed			= s_nChannelBytes[nChannel][0];
	uint32 nGreen		= s_nChannelBytes[nChannel][1];
	uint32 nBlue		= s_nChannelBytes[nChannel][2];

	for(uint32 nY = 0; nY < nHeight; nY++)
	{
		for(uint32 nZoomY = 0; nZoomY < nZoom; nZoomY++)
		{
			uint8* pDest		= pDestBits + ((nHeight - nY) * nZoom - nZoomY - 1) * nDestPitch;
			const uint8* pSrc	= (const uint8*)pData + nY * nPitch;

			for(uint32 nX = 0; nX < nWidth; nX++, pSrc += nPixelSize)
			{
				for(uint32 nZoomX = 0; nZoomX < nZoom; nZoomX++)
				{
					pDest[2] = pSrc[nRed];
					pDest[1] = pSrc[nGreen];
					pDest[0] = pSrc[nBlue];
					pDest += 3;
				}
			}
		}
	}

	pTexture->UnlockSurface(nSlice, nMipMap);

	UpdateBuffer();
	InvalidateRect(NULL, TRUE);
	return true;
}

int CTexturePreviewWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if(CStatic::OnCreate(lpCreateStruct) == -1)
		return -1;

	CRect Rect;
	GetClientRect(Rect);
	ResizeBuffer(Rect.Width(), Rect.Height());

	ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	return 0;
}

void CTexturePreviewWnd::OnSize(UINT nType, int cx, int cy)
{
	CStatic::OnSize(nType, cx, cy);
	ResizeBuffer(cx, cy);
}

void CTexturePreviewWnd::OnMouseMove(UINT nFlags, CPoint point)
{
	if(m_bDragging)
	{
		CPoint Cursor;
		::GetCursorPos(&Cursor);
		m_Offset = m_StartOffset - (Cursor - m_StartCursor);

		UpdateBuffer();
		InvalidateRect(NULL, FALSE);
		WrapCursor(Cursor);
	}

	CStatic::OnMouseMove(nFlags, point);
}
