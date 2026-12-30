// ModelEditBitmapButton.cpp: a bitmap button whose bitmaps use the 3D colors of the system
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "modeleditbitmapbutton.h"

IMPLEMENT_DYNAMIC(CModelEditBitmapButton, CBitmapButton)

BEGIN_MESSAGE_MAP(CModelEditBitmapButton, CBitmapButton)
END_MESSAGE_MAP()

CModelEditBitmapButton::CModelEditBitmapButton() :
	m_hBitmap(NULL),
	m_hBitmapSel(NULL),
	m_hBitmapFocus(NULL),
	m_hBitmapDisabled(NULL)
{
}

CModelEditBitmapButton::~CModelEditBitmapButton()
{
	DeleteBitmaps();
}

void CModelEditBitmapButton::DeleteBitmaps()
{
	if(m_hBitmap)
	{
		DeleteObject(m_hBitmap);
		m_hBitmap = NULL;
	}

	if(m_hBitmapSel)
	{
		DeleteObject(m_hBitmapSel);
		m_hBitmapSel = NULL;
	}

	if(m_hBitmapFocus)
	{
		DeleteObject(m_hBitmapFocus);
		m_hBitmapFocus = NULL;
	}

	if(m_hBitmapDisabled)
	{
		DeleteObject(m_hBitmapDisabled);
		m_hBitmapDisabled = NULL;
	}
}

BOOL CModelEditBitmapButton::LoadBitmaps(LPCTSTR lpszBitmapResource, LPCTSTR lpszBitmapResourceSel,
										 LPCTSTR lpszBitmapResourceFocus, LPCTSTR lpszBitmapResourceDisabled)
{
	// delete old bitmaps (if present)
	m_bitmap.Detach();
	m_bitmapSel.Detach();
	m_bitmapFocus.Detach();
	m_bitmapDisabled.Detach();

	DeleteBitmaps();

	m_hBitmap = (HBITMAP)LoadImage(GetModuleHandle(NULL), lpszBitmapResource, IMAGE_BITMAP, 0, 0, LR_LOADMAP3DCOLORS);
	if(!m_hBitmap)
		return FALSE;

	m_bitmap.Attach(m_hBitmap);

	BOOL bAllLoaded = TRUE;

	if(lpszBitmapResourceSel)
	{
		m_hBitmapSel = (HBITMAP)LoadImage(GetModuleHandle(NULL), lpszBitmapResourceSel, IMAGE_BITMAP, 0, 0, LR_LOADMAP3DCOLORS);
		if(!m_hBitmapSel)
			bAllLoaded = FALSE;
		else
			m_bitmapSel.Attach(m_hBitmapSel);
	}

	if(lpszBitmapResourceFocus)
	{
		m_hBitmapFocus = (HBITMAP)LoadImage(GetModuleHandle(NULL), lpszBitmapResourceFocus, IMAGE_BITMAP, 0, 0, LR_LOADMAP3DCOLORS);
		if(!m_hBitmapFocus)
			bAllLoaded = FALSE;
		else
			m_bitmapFocus.Attach(m_hBitmapFocus);
	}

	if(lpszBitmapResourceDisabled)
	{
		m_hBitmapDisabled = (HBITMAP)LoadImage(GetModuleHandle(NULL), lpszBitmapResourceDisabled, IMAGE_BITMAP, 0, 0, LR_LOADMAP3DCOLORS);
		if(!m_hBitmapDisabled)
			bAllLoaded = FALSE;
		else
			m_bitmapDisabled.Attach(m_hBitmapDisabled);
	}

	return bAllLoaded;
}

BOOL CModelEditBitmapButton::AutoLoad(UINT nID, CWnd* pParent)
{
	// first attach the CBitmapButton to the dialog control
	if (!SubclassDlgItem(nID, pParent))
		return FALSE;

	CString buttonName;
	GetWindowText(buttonName);
#line 133
	LTASSERT(!buttonName.IsEmpty(), "");      // must provide a title

	LoadBitmaps(buttonName + _T("U"), buttonName + _T("D"),
		buttonName + _T("F"), buttonName + _T("X"));

	// we need at least the primary
	if (m_bitmap.m_hObject == NULL)
		return FALSE;

	// size to content
	SizeToContent();
	return TRUE;
}
