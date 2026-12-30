// PreviewCtrl.cpp: a static control that shows a picture, with a caption above it
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "previewctrl.h"
#include "ltmath.h"

#define CAPTION_HEIGHT		16

IMPLEMENT_DYNAMIC(CPreviewCtrl, CStatic)

BEGIN_MESSAGE_MAP(CPreviewCtrl, CStatic)
	ON_WM_SIZE()
END_MESSAGE_MAP()

CPreviewCtrl::CPreviewCtrl(uint32 nFlags) :
	m_nFlags(nFlags),
	m_hCaptionFont(NULL),
	m_pCaptionFont(NULL)
{
	CreateCaptionFont();

	m_BackColor			= RGB(0, 0, 0);
	m_CaptionBackColor	= ::GetSysColor(COLOR_INFOBK);
	m_CaptionTextColor	= ::GetSysColor(COLOR_INFOTEXT);
}

CPreviewCtrl::CPreviewCtrl(HBITMAP hBitmap, uint32 nFlags) :
	m_nFlags(nFlags),
	m_hCaptionFont(NULL),
	m_pCaptionFont(NULL)
{
	CreateCaptionFont();
	SetBitmap(hBitmap);

	m_BackColor			= RGB(0, 0, 0);
	m_CaptionBackColor	= ::GetSysColor(COLOR_INFOBK);
	m_CaptionTextColor	= ::GetSysColor(COLOR_INFOTEXT);
}

CPreviewCtrl::~CPreviewCtrl()
{
	if(m_hCaptionFont)
		::DeleteObject(m_hCaptionFont);
}

void CPreviewCtrl::CreateCaptionFont()
{
	NONCLIENTMETRICS ncm = { 0 };
	ncm.cbSize = sizeof(ncm);
	::SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);

	m_hCaptionFont = ::CreateFontIndirect(&ncm.lfStatusFont);
	m_pCaptionFont = CFont::FromHandle(m_hCaptionFont);
}

BOOL CPreviewCtrl::Create(CWnd* pParent, const RECT& rect, UINT nID)
{
	if(!Create(NULL, SS_OWNERDRAW, rect, pParent, nID))
		return FALSE;

	if(!m_Buffer.Create(rect.right - rect.left, rect.bottom - rect.top, 32))
	{
		DestroyWindow();
		return FALSE;
	}

	return TRUE;
}

bool CPreviewCtrl::SetBitmap(HBITMAP hBitmap)
{
	bool bResult = m_Image.SetBitmap(hBitmap);
	InvalidateRect(NULL);
	return bResult;
}

void CPreviewCtrl::ResizeSurface()
{
	if(::IsWindow(m_hWnd))
	{
		CRect rcClient;
		GetClientRect(&rcClient);
		m_Buffer.Create(rcClient.Width(), rcClient.Height(), 32);
	}
}

void CPreviewCtrl::OnSize(UINT nType, int cx, int cy)
{
	if(IsFlagSet(PREVIEW_BUFFERED))
		ResizeSurface();

	InvalidateRect(NULL);
}

void CPreviewCtrl::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	CDC* pDC;
	if(IsFlagSet(PREVIEW_BUFFERED) && m_Buffer.IsValid())
		pDC = m_Buffer.GetCDC();
	else
		pDC = CDC::FromHandle(lpDrawItemStruct->hDC);

	if(m_Image.IsValid())
	{
		CRect rcImage(lpDrawItemStruct->rcItem);
		if(!m_sCaption.empty())
			rcImage.top += CAPTION_HEIGHT;

		if(IsFlagSet(PREVIEW_PICTURE_BACKGROUND))
			pDC->FillSolidRect(&lpDrawItemStruct->rcItem, m_Image.GetCDC()->GetPixel(0, 0));
		else
			pDC->FillSolidRect(&rcImage, m_BackColor);

		// Make the picture as big as possible, but not bigger than it is
		CRect rcDest;
		rcDest.right = m_Image.GetBitmap().bmWidth;
		float fAspect = (float)m_Image.GetBitmap().bmWidth / (float)m_Image.GetBitmap().bmHeight;
		rcDest.right = LTMIN(rcDest.right, rcImage.Width());
		rcDest.bottom = (int)((float)rcDest.right * (1.0f / fAspect));

		if(rcDest.bottom > rcImage.Height())
		{
			rcDest.bottom = rcImage.Height();
			rcDest.right = (int)((float)rcDest.bottom * fAspect);
		}

		rcDest.left = rcImage.left + (rcImage.Width() - rcDest.right) / 2;
		rcDest.top = rcImage.top + (rcImage.Height() - rcDest.bottom) / 2;

		pDC->SetStretchBltMode(HALFTONE);
		pDC->StretchBlt(rcDest.left, rcDest.top, rcDest.right, rcDest.bottom, m_Image.GetCDC(), 0, 0,
			m_Image.GetBitmap().bmWidth, m_Image.GetBitmap().bmHeight, SRCCOPY);
	}
	else
	{
		pDC->FillSolidRect(&lpDrawItemStruct->rcItem, m_BackColor);
	}

	if(!m_sCaption.empty())
	{
		CRect rcCaption(lpDrawItemStruct->rcItem);
		rcCaption.bottom = CAPTION_HEIGHT;

		HFONT hOldFont = NULL;
		CFont* pOldFont = NULL;
		if(IsFlagSet(PREVIEW_BUFFERED) && m_Buffer.IsValid())
			hOldFont = (HFONT)::SelectObject(m_Buffer.GetDC(), m_hCaptionFont);
		else
			pOldFont = pDC->SelectObject(m_pCaptionFont);

		pDC->SetTextColor(m_CaptionTextColor);
		pDC->SetBkColor(m_CaptionBackColor);
		pDC->FillSolidRect(&rcCaption, m_CaptionBackColor);

		if(!m_sCaption.empty())
		{
			CString sText(m_sCaption.c_str());
			pDC->DrawText(sText, &rcCaption, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		}

		if(IsFlagSet(PREVIEW_BUFFERED) && m_Buffer.IsValid())
			::SelectObject(m_Buffer.GetDC(), hOldFont);
		else
			pDC->SelectObject(pOldFont);
	}

	if(IsFlagSet(PREVIEW_BUFFERED) && m_Buffer.IsValid())
	{
		CRect rcItem(lpDrawItemStruct->rcItem);
		::BitBlt(lpDrawItemStruct->hDC, 0, 0, rcItem.Width(), rcItem.Height(), pDC->GetSafeHdc(), 0, 0, SRCCOPY);
	}
}
