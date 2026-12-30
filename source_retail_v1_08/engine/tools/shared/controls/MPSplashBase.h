// Shows a picture on top of the desktop, through a layered window where the system supports it.
#ifndef __MPSPLASHBASE_H__
#define __MPSPLASHBASE_H__

class CMPSplashBase
{
public:

	//how the picture should be displayed
	enum EType
	{
		eType_Default,		//layered if it is possible
		eType_Region,
		eType_Layered,
		eType_System		//layered if it is possible and the user has the shadow effects enabled
	};

	CMPSplashBase();
	~CMPSplashBase();

	//loads the color and the alpha bitmap. The region uses its own alpha bitmap
	bool	Create(UINT nBitmapID, UINT nMaskID, UINT nRegionMaskID, EType eType);

	//releases the picture
	void	Free();

	//shows the window with the picture in the middle of its parent
	bool	Display(CWnd* pWndThis, CWnd* pWndParent);

	//draws the picture
	void	OnPaint(CWnd* pWndThis, CDC* pdc);

private:

	enum EMode
	{
		eMode_None,
		eMode_Layered,
		eMode_Region
	};

	typedef BOOL (WINAPI *TUpdateLayeredWindowFn)(HWND hWnd, HDC hdcDst, POINT* pptDst, SIZE* psize, HDC hdcSrc, POINT* pptSrc, COLORREF crKey, BLENDFUNCTION* pblend, DWORD dwFlags);

	bool	CreateDIBSectionFromResource(UINT nBitmapID, UINT nMaskID);
	bool	CreateRegionFromResource(UINT nBitmapID, UINT nMaskID);

	void	OnUpdateLayeredWindow(CWnd* pWnd);

	//the function for the layered windows, not every system has it
	HMODULE					m_hUser32;
	TUpdateLayeredWindowFn	m_pfnUpdateLayeredWindow;

	//the picture
	CBitmap					m_Bitmap;
	void*					m_pBits;
	BITMAP					m_BitmapInfo;
	CDC						m_DC;
	CBitmap*				m_pOldBitmap;

	//the shape of the window
	CRgn					m_Region;
	BITMAPINFO*				m_pDIBInfo;

	BYTE					m_nAlpha;
	EMode					m_eMode;
};

#endif // __MPSPLASHBASE_H__
