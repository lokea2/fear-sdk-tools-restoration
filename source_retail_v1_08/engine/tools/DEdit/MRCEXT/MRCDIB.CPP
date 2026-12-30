// mrcdib.cpp : implementation file
// (The file is restored from the editor, the version of MRCEXT it belongs to was not at hand.
//  The file name is ours.)
//
// classes in this file
// CMRCDib - a device independent bitmap
// CMRCDibPal - the palette of one

#include "mrcstafx.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

#define DIB_FILE_TYPE		0x4D42		// "BM"

// bytes of a row, which is aligned to 32 bits
#define WIDTHBYTES(bits)	(((bits) + 31) / 32 * 4)

IMPLEMENT_DYNAMIC(CMRCDib, CObject)

/////////////////////////////////////////////////////////////////////////////
// helpers

// Is this a Windows header, and not one of OS/2?
static BOOL IsWinDIB(BITMAPINFOHEADER * pBI)
{
	return (pBI->biSize != sizeof(BITMAPCOREHEADER));
}

// returns the number of entries of the color table
static int NumDIBColorEntries(BITMAPINFO * pBMI)
{
	BITMAPINFOHEADER * pBI = (BITMAPINFOHEADER *)pBMI;
	BITMAPCOREHEADER * pBC = (BITMAPCOREHEADER *)pBMI;

	int nBitCount;
	if (IsWinDIB(pBI))
		nBitCount = pBI->biBitCount;
	else
		nBitCount = pBC->bcBitCount;

	int nColors;
	switch (nBitCount)
	{
	case 1:
		nColors = 2;
		break;
	case 4:
		nColors = 16;
		break;
	case 8:
		nColors = 256;
		break;
	default:
		nColors = 0;
		break;
	}

	// a Windows DIB can use fewer colors
	if (IsWinDIB(pBI) && pBI->biClrUsed != 0)
		nColors = pBI->biClrUsed;

	return nColors;
}


/////////////////////////////////////////////////////////////////////////////
// CMRCDib

CMRCDib::CMRCDib()
{
	m_pBMI = NULL;
	m_pBits = NULL;
	m_cLoadedFromResource = FALSE;

	CMRCDib::Create(16, 16);			// a small default DIB
}


CMRCDib::~CMRCDib()
{
	DeleteContents();
}


//-----------------------------------------------------------------------------
void CMRCDib::DeleteContents()
//-----------------------------------------------------------------------------
{
	if (!m_cLoadedFromResource)
	{
		delete m_pBMI;
		delete m_pBits;
	}
	m_pBMI = NULL;
	m_pBits = NULL;
	m_cLoadedFromResource = FALSE;
}


//-----------------------------------------------------------------------------
BOOL CMRCDib::Create(int nWidth, int nHeight)
// Create a new, black DIB with 256 gray scales
//-----------------------------------------------------------------------------
{
	DeleteContents();

	// allocate memory for the header and the color table
	m_pBMI = (BITMAPINFO *)new char[sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD)];
	if (m_pBMI == NULL)
		return FALSE;

	// allocate memory for the bits (DWORD aligned)
	int nBitsSize = ((nWidth + 3) & ~3) * nHeight;
	m_pBits = new BYTE[nBitsSize];
	if (m_pBits == NULL)
	{
		delete m_pBMI;
		m_pBMI = NULL;
		return FALSE;
	}

	// fill in the header info
	BITMAPINFOHEADER * pBI = (BITMAPINFOHEADER *)m_pBMI;
	pBI->biSize = sizeof(BITMAPINFOHEADER);
	pBI->biWidth = nWidth;
	pBI->biHeight = nHeight;
	pBI->biPlanes = 1;
	pBI->biBitCount = 8;
	pBI->biCompression = BI_RGB;
	pBI->biSizeImage = 0;
	pBI->biXPelsPerMeter = 0;
	pBI->biYPelsPerMeter = 0;
	pBI->biClrUsed = 0;
	pBI->biClrImportant = 0;

	// create a gray scale color table
	RGBQUAD * pRGB = GetClrTabAddress();
	for (int i = 0; i < 256; i++)
	{
		pRGB->rgbBlue = pRGB->rgbGreen = pRGB->rgbRed = (BYTE)i;
		pRGB->rgbReserved = 0;
		pRGB++;
	}

	// set all the bits to a known state (black)
	memset(m_pBits, 0, nBitsSize);
	return TRUE;
}


//-----------------------------------------------------------------------------
BOOL CMRCDib::LoadFileName(LPCTSTR lpszFileName)
//-----------------------------------------------------------------------------
{
	CFile file;
	if (!file.Open(lpszFileName, CFile::modeRead | CFile::shareDenyWrite))
		return FALSE;

	return Load(&file);
}


//-----------------------------------------------------------------------------
BOOL CMRCDib::Load(CFile * pFile)
//-----------------------------------------------------------------------------
{
	BITMAPINFO * pBMI = NULL;
	BYTE * pBits = NULL;

	// get the current file position
	DWORD dwFileStart = pFile->GetPosition();

	// read the file header to get the file size, and to find where the bits start in the file
	BITMAPFILEHEADER FileHeader;
	int nBytes = pFile->Read(&FileHeader, sizeof(FileHeader));
	if (nBytes != sizeof(FileHeader))
		goto Abort;

	if (FileHeader.bfType != DIB_FILE_TYPE)
		goto Abort;

	BITMAPINFOHEADER InfoHeader;
	nBytes = pFile->Read(&InfoHeader, sizeof(InfoHeader));
	if (nBytes != sizeof(InfoHeader))
		goto Abort;

	// check that we got a real DIB file
	if (InfoHeader.biSize != sizeof(BITMAPINFOHEADER))
	{
		if (InfoHeader.biSize != sizeof(BITMAPCOREHEADER))
			goto Abort;
	}

	int nColorTableSize;
	nColorTableSize = NumDIBColorEntries((BITMAPINFO *)&InfoHeader) * sizeof(RGBQUAD);
	int nBitsSize;
	nBitsSize = FileHeader.bfSize - FileHeader.bfOffBits;

	// allocate the memory for the header, always with enough room for 256 colors
	pBMI = (BITMAPINFO *)new char[sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD)];
	if (pBMI == NULL)
		goto Abort;

	// copy the header we already have, and read the color table
	memcpy(pBMI, &InfoHeader, sizeof(BITMAPINFOHEADER));
	nBytes = pFile->Read(((BYTE *)pBMI) + sizeof(BITMAPINFOHEADER), nColorTableSize);
	if (nBytes != nColorTableSize)
		goto Abort;

	// allocate the memory for the bits, and read them
	pBits = new BYTE[nBitsSize];
	if (pBits == NULL)
		goto Abort;

	pFile->Seek(dwFileStart + FileHeader.bfOffBits, CFile::begin);
	nBytes = pFile->Read(pBits, nBitsSize);
	if (nBytes != nBitsSize)
		goto Abort;

	// everything went OK
	DeleteContents();
	m_pBMI = pBMI;
	m_pBits = pBits;
	return TRUE;

Abort:
	if (pBMI != NULL)
		delete pBMI;
	if (pBits != NULL)
		delete pBits;
	return FALSE;
}


//-----------------------------------------------------------------------------
BOOL CMRCDib::LoadFromResource(LPCTSTR lpszResourceName)
//-----------------------------------------------------------------------------
{
	HINSTANCE hInst = AfxFindResourceHandle(lpszResourceName, RT_BITMAP);
	HRSRC hRsrc = ::FindResource(hInst, lpszResourceName, RT_BITMAP);
	if (hRsrc == NULL)
		return FALSE;

	HGLOBAL hGlobal = ::LoadResource(hInst, hRsrc);
	if (hGlobal == NULL)
		return FALSE;

	BITMAPINFO * pBMI = (BITMAPINFO *)::LockResource(hGlobal);
	if (pBMI == NULL)
		return FALSE;

	if (pBMI->bmiHeader.biSize != sizeof(BITMAPINFOHEADER))
		return FALSE;

	int nColorTableSize = NumDIBColorEntries(pBMI) * sizeof(RGBQUAD);

	// use the memory of the resource
	DeleteContents();
	m_pBMI = pBMI;
	m_pBits = ((BYTE *)pBMI) + sizeof(BITMAPINFOHEADER) + nColorTableSize;
	m_cLoadedFromResource = TRUE;
	return TRUE;
}


int CMRCDib::GetNumClrEntries()
{
	return NumDIBColorEntries(m_pBMI);
}


int CMRCDib::ColorTableSize()
{
	return NumDIBColorEntries(m_pBMI) * sizeof(RGBQUAD);
}


//-----------------------------------------------------------------------------
int CMRCDib::SaveFile(LPCTSTR lpszFileName)
// Save the DIB to a file. Returns 0 if it was saved.
//-----------------------------------------------------------------------------
{
	HANDLE hFile = ::CreateFile(lpszFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
								FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return 1;

	BITMAPINFOHEADER * pBI = (BITMAPINFOHEADER *)m_pBMI;
	if (pBI == NULL)
	{
		::CloseHandle(hFile);
		return 1;
	}

	// only Windows DIBs
	if (pBI->biSize != sizeof(BITMAPINFOHEADER))
	{
		::CloseHandle(hFile);
		return 1;
	}

	BITMAPFILEHEADER FileHeader;
	FileHeader.bfType = DIB_FILE_TYPE;

	// the size of the DIB is the header, the color table and the bits
	DWORD dwDibSize = pBI->biSize + ColorTableSize();
	if (pBI->biCompression == BI_RLE8 || pBI->biCompression == BI_RLE4)
	{
		// it's an RLE bitmap, so we trust the size of the header
		dwDibSize += pBI->biSizeImage;
	}
	else
	{
		DWORD dwBitsSize = WIDTHBYTES(pBI->biWidth * ((DWORD)pBI->biBitCount)) * pBI->biHeight;
		dwDibSize += dwBitsSize;

		// some applications don't fill this in
		pBI->biSizeImage = dwBitsSize;
	}

	FileHeader.bfSize = dwDibSize + sizeof(BITMAPFILEHEADER);
	FileHeader.bfReserved1 = 0;
	FileHeader.bfReserved2 = 0;
	FileHeader.bfOffBits = (DWORD)sizeof(BITMAPFILEHEADER) + pBI->biSize + ColorTableSize();

	DWORD dwWritten;
	::WriteFile(hFile, &FileHeader, sizeof(BITMAPFILEHEADER), &dwWritten, NULL);
	::WriteFile(hFile, pBI, dwDibSize, &dwWritten, NULL);
	::CloseHandle(hFile);

	if (dwWritten == 0)
		return 1;
	return 0;
}


//-----------------------------------------------------------------------------
void CMRCDib::Draw(CDC * pDC, int x, int y)
//-----------------------------------------------------------------------------
{
	::StretchDIBits(pDC->GetSafeHdc(), x, y, DibWidth(), DibHeight(), 0, 0, DibWidth(), DibHeight(),
					GetBitsAddress(), GetBitmapInfoAddress(), DIB_RGB_COLORS, SRCCOPY);
}


//-----------------------------------------------------------------------------
void CMRCDib::Draw(CDC * pDC, int x, int y, int cx, int cy)
//-----------------------------------------------------------------------------
{
	::StretchDIBits(pDC->GetSafeHdc(), x, y, cx, cy, 0, 0, DibWidth(), DibHeight(),
					GetBitsAddress(), GetBitmapInfoAddress(), DIB_RGB_COLORS, SRCCOPY);
}


//-----------------------------------------------------------------------------
HBITMAP CMRCDib::GetMappedBitmap(const BITMAPCOLORMAP * pColorMap, int nMaps)
// Returns a bitmap for the screen, with some of the colors replaced by system colors
//-----------------------------------------------------------------------------
{
	BITMAPINFOHEADER * pBI = (BITMAPINFOHEADER *)m_pBMI;
	if (pBI == NULL)
		return NULL;

	int nColors = pBI->biClrUsed;
	if (nColors == 0)
	{
		switch (pBI->biBitCount)
		{
		case 4:
			nColors = 16;
			break;
		case 8:
			nColors = 256;
			break;
		default:
			return NULL;
		}
	}

	// make a copy of the header, since the colors are changed
	int nSize = pBI->biSize + nColors * sizeof(RGBQUAD);
	BITMAPINFOHEADER * pNewBI = (BITMAPINFOHEADER *)malloc(nSize);
	if (pNewBI == NULL)
		return NULL;
	memcpy(pNewBI, pBI, nSize);

	DWORD * pColorTable = (DWORD *)(((BYTE *)pNewBI) + pNewBI->biSize);
	HDC hDCScreen = ::GetDC(NULL);

	for (int i = 0; i < nColors; i++)
	{
		for (int j = 0; j < nMaps; j++)
		{
			if (pColorTable[i] == pColorMap[j].rgbqFrom)
			{
				pColorTable[i] = CLR_TO_RGBQUAD(::GetSysColor(pColorMap[j].iSysColorTo));
				break;
			}
		}
	}

	int nWidth = DibWidth();
	int nHeight = DibHeight();
	HBITMAP hBitmap = ::CreateCompatibleBitmap(hDCScreen, nWidth, nHeight);
	::ReleaseDC(NULL, hDCScreen);

	if (hBitmap != NULL)
	{
		HDC hDC = ::CreateCompatibleDC(NULL);
		HGDIOBJ hOldBitmap = ::SelectObject(hDC, hBitmap);
		::StretchDIBits(hDC, 0, 0, nWidth, nHeight, 0, 0, nWidth, nHeight,
						GetBitsAddress(), (BITMAPINFO *)pNewBI, DIB_RGB_COLORS, SRCCOPY);
		::SelectObject(hDC, hOldBitmap);
		::DeleteDC(hDC);
	}

	free(pNewBI);
	return hBitmap;
}


/////////////////////////////////////////////////////////////////////////////
// CMRCDibPal

CMRCDibPal::CMRCDibPal()
{
}


CMRCDibPal::~CMRCDibPal()
{
}


//-----------------------------------------------------------------------------
BOOL CMRCDibPal::Create(CMRCDib * pDib)
// Create a palette from the color table of a DIB
//-----------------------------------------------------------------------------
{
	BITMAPINFO * pBMI = pDib->GetBitmapInfoAddress();

	UINT nColors = NumDIBColorEntries(pBMI);
	if (nColors == 0)
		return FALSE;

	LOGPALETTE * pPal = (LOGPALETTE *)new char[sizeof(LOGPALETTE) + nColors * sizeof(PALETTEENTRY)];
	if (pPal == NULL)
		return FALSE;

	pPal->palVersion = 0x300;
	pPal->palNumEntries = nColors;
	for (UINT i = 0; i < nColors; i++)
	{
		pPal->palPalEntry[i].peRed = pBMI->bmiColors[i].rgbRed;
		pPal->palPalEntry[i].peGreen = pBMI->bmiColors[i].rgbGreen;
		pPal->palPalEntry[i].peBlue = pBMI->bmiColors[i].rgbBlue;
		pPal->palPalEntry[i].peFlags = 0;
	}

	BOOL bResult = Attach(::CreatePalette(pPal));
	delete pPal;
	return bResult;
}


//-----------------------------------------------------------------------------
int CMRCDibPal::GetNumColors()
//-----------------------------------------------------------------------------
{
	int nColors = 0;
	if (!GetObject(sizeof(nColors), &nColors))
		return 0;
	return nColors;
}
