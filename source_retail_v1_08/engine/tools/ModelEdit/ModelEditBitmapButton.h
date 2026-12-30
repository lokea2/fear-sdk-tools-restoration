// ModelEditBitmapButton.h: a bitmap button whose bitmaps use the 3D colors of the system
//
//////////////////////////////////////////////////////////////////////

#ifndef __MODELEDITBITMAPBUTTON_H__
#define __MODELEDITBITMAPBUTTON_H__

class CModelEditBitmapButton : public CBitmapButton
{
	DECLARE_DYNAMIC(CModelEditBitmapButton)
	DECLARE_MESSAGE_MAP()

public:

	CModelEditBitmapButton();
	virtual ~CModelEditBitmapButton();

	//the same as the functions of CBitmapButton
	BOOL	LoadBitmaps(LPCTSTR lpszBitmapResource, LPCTSTR lpszBitmapResourceSel = NULL,
						LPCTSTR lpszBitmapResourceFocus = NULL, LPCTSTR lpszBitmapResourceDisabled = NULL);
	BOOL	AutoLoad(UINT nID, CWnd* pParent);

private:

	void	DeleteBitmaps();

	HBITMAP	m_hBitmap;
	HBITMAP	m_hBitmapSel;
	HBITMAP	m_hBitmapFocus;
	HBITMAP	m_hBitmapDisabled;
};

#endif  // __MODELEDITBITMAPBUTTON_H__
