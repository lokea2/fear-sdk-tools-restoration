// GDISurface.cpp : a surface in memory that GDI can draw to
//

#include "bdefs.h"
#include "gdisurface.h"

void CGDISurface::Destroy()
{
	if(m_hDC)
	{
		::SelectObject(m_hDC, m_hOldBitmap);
		m_hOldBitmap = NULL;
		::DeleteDC(m_hDC);
		m_hDC = NULL;
	}
	if(m_hBitmap)
	{
		::DeleteObject(m_hBitmap);
		m_hBitmap = NULL;
		m_pBits = NULL;
	}
}




































































bool CGDISurface::Create(int nWidth, int nHeight, uint8 nDepth)
{
	Destroy();
	if(nDepth != 16 && nDepth != 24 && nDepth != 32)
	{
#line 141
		LTERROR("CGDISurface::Create - Invalid depth");
		return false;
	}

	HDC hScreen = ::GetDC(NULL);
	m_nPitch = (nWidth * (nDepth / 8) + 3) & ~3;
	m_Info.bmiHeader.biSize = sizeof(m_Info);
	m_Info.bmiHeader.biWidth = nWidth;
	m_Info.bmiHeader.biHeight = nHeight;
	m_Info.bmiHeader.biPlanes = 1;
	m_Info.bmiHeader.biBitCount = nDepth;
	m_Info.bmiHeader.biCompression = BI_RGB;
	m_Info.bmiHeader.biSizeImage = m_nPitch * nHeight;
	m_hBitmap = ::CreateDIBSection(hScreen, &m_Info, DIB_RGB_COLORS, &m_pBits, NULL, 0);
	if(!m_hBitmap)
		return false;
	::GetObject(m_hBitmap, sizeof(m_Bitmap), &m_Bitmap);
	m_hDC = ::CreateCompatibleDC(hScreen);
	::ReleaseDC(NULL, hScreen);
	if(!m_hDC)
	{
		Destroy();
		return false;
	}
	AttachBitmap();
	return true;
}

HBITMAP CGDISurface::DetachBitmap()
{
	::SelectObject(m_hDC, m_hOldBitmap);
	return m_hBitmap;
}

void CGDISurface::AttachBitmap()
{
	m_hOldBitmap = ::SelectObject(m_hDC, m_hBitmap);
}

// Replaces a color of the picture, with 24 or 32 bits per pixel
bool CGDISurface::ReplaceColor(uint32 nFrom, uint32 nTo)
{
	uint32 nWidth = GetBitmap().bmWidth;
	uint32 nHeight = GetBitmap().bmHeight;

	uint8* pLine = (uint8*)m_pBits;
	if(!pLine)
		return false;

	uint8 nFromR = GetRValue(nFrom);
	uint8 nFromG = GetGValue(nFrom);
	uint8 nFromB = GetBValue(nFrom);
	uint8 nFromA = (uint8)(nFrom >> 24);

	uint8 nToR = GetRValue(nTo);
	uint8 nToG = GetGValue(nTo);
	uint8 nToB = GetBValue(nTo);
	uint8 nToA = (uint8)(nTo >> 24);

	switch(GetBitmap().bmBitsPixel)
	{
	case 32:
		{
			for(uint32 nY = 0; nY < nHeight; nY++)
			{
				uint8* pPixel = pLine;
				for(uint32 nX = 0; nX < nWidth; nX++)
				{
					if((pPixel[0] == nFromB) && (pPixel[1] == nFromG) && (pPixel[2] == nFromR) && (pPixel[3] == nFromA))
					{
						pPixel[0] = nToB;
						pPixel[1] = nToG;
						pPixel[2] = nToR;
						pPixel[3] = nToA;
					}
					pPixel += 4;
				}
				pLine += m_nPitch;
			}
		}
		return true;

	case 24:
		{
			for(uint32 nY = 0; nY < nHeight; nY++)
			{
				uint8* pPixel = pLine;
				for(uint32 nX = 0; nX < nWidth; nX++)
				{
					if((pPixel[0] == nFromB) && (pPixel[1] == nFromG) && (pPixel[2] == nFromR))
					{
						pPixel[0] = nToB;
						pPixel[1] = nToG;
						pPixel[2] = nToR;
					}
					pPixel += 3;
				}
				pLine += m_nPitch;
			}
		}
		return true;
	}

	return false;
}

bool CGDISurface::SetBitmap(HBITMAP hBitmap)
{
	Destroy();

	if(!hBitmap)
		return true;

	BITMAP Bitmap;
	::GetObject(hBitmap, sizeof(Bitmap), &Bitmap);

	if(!Create(Bitmap.bmWidth, Bitmap.bmHeight, 32))
	{
		Destroy();
		return false;
	}

	uint32 nPitch = (Bitmap.bmWidth * 4 + 3) & ~3;
	m_Info.bmiHeader.biSize = sizeof(m_Info);
	m_Info.bmiHeader.biWidth = Bitmap.bmWidth;
	m_Info.bmiHeader.biHeight = Bitmap.bmHeight;
	m_Info.bmiHeader.biPlanes = 1;
	m_Info.bmiHeader.biBitCount = 32;
	m_Info.bmiHeader.biCompression = BI_RGB;
	m_Info.bmiHeader.biSizeImage = nPitch * Bitmap.bmHeight;

	uint8* pBits = new uint8[nPitch * Bitmap.bmHeight];
	if(!pBits)
	{
		Destroy();
		return false;
	}

	HDC hDC = ::GetDC(NULL);
	int nResult = ::GetDIBits(hDC, hBitmap, 0, Bitmap.bmHeight, pBits, &m_Info, DIB_RGB_COLORS);
	::ReleaseDC(NULL, hDC);
	if(!nResult)
	{
		Destroy();
		return false;
	}

	memcpy(m_pBits, pBits, nPitch * Bitmap.bmHeight);
	delete [] pBits;
	return true;
}
