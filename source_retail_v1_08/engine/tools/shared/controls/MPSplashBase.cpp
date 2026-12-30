// MPSplashBase.cpp: shows a picture on top of the desktop
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "mpsplashbase.h"
#include <vfw.h>

#ifndef WS_EX_LAYERED
#define WS_EX_LAYERED			0x00080000
#endif

#ifndef ULW_ALPHA
#define ULW_ALPHA				0x00000002
#endif

#ifndef AC_SRC_ALPHA
#define AC_SRC_ALPHA			0x01
#endif

#ifndef SPI_GETCURSORSHADOW
#define SPI_GETCURSORSHADOW		0x101A
#endif

CMPSplashBase::CMPSplashBase() :
	m_pfnUpdateLayeredWindow(NULL),
	m_nAlpha(255)
{
	m_hUser32 = LoadLibrary("user32.dll");
	if(m_hUser32)
		m_pfnUpdateLayeredWindow = (TUpdateLayeredWindowFn)GetProcAddress(m_hUser32, "UpdateLayeredWindow");

	m_pBits			= NULL;
	m_pOldBitmap	= NULL;
	m_pDIBInfo		= NULL;
	m_eMode			= eMode_None;
}

CMPSplashBase::~CMPSplashBase()
{
	Free();

	if(m_hUser32)
		FreeLibrary(m_hUser32);
}

//releases the picture
void CMPSplashBase::Free()
{
	if(m_pBits)
	{
		//the bits of a DIB section belong to the bitmap
		if(m_eMode == eMode_Region)
			free(m_pBits);
		m_pBits = NULL;
	}

	if(m_pOldBitmap)
	{
		m_DC.SelectObject(m_pOldBitmap);
		m_pOldBitmap = NULL;
	}

	if(m_pDIBInfo)
	{
		free(m_pDIBInfo);
		m_pDIBInfo = NULL;
	}

	m_eMode = eMode_None;
}















































//creates a 32 bit picture out of a color bitmap and an alpha bitmap
bool CMPSplashBase::CreateDIBSectionFromResource(UINT nBitmapID, UINT nMaskID)
{
	BYTE*		pColorBits	= NULL;
	BYTE*		pAlphaBits	= NULL;
	HBITMAP		hDIB		= NULL;
	BITMAPINFO*	pAlphaInfo	= NULL;
	BITMAPINFO*	pColorInfo	= NULL;
	HDC			hDC			= NULL;
	bool		bResult		= true;
	BITMAPINFO	DIBInfo		= { 0 };
	HBITMAP		hColor		= NULL;
	HBITMAP		hAlpha		= NULL;

	do
	{
		hColor = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(nBitmapID), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
		if(!hColor)
		{
			LTERROR("CMPSplashBase - LoadImage of 24bit color bitmap failed");
			bResult = false;
			break;
		}


		hAlpha = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(nMaskID), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
		if(!hAlpha)
		{
			LTERROR("CMPSplashBase - LoadImage of 8bit alpha bitmap failed");
			bResult = false;
			break;
		}


		BITMAP bmColor;
		if(!GetObject(hColor, sizeof(bmColor), &bmColor))
		{
			LTERROR("CMPSplashBase - GetBitmap of 24bit color bitmap failed");
			bResult = false;
			break;
		}

		BITMAP bmAlpha;
		if(!GetObject(hAlpha, sizeof(bmAlpha), &bmAlpha))
		{
			LTERROR("CMPSplashBase - GetBitmap of 8bit alpha bitmap failed");
			bResult = false;
			break;
		}



		if((bmColor.bmWidth != bmAlpha.bmWidth) || (bmColor.bmHeight != bmAlpha.bmHeight))
		{
			LTERROR("The dimensions of the color and the alpha bitmap do not match");
			bResult = false;
			break;
		}

		hDC = GetDC(NULL);

		//create the destination
		DIBInfo.bmiHeader.biSize		= sizeof(BITMAPINFOHEADER);
		DIBInfo.bmiHeader.biWidth		= bmColor.bmWidth;
		DIBInfo.bmiHeader.biHeight		= bmColor.bmHeight;
		DIBInfo.bmiHeader.biPlanes		= 1;
		DIBInfo.bmiHeader.biBitCount	= 32;
		DIBInfo.bmiHeader.biCompression	= BI_RGB;

		hDIB = CreateDIBSection(hDC, &DIBInfo, DIB_RGB_COLORS, &m_pBits, NULL, 0);

		{
			CDC dc;
			dc.Attach(hDC);
			m_DC.CreateCompatibleDC(&dc);
			dc.Detach();
		}



		if(!hDIB)
		{
			LTERROR("CMPSplashBase - CreateDIBSection of 32bit bitmap failed");
			bResult = false;
			break;
		}

		int nDestPitch = ((DIBInfo.bmiHeader.biWidth * DIBInfo.bmiHeader.biPlanes * 4) + 3) & ~3;

		//get the colors
		pColorInfo = (BITMAPINFO*)malloc(sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
		memset(pColorInfo, 0, sizeof(BITMAPINFOHEADER));
		pColorInfo->bmiHeader.biSize		= sizeof(BITMAPINFOHEADER);
		pColorInfo->bmiHeader.biWidth		= bmColor.bmWidth;
		pColorInfo->bmiHeader.biHeight		= bmColor.bmHeight;
		pColorInfo->bmiHeader.biPlanes		= 1;
		pColorInfo->bmiHeader.biBitCount	= bmColor.bmBitsPixel;
		pColorInfo->bmiHeader.biCompression	= BI_RGB;
		pColorInfo->bmiHeader.biClrUsed		= (bmColor.bmBitsPixel <= 8) ? (1 << bmColor.bmBitsPixel) : 0;
		pColorInfo->bmiHeader.biSizeImage	= ((pColorInfo->bmiHeader.biWidth + 7) / 8) * bmColor.bmBitsPixel * pColorInfo->bmiHeader.biHeight;



		pColorBits = (BYTE*)malloc(pColorInfo->bmiHeader.biSizeImage);
		if(!pColorBits)
		{
			LTERROR("CMPSplashBase - Out of Memory, Failed to allocate room for 24bit color image");
			bResult = false;
			break;
		}


		if(!GetDIBits(hDC, hColor, 0, bmColor.bmHeight, pColorBits, pColorInfo, DIB_RGB_COLORS))
		{
			LTERROR("CMPSplashBase - GetBitmapBits failed to get bits for the 24bit color image");
			bResult = false;
			break;
		}

		//get the alpha
		pAlphaInfo = (BITMAPINFO*)malloc(sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
		memset(pAlphaInfo, 0, sizeof(BITMAPINFOHEADER));
		pAlphaInfo->bmiHeader.biSize		= sizeof(BITMAPINFOHEADER);
		pAlphaInfo->bmiHeader.biWidth		= bmAlpha.bmWidth;
		pAlphaInfo->bmiHeader.biHeight		= bmAlpha.bmHeight;
		pAlphaInfo->bmiHeader.biPlanes		= 1;
		pAlphaInfo->bmiHeader.biBitCount	= bmAlpha.bmBitsPixel;
		pAlphaInfo->bmiHeader.biCompression	= BI_RGB;
		pAlphaInfo->bmiHeader.biClrUsed		= (bmAlpha.bmBitsPixel <= 8) ? (1 << bmAlpha.bmBitsPixel) : 0;
		pAlphaInfo->bmiHeader.biSizeImage	= ((pAlphaInfo->bmiHeader.biWidth + 7) / 8) * bmAlpha.bmBitsPixel * pAlphaInfo->bmiHeader.biHeight;
		pAlphaBits = (BYTE*)malloc(pAlphaInfo->bmiHeader.biSizeImage);
		if(!pAlphaBits)
		{
			LTERROR("CMPSplashBase - Out of Memory, Failed to allocate room for 8bit alpha image");
			bResult = false;
			break;
		}

		if(!GetDIBits(hDC, hAlpha, 0, bmAlpha.bmHeight, pAlphaBits, pAlphaInfo, DIB_RGB_COLORS))
		{
			LTERROR("CMPSplashBase - GetBitmapBits failed to get bits for the 8bit alpha image");
			bResult = false;
			break;
		}

		//and combine them, the colors have to be multiplied with the alpha
		for(int nY = 0; nY < bmColor.bmHeight; nY++)
		{
			BYTE* pSrc		= pColorBits + bmColor.bmWidthBytes * nY;
			BYTE* pAlpha	= pAlphaBits + bmAlpha.bmWidthBytes * nY;
			BYTE* pDest		= (BYTE*)m_pBits + nDestPitch * nY;

			for(int nX = 0; nX < bmColor.bmWidth; nX++)
			{
				BYTE nAlpha = *pAlpha;

				pDest[0] = (pSrc[0] * nAlpha) / 255;
				pDest[1] = (pSrc[1] * nAlpha) / 255;
				pDest[2] = (pSrc[2] * nAlpha) / 255;
				pDest[3] = nAlpha;

				pSrc	+= bmColor.bmBitsPixel / 8;
				pAlpha	+= bmAlpha.bmBitsPixel / 8;
				pDest	+= 4;
			}
		}

		m_Bitmap.Attach(hDIB);
		m_Bitmap.GetBitmap(&m_BitmapInfo);
		m_pOldBitmap = m_DC.SelectObject(&m_Bitmap);

		m_eMode = eMode_Layered;
	}
	while(false);

	if(hColor)
		DeleteObject(hColor);

	if(hAlpha)
		DeleteObject(hColor);

	if(hDIB && !bResult)
		DeleteObject(hDIB);

	if(pAlphaInfo)
		free(pAlphaInfo);

	if(pColorInfo)
		free(pColorInfo);

	if(hDC)
		ReleaseDC(NULL, hDC);

	if(pAlphaBits)
		free(pAlphaBits);

	if(pColorBits)
		free(pColorBits);

	return bResult;
}








//creates a picture and the region that is covered by the alpha bitmap
bool CMPSplashBase::CreateRegionFromResource(UINT nBitmapID, UINT nMaskID)
{
	BYTE*		pAlphaBits	= NULL;
	HBITMAP		hColor		= NULL;
	HBITMAP		hAlpha		= NULL;
	BITMAPINFO*	pAlphaInfo	= NULL;
	HDC			hDC			= NULL;
	bool		bResult		= true;
	CRgn		RowRegion;

	while(true)
	{
		hColor = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(nBitmapID), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
		if(!hColor)
		{
			LTERROR("CMPSplashBase - LoadImage of 24bit color bitmap failed");
			bResult = false;
			break;
		}


		hAlpha = (HBITMAP)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(nMaskID), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
		if(!hAlpha)
		{
			LTERROR("CMPSplashBase - LoadImage of 8bit alpha bitmap failed");
			bResult = false;
			break;
		}


		if(!GetObject(hColor, sizeof(m_BitmapInfo), &m_BitmapInfo))
		{
			LTERROR("CMPSplashBase - GetBitmap of 24bit color bitmap failed");
			bResult = false;
			break;
		}

		BITMAP bmAlpha;
		if(!GetObject(hAlpha, sizeof(bmAlpha), &bmAlpha))
		{
			LTERROR("CMPSplashBase - GetBitmap of 8bit alpha bitmap failed");
			bResult = false;
			break;
		}



		if((m_BitmapInfo.bmWidth != bmAlpha.bmWidth) || (m_BitmapInfo.bmHeight != bmAlpha.bmHeight))
		{
			LTERROR("The dimensions of the color and the alpha bitmap do not match");
			bResult = false;
			break;
		}


		if(!m_Region.CreateRectRgn(0, 0, 0, 0))
		{
			LTERROR("CMPSplashBase - CreateRectRgn failed");
			bResult = false;
			break;
		}


		if(!RowRegion.CreateRectRgn(0, 0, 0, 0))
		{
			LTERROR("CMPSplashBase - CreateRectRgn failed");
			bResult = false;
			break;
		}

		//get the colors
		m_pDIBInfo = (BITMAPINFO*)malloc(sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
		memset(m_pDIBInfo, 0, sizeof(BITMAPINFOHEADER));
		m_pDIBInfo->bmiHeader.biSize		= sizeof(BITMAPINFOHEADER);
		m_pDIBInfo->bmiHeader.biWidth		= m_BitmapInfo.bmWidth;
		m_pDIBInfo->bmiHeader.biHeight		= m_BitmapInfo.bmHeight;
		m_pDIBInfo->bmiHeader.biPlanes		= 1;
		m_pDIBInfo->bmiHeader.biBitCount	= m_BitmapInfo.bmBitsPixel;
		m_pDIBInfo->bmiHeader.biCompression	= BI_RGB;
		m_pDIBInfo->bmiHeader.biClrUsed		= (m_BitmapInfo.bmBitsPixel <= 8) ? (1 << m_BitmapInfo.bmBitsPixel) : 0;
		m_pDIBInfo->bmiHeader.biSizeImage	= ((m_pDIBInfo->bmiHeader.biWidth + 7) / 8) * m_pDIBInfo->bmiHeader.biBitCount * m_pDIBInfo->bmiHeader.biHeight;
		m_pBits = malloc(m_pDIBInfo->bmiHeader.biSizeImage);
		if(!m_pBits)
		{
			LTERROR("CMPSplashBase - Out of Memory, Failed to allocate room for 24bit color image");
			bResult = false;
			break;
		}


		hDC = GetDC(NULL);
		if(!GetDIBits(hDC, hColor, 0, m_BitmapInfo.bmHeight, m_pBits, m_pDIBInfo, DIB_RGB_COLORS))
		{
			LTERROR("CMPSplashBase - GetBitmapBits failed to get bits for the 24bit color image");
			bResult = false;
			break;
		}

		//get the alpha
		pAlphaInfo = (BITMAPINFO*)malloc(sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
		memset(pAlphaInfo, 0, sizeof(BITMAPINFOHEADER));
		pAlphaInfo->bmiHeader.biSize		= sizeof(BITMAPINFOHEADER);
		pAlphaInfo->bmiHeader.biWidth		= bmAlpha.bmWidth;
		pAlphaInfo->bmiHeader.biHeight		= bmAlpha.bmHeight;
		pAlphaInfo->bmiHeader.biPlanes		= 1;
		pAlphaInfo->bmiHeader.biBitCount	= bmAlpha.bmBitsPixel;
		pAlphaInfo->bmiHeader.biCompression	= BI_RGB;
		pAlphaInfo->bmiHeader.biClrUsed		= (bmAlpha.bmBitsPixel <= 8) ? (1 << bmAlpha.bmBitsPixel) : 0;
		pAlphaInfo->bmiHeader.biSizeImage	= ((pAlphaInfo->bmiHeader.biWidth + 7) / 8) * bmAlpha.bmBitsPixel * pAlphaInfo->bmiHeader.biHeight;
		pAlphaBits = (BYTE*)malloc(pAlphaInfo->bmiHeader.biSizeImage);
		if(!pAlphaBits)
		{
			LTERROR("CMPSplashBase - Out of Memory, Failed to allocate room for 8bit alpha image");
			bResult = false;
			break;
		}

		if(!GetDIBits(hDC, hAlpha, 0, bmAlpha.bmHeight, pAlphaBits, pAlphaInfo, DIB_RGB_COLORS))
		{
			LTERROR("CMPSplashBase - GetBitmapBits failed to get bits for the 8bit alpha image");
			bResult = false;
			break;
		}

		//and add the opaque parts of each of the rows
		bool bOpaque = false;
		RECT rcRow;
		for(int nY = 0; nY < bmAlpha.bmHeight; nY++)
		{
			BYTE* pAlpha = pAlphaBits + (bmAlpha.bmHeight - nY - 1) * bmAlpha.bmWidthBytes;

			for(int nX = 0; nX < bmAlpha.bmWidth; nX++)
			{
				BYTE nAlpha = *pAlpha;

				if(!bOpaque)
				{
					if(nAlpha > 128)
					{
						rcRow.left		= nX;
						rcRow.top		= nY;
						rcRow.bottom	= nY + 1;
						bOpaque			= true;
					}
				}
				else if(nAlpha <= 128)
				{
					rcRow.right = nX;
					RowRegion.SetRectRgn(&rcRow);
					m_Region.CombineRgn(&m_Region, &RowRegion, RGN_OR);
					bOpaque = false;
				}

				pAlpha += bmAlpha.bmBitsPixel / 8;
			}

			if(bOpaque)
			{
				rcRow.right = bmAlpha.bmWidth;
				RowRegion.SetRectRgn(&rcRow);
				m_Region.CombineRgn(&m_Region, &RowRegion, RGN_OR);
				bOpaque = false;
			}
		}

		m_eMode = eMode_Region;
		break;
	}

	if(m_pDIBInfo && !bResult)
	{
		free(m_pDIBInfo);
		m_pDIBInfo = NULL;
	}

	if(m_pBits && !bResult)
	{
		free(m_pBits);
		m_pBits = NULL;
	}

	if(hColor)
		DeleteObject(hColor);

	if(hAlpha)
		DeleteObject(hColor);

	if(pAlphaInfo)
		free(pAlphaInfo);

	if(hDC)
		ReleaseDC(NULL, hDC);

	if(pAlphaBits)
		free(pAlphaBits);

	return bResult;
}




//sets the picture of a layered window
void CMPSplashBase::OnUpdateLayeredWindow(CWnd* pWnd)
{
	LTASSERT(pWnd, __FUNCTION__);
	if(!pWnd)
		return;

	LTASSERT(m_pfnUpdateLayeredWindow, __FUNCTION__);
	if(!m_pfnUpdateLayeredWindow)
		return;

	HDC hDC = ::GetDC(NULL);

	RECT rcWnd;
	pWnd->GetWindowRect(&rcWnd);

	SIZE			sizeWnd	= { m_BitmapInfo.bmWidth, m_BitmapInfo.bmHeight };
	BLENDFUNCTION	Blend	= { AC_SRC_OVER, 0, m_nAlpha, AC_SRC_ALPHA };
	POINT			ptSrc	= { 0, 0 };

	m_pfnUpdateLayeredWindow(pWnd->GetSafeHwnd(), hDC, (POINT*)&rcWnd, &sizeWnd, m_DC.GetSafeHdc(), &ptSrc, 0, &Blend, ULW_ALPHA);

	::ReleaseDC(NULL, hDC);

	pWnd->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
}












//draws the picture
void CMPSplashBase::OnPaint(CWnd* pWndThis, CDC* pdc)
{
	LTASSERT(m_eMode != eMode_None, __FUNCTION__);
	if(m_eMode == eMode_None)
		return;

	if(m_eMode == eMode_Region)
	{
		LTASSERT(pdc, __FUNCTION__);
		if(!pdc)
			return;

		HDC			hWindowDC	= ::GetWindowDC(pWndThis->GetSafeHwnd());
		HDRAWDIB	hDrawDib	= DrawDibOpen();

		DrawDibDraw(hDrawDib, hWindowDC, 0, 0, m_BitmapInfo.bmWidth, m_BitmapInfo.bmHeight, &m_pDIBInfo->bmiHeader, m_pBits,
					0, 0, m_BitmapInfo.bmWidth, m_BitmapInfo.bmHeight, DDF_SAME_HDC);

		DrawDibClose(hDrawDib);
		::ReleaseDC(pWndThis->GetSafeHwnd(), hWindowDC);
	}
	else
	{
		OnUpdateLayeredWindow(pWndThis);
	}
}

//shows the window with the picture in the middle of its parent
bool CMPSplashBase::Display(CWnd* pWndThis, CWnd* pWndParent)
{
	LTASSERT(pWndThis, __FUNCTION__);
	if(!pWndThis)
		return false;

	LTASSERT(m_eMode != eMode_None, __FUNCTION__);
	if(m_eMode == eMode_None)
		return false;

	int nLeft	= 0;
	int nTop	= 0;
	int nRight	= m_BitmapInfo.bmWidth;
	int nBottom	= m_BitmapInfo.bmHeight;

	if(pWndParent)
	{
		RECT rcParent;
		pWndParent->GetWindowRect(&rcParent);

		nLeft	= rcParent.left + (rcParent.right - rcParent.left - m_BitmapInfo.bmWidth) / 2;
		nTop	= rcParent.top + (rcParent.bottom - rcParent.top - m_BitmapInfo.bmHeight) / 2;
		nRight	= nLeft + m_BitmapInfo.bmWidth;
		nBottom	= nTop + m_BitmapInfo.bmHeight;
	}

	pWndThis->SetParent(NULL);
	pWndThis->SetOwner(pWndParent);

	if(m_eMode == eMode_Layered)
	{
		pWndThis->ModifyStyleEx(0, WS_EX_LAYERED);

		pWndThis->SetWindowPos(&CWnd::wndTop, nLeft, nTop, nRight - nLeft, nBottom - nTop, pWndParent ? 0 : SWP_NOMOVE);
		pWndThis->SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);

		OnUpdateLayeredWindow(pWndThis);
	}
	else
	{
		pWndThis->SetWindowRgn(m_Region, FALSE);

		pWndThis->SetWindowPos(&CWnd::wndTop, nLeft, nTop, nRight - nLeft, nBottom - nTop, pWndParent ? 0 : SWP_NOMOVE);
		pWndThis->SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
	}

	return true;
}

//loads the color and the alpha bitmap
bool CMPSplashBase::Create(UINT nBitmapID, UINT nMaskID, UINT nRegionMaskID, EType eType)
{
	Free();

	HDC hDC = GetDC(NULL);
	WORD nBitDepth = GetDeviceCaps(hDC, PLANES) * GetDeviceCaps(hDC, BITSPIXEL);
	ReleaseDC(NULL, hDC);

	switch(eType)
	{
	case eType_Default:
		if(m_pfnUpdateLayeredWindow && (nBitDepth > 8))
			return CreateDIBSectionFromResource(nBitmapID, nMaskID);
		else
			return CreateRegionFromResource(nBitmapID, nRegionMaskID);

	case eType_Region:
		return CreateRegionFromResource(nBitmapID, nRegionMaskID);

	case eType_Layered:
		return CreateDIBSectionFromResource(nBitmapID, nMaskID);

	case eType_System:
		if(m_pfnUpdateLayeredWindow && (nBitDepth > 8))
		{
			BOOL bEnabled;
			if(SystemParametersInfo(SPI_GETCURSORSHADOW, 0, &bEnabled, 0) && (bEnabled == TRUE))
				return CreateDIBSectionFromResource(nBitmapID, nMaskID);
		}
		return CreateRegionFromResource(nBitmapID, nRegionMaskID);
	}

	Free();
	return false;
}
