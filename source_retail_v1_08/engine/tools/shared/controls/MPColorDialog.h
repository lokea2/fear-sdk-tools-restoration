//------------------------------------------------------------------
// MPColorDialog.h
//
// The color dialog of the Monolith tools. It has a palette of 24 colors with descriptions, that can be saved,
// and lets the user edit the alpha value.
// (File name and members reconstructed.)
//------------------------------------------------------------------
#ifndef __MPCOLORDIALOG_H__
#define __MPCOLORDIALOG_H__

#include "gdisurface.h"

//keeps the alpha value of the initial color, otherwise the color is opaque
#define MPCC_USEALPHA			0x80000000

//the number of colors in the palette
#define MPCC_NUMCOLORS			24

//the messages that the palette sends to its parent
#define MPCPM_COLORCHANGED		(WM_USER + 100)		//lParam is the color
#define MPCPM_SELCHANGED		(WM_USER + 101)		//wParam is the index
#define MPCPM_FOCUSCHANGED		(WM_USER + 102)		//wParam is the index
#define MPCPM_COLORDELETED		(WM_USER + 103)		//wParam is the index

//a color with an alpha value
class CMPColor
{
public:

	CMPColor() : m_nColor(0)														{}
	CMPColor(uint8 nR, uint8 nG, uint8 nB, uint8 nA)								{ SetRGBA(nR, nG, nB, nA); }
	CMPColor(COLORREF cr) : m_nColor(cr)											{}

	void		SetRGBA(uint8 nR, uint8 nG, uint8 nB, uint8 nA)						{ m_nColor = (((((nA << 8) | nB) << 8) | nG) << 8) | nR; }

	void		SetR(uint8 nVal)		{ m_nColor = (m_nColor & 0xFFFFFF00) | nVal; }
	void		SetG(uint8 nVal)		{ m_nColor = (m_nColor & 0xFFFF00FF) | (nVal << 8); }
	void		SetB(uint8 nVal)		{ m_nColor = (m_nColor & 0xFF00FFFF) | (nVal << 16); }
	void		SetA(uint8 nVal)		{ m_nColor = (m_nColor & 0x00FFFFFF) | (nVal << 24); }

	uint8		GetR() const			{ return (uint8)m_nColor; }
	uint8		GetG() const			{ return (uint8)((m_nColor >> 8) & 0xFF); }
	uint8		GetB() const			{ return (uint8)((m_nColor >> 16) & 0xFF); }
	uint8		GetA() const			{ return (uint8)((m_nColor >> 24) & 0xFF); }

	COLORREF	GetColorRef() const		{ return m_nColor & 0x00FFFFFF; }

	//blends a color over this one, by the alpha of the other color
	void		Blend(CMPColor Color)
	{
		const float fScale = 1.0f / 255.0f;
		float fAlpha = Color.GetA() * fScale;
		float fInverse = 1.0f - fAlpha;

		float fThis = GetR() * fInverse * fScale;
		float fOther = Color.GetR() * fAlpha * fScale;
		SetR((uint8)((fThis + fOther) * 255.0f));

		fThis = GetG() * fInverse * fScale;
		fOther = Color.GetG() * fAlpha * fScale;
		SetG((uint8)((fThis + fOther) * 255.0f));

		fThis = GetB() * fInverse * fScale;
		fOther = Color.GetB() * fAlpha * fScale;
		SetB((uint8)((fThis + fOther) * 255.0f));
	}

private:

	uint32		m_nColor;
};

//the palette
class CCustomColorPalette : public CStatic
{
	DECLARE_DYNAMIC(CCustomColorPalette)

public:

	CCustomColorPalette();
	virtual ~CCustomColorPalette();

	//the selected color
	void	SetCurrentColor(const CMPColor& Color);

	//the files of the palettes
	void	SaveToFile(LPCTSTR pszFilename);
	void	LoadFromFile(LPCTSTR pszFilename);

	//the palette of the user
	void	SaveToRegistry();
	void	LoadFromRegistry();

protected:

	virtual void PreSubclassWindow();

	//the area of a color
	bool	GetColorRect(int nColor, RECT& rcColor) const;

	void	DrawColor(HDC hDC, int nColor);

	//sends the selected color to the parent
	void	NotifyColor();

	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();
	afx_msg void OnKillFocus(CWnd* pNewWnd);
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);

	DECLARE_MESSAGE_MAP()

	CPen			m_ShadowPen;
	CPen			m_DarkShadowPen;
	CPen			m_HilightPen;
	CPen			m_LightPen;

	CGDISurface		m_Surface;

	int				m_nNumColors;
	int				m_nNumColumns;
	CMPColor		m_Colors[MPCC_NUMCOLORS];
	int				m_nSelected;
	int				m_nFocus;
};

class CMPColorDialog : public CColorDialog
{
	DECLARE_DYNAMIC(CMPColorDialog)

public:

	CMPColorDialog(CMPColor clrInit = CMPColor(), DWORD dwFlags = 0, CWnd* pParentWnd = NULL);
	virtual ~CMPColorDialog();

	//the color that the user chose, with the alpha value
	CMPColor		GetMPColor() const		{ return m_Color; }

protected:

	//the palette of the user
	virtual bool	LoadCustomColors();
	virtual bool	SaveCustomColors();

	//the buttons
	virtual void	OnLoadColors();
	virtual void	OnSaveColors();

	static UINT_PTR CALLBACK	DialogHook(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);

	DECLARE_MESSAGE_MAP()

	CCustomColorPalette		m_Palette;
	CString					m_sDescriptions[MPCC_NUMCOLORS];
	uint32					m_nCurrColor;
	CMPColor				m_Color;
};

#endif
