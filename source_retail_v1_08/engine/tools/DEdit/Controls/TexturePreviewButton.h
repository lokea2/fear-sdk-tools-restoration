// TexturePreviewButton.h : a button that shows a texture
// (File and class name reconstructed.)
#ifndef __TEXTUREPREVIEWBUTTON_H__
#define __TEXTUREPREVIEWBUTTON_H__

struct DFileIdent_t;

class CTexturePreviewButton : public CButton
{
public:
	CTexturePreviewButton();
	virtual ~CTexturePreviewButton();

	//sets the texture and draws it
	bool	SetTexture(DFileIdent_t* pTexture);
	bool	SetTexture(const char* pszTexture);
	bool	ClearTexture();

	virtual void	DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

protected:

	afx_msg void	OnPaint();
	DECLARE_MESSAGE_MAP()

private:

	//finds the file that holds the picture of the texture
	bool	UpdateTexture(DFileIdent_t* pTexture);

	DFileIdent_t*	m_pTexture;
};

#endif
