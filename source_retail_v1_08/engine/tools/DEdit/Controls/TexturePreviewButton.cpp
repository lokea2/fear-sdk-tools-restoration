// TexturePreviewButton.cpp : a button that shows a texture
// (File and class name reconstructed.)
#include "bdefs.h"
#include "dedit.h"
#include "texturepreviewbutton.h"
#include "d_filemgr.h"
#include "edithelpers.h"
#include "texture.h"
#include "spriteeditdlg.h"
#include "resourceextensions.h"

BEGIN_MESSAGE_MAP(CTexturePreviewButton, CButton)
	ON_WM_PAINT()
END_MESSAGE_MAP()

CTexturePreviewButton::CTexturePreviewButton() :
	m_pTexture(NULL)
{
}

CTexturePreviewButton::~CTexturePreviewButton()
{
}

void CTexturePreviewButton::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
}

void CTexturePreviewButton::OnPaint()
{
	CPaintDC dc(this);

	CRect rArea;
	GetWindowRect(rArea);
	rArea.OffsetRect(-rArea.left, -rArea.top);

	CBrush Brush(RGB(0, 0, 0));
	dc.FrameRect(rArea, &Brush);

	CTexture* pTexture = dib_GetDibTexture(m_pTexture);
	if(pTexture)
	{
		CDib* pDib = pTexture->m_pDib;
		dc.SetStretchBltMode(HALFTONE);
		pDib->Blt(dc.m_hDC, 1, 1, rArea.Width() - 2, rArea.Height() - 2);
	}
	else
	{
		//there is no texture, so cross it out
		dc.MoveTo(rArea.left, rArea.top);
		dc.LineTo(rArea.right - 1, rArea.bottom - 1);
		dc.MoveTo(rArea.right - 1, rArea.top);
		dc.LineTo(rArea.left, rArea.bottom - 1);
	}
}

//finds the file that holds the picture of the texture
bool CTexturePreviewButton::UpdateTexture(DFileIdent_t* pTexture)
{
	if(!pTexture)
	{
		m_pTexture = NULL;
		return true;
	}

	//only the first frame of an animation is shown
	if(CResExtUtil::IsFileOfType(pTexture->m_Filename, "TxAnm00"))
	{
		std::vector<std::string> Frames;
		uint32 nFrameRate = 0;
		bool bLoaded = LoadTextureAnim(pTexture->m_Filename, nFrameRate, Frames);
		if(!bLoaded || Frames.empty())
		{
			m_pTexture = NULL;
			return false;
		}

		if(dfm_GetFileIdentifier(GetFileMgr(), Frames[0].c_str(), &m_pTexture))
		{
			m_pTexture = NULL;
			return false;
		}
	}

	//videos can have a picture
	if(CResExtUtil::IsFileOfType(pTexture->m_Filename, "bik"))
	{
		char szPicture[MAX_PATH];
		LTStrCpy(szPicture, pTexture->m_Filename, LTARRAYSIZE(szPicture));
		CResExtUtil::SetFileExtension(szPicture, LTARRAYSIZE(szPicture), "dds");
		dfm_GetFileIdentifier(GetFileMgr(), szPicture, &m_pTexture);
	}
	else
	{
		m_pTexture = pTexture;
	}

	return true;
}

bool CTexturePreviewButton::SetTexture(DFileIdent_t* pTexture)
{
	UpdateTexture(pTexture);
	Invalidate();
	return true;
}

bool CTexturePreviewButton::ClearTexture()
{
	UpdateTexture(NULL);
	Invalidate();
	return true;
}

bool CTexturePreviewButton::SetTexture(const char* pszTexture)
{
	DFileIdent_t* pTexture;
	dfm_GetFileIdentifier(GetFileMgr(), pszTexture, &pTexture);
	UpdateTexture(pTexture);
	Invalidate();
	return true;
}
